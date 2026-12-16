#pragma once
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <wrl/client.h>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

struct MovieAudioChunk {
    uint32_t sampleRate=0,channels=0;
    // Container presentation timestamp, in 100-nanosecond units. Never rebase
    // each packet independently: video/audio alignment belongs to the player.
    int64_t time=0;
    std::vector<int16_t> pcm;
    size_t frames() const{return channels?pcm.size()/channels:0;}
};

// Decodes actual soundtrack samples only. This component does not output
// silence, invent a soundtrack, open an audio device or drive the game clock.
class MovieAudioDecoder {
    using Chunk=std::shared_ptr<const MovieAudioChunk>;
    static constexpr DWORD AudioStream=static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM);
    static constexpr DWORD AllStreams=static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS);
    static constexpr size_t QueueLimit=8,PacketByteLimit=256*1024;
    std::thread worker;
    std::mutex mutex;
    std::condition_variable changed;
    std::deque<Chunk> ready;
    bool stopping=false,ended=false;
    std::string failure;
    static void check(HRESULT value,const char* action){
        if(FAILED(value))throw std::runtime_error(std::string(action)+" ["+
            std::to_string(static_cast<unsigned long>(value))+"]");
    }
    struct Format {UINT32 rate=0,channels=0,bits=0;};
    static Format readFormat(IMFSourceReader* reader){
        using Microsoft::WRL::ComPtr;
        ComPtr<IMFMediaType> type;
        check(reader->GetCurrentMediaType(AudioStream,&type),"Movie audio format");
        GUID subtype{};
        check(type->GetGUID(MF_MT_SUBTYPE,&subtype),"Movie audio subtype");
        Format result;
        check(type->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&result.rate),"Movie audio rate");
        check(type->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS,&result.channels),"Movie audio channels");
        check(type->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,&result.bits),"Movie audio precision");
        if(subtype!=MFAudioFormat_PCM||result.bits!=16||result.channels<1||result.channels>2||
           result.rate<8000||result.rate>192000)
            throw std::runtime_error("Movie soundtrack needs supported mono/stereo PCM output");
        return result;
    }
    void decode(const std::wstring& file){
        using Microsoft::WRL::ComPtr;
        struct Apartment{
            Apartment(){check(CoInitializeEx(nullptr,COINIT_MULTITHREADED),"Movie audio COM");}
            ~Apartment(){CoUninitialize();}
        } apartment;
        struct Foundation{
            Foundation(){check(MFStartup(MF_VERSION),"Movie audio platform");}
            ~Foundation(){MFShutdown();}
        } foundation;
        ComPtr<IMFSourceReader> reader;
        check(MFCreateSourceReaderFromURL(file.c_str(),nullptr,&reader),"Open movie soundtrack");
        check(reader->SetStreamSelection(AllStreams,FALSE),"Movie audio stream selection");
        // Absence of an audio stream is an error, not successful silent playback.
        check(reader->SetStreamSelection(AudioStream,TRUE),"Select movie soundtrack");
        ComPtr<IMFMediaType> requested;
        check(MFCreateMediaType(&requested),"Movie audio output type");
        check(requested->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio),"Movie audio major type");
        check(requested->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_PCM),"Movie audio PCM");
        check(requested->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16),"Movie audio sample bits");
        check(reader->SetCurrentMediaType(AudioStream,nullptr,requested.Get()),"Decode movie soundtrack as PCM");
        const Format format=readFormat(reader.Get());
        for(;;){
            {
                std::unique_lock lock(mutex);
                changed.wait(lock,[&]{return stopping||(!ended&&ready.size()<QueueLimit);});
                if(stopping)return;
            }
            DWORD flags=0;
            LONGLONG stamp=0;
            ComPtr<IMFSample> sample;
            check(reader->ReadSample(AudioStream,0,nullptr,&flags,&stamp,&sample),"Read movie soundtrack");
            if(flags&MF_SOURCE_READERF_ERROR)throw std::runtime_error("Movie soundtrack reader error");
            if(flags&MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED){
                const auto revised=readFormat(reader.Get());
                if(revised.rate!=format.rate||revised.channels!=format.channels||revised.bits!=format.bits)
                    throw std::runtime_error("Movie soundtrack changes sample layout during playback");
            }
            std::shared_ptr<MovieAudioChunk> chunk;
            if(sample){
                ComPtr<IMFMediaBuffer> buffer;
                check(sample->ConvertToContiguousBuffer(&buffer),"Movie audio sample buffer");
                BYTE* data=nullptr;
                DWORD length=0;
                check(buffer->Lock(&data,nullptr,&length),"Lock movie soundtrack packet");
                struct Unlock{
                    IMFMediaBuffer* buffer;
                    ~Unlock(){buffer->Unlock();}
                } unlock{buffer.Get()};
                const size_t frameBytes=size_t(format.channels)*sizeof(int16_t);
                if(length>PacketByteLimit||length%frameBytes)
                    throw std::runtime_error("Movie soundtrack packet exceeds its bound or has a partial sample");
                if(length){
                    chunk=std::make_shared<MovieAudioChunk>();
                    chunk->sampleRate=format.rate;chunk->channels=format.channels;chunk->time=stamp;
                    chunk->pcm.resize(length/sizeof(int16_t));
                    memcpy(chunk->pcm.data(),data,length);
                }
            }
            {
                std::lock_guard lock(mutex);
                if(stopping)return;
                if(chunk)ready.push_back(std::move(chunk));
                if(flags&MF_SOURCE_READERF_ENDOFSTREAM)ended=true;
            }
            changed.notify_all();
        }
    }
public:
    MovieAudioDecoder()=default;
    MovieAudioDecoder(const MovieAudioDecoder&)=delete;
    MovieAudioDecoder& operator=(const MovieAudioDecoder&)=delete;
    ~MovieAudioDecoder(){stop();}
    void startFile(std::wstring file){
        if(file.empty())throw std::runtime_error("Movie soundtrack path is empty");
        stop();
        // Keep the decoder stopped until launch succeeds. Both readers and
        // the worker acquire this mutex before observing the new queue state.
        std::lock_guard startLock(mutex);
        failure.clear();ended=false;
        worker=std::thread([this,file=std::move(file)]{
            try{decode(file);}catch(const std::exception& error){
                {std::lock_guard lock(mutex);failure=error.what();}
                changed.notify_all();
            }
        });
        stopping=false;
    }
    void stop(){
        {std::lock_guard lock(mutex);stopping=true;}
        changed.notify_all();
        if(worker.joinable())worker.join();
        {std::lock_guard lock(mutex);ready.clear();}
    }
    Chunk read(bool wait=false){
        std::unique_lock lock(mutex);
        if(wait)changed.wait_for(lock,std::chrono::seconds(10),[&]{
            return !ready.empty()||ended||stopping||!failure.empty();
        });
        if(ready.empty())return {};
        auto result=std::move(ready.front());ready.pop_front();
        lock.unlock();changed.notify_all();
        return result;
    }
    bool finished(){std::lock_guard lock(mutex);return ended&&ready.empty();}
    std::string error(){std::lock_guard lock(mutex);return failure;}
    size_t queuedChunks(){std::lock_guard lock(mutex);return ready.size();}
};

