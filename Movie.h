#pragma once
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <wrl/client.h>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <memory>
#include <mutex>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

struct MovieFrame {
    UINT width=0,height=0;
    LONGLONG time=0;
    LONGLONG sourceTime=0;
    std::vector<BYTE> pixels;
};

inline std::filesystem::path coastMovieFile(){
    std::wstring executable(32768,L'\0');
    const DWORD size=GetModuleFileNameW(nullptr,executable.data(),static_cast<DWORD>(executable.size()));
    if(!size||size>=executable.size())return {};
    executable.resize(size);
    return std::filesystem::path(executable).parent_path()/L"cinematics"/L"archive-coast-v1.mp4";
}

// The decoder owns COM/MF objects on its worker. D2D stays on the render thread.
class MovieDecoder {
    static constexpr DWORD VideoStream=static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
    static constexpr DWORD AllStreams=static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS);
    using MicrosoftFrame=std::shared_ptr<const MovieFrame>;
    std::thread worker;
    std::mutex mutex;
    std::condition_variable changed;
    std::deque<MicrosoftFrame> ready;
    MicrosoftFrame current;
    LONGLONG requested=0,decoded=-1;
    uint64_t generation=0;
    bool stopping=false,rewind=false,ended=false;
    std::string failure;
    static void check(HRESULT result,const char* action){
        if(FAILED(result))throw std::runtime_error(std::string(action)+" ["+
            std::to_string(static_cast<unsigned long>(result))+"]");
    }
    void consume(){
        while(!ready.empty()&&ready.front()->time<=requested){
            current=std::move(ready.front());ready.pop_front();
        }
    }
    void decode(std::span<const uint8_t> bytes,const std::wstring& file={}){
        using Microsoft::WRL::ComPtr;
        struct Apartment {
            Apartment(){check(CoInitializeEx(nullptr,COINIT_MULTITHREADED),"Movie COM");}
            ~Apartment(){CoUninitialize();}
        } apartment;
        struct Foundation {
            Foundation(){check(MFStartup(MF_VERSION),"Movie platform");}
            ~Foundation(){MFShutdown();}
        } foundation;
        ComPtr<IStream> stream;
        ComPtr<IMFByteStream> input;
        if(file.empty()){
            check(CreateStreamOnHGlobal(nullptr,TRUE,&stream),"Movie memory stream");
            if(bytes.empty()||bytes.size()>MAXDWORD)throw std::runtime_error("Invalid embedded movie size");
            ULONG written=0;
            check(stream->Write(bytes.data(),static_cast<ULONG>(bytes.size()),&written),"Movie stream data");
            if(written!=bytes.size())throw std::runtime_error("Incomplete embedded movie stream");
            LARGE_INTEGER start{};check(stream->Seek(start,STREAM_SEEK_SET,nullptr),"Movie stream rewind");
            check(MFCreateMFByteStreamOnStream(stream.Get(),&input),"Movie byte stream");
        }
        ComPtr<IMFAttributes> attributes;
        check(MFCreateAttributes(&attributes,1),"Movie options");
        check(attributes->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING,TRUE),"Movie color conversion");
        ComPtr<IMFSourceReader> reader;
        if(file.empty())check(MFCreateSourceReaderFromByteStream(input.Get(),attributes.Get(),&reader),"Open embedded movie");
        else check(MFCreateSourceReaderFromURL(file.c_str(),attributes.Get(),&reader),"Open packaged movie file");
        check(reader->SetStreamSelection(AllStreams,FALSE),"Movie stream selection");
        check(reader->SetStreamSelection(VideoStream,TRUE),"Movie video selection");
        ComPtr<IMFMediaType> output;
        check(MFCreateMediaType(&output),"Movie output type");
        check(output->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video),"Movie video type");
        check(output->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_RGB32),"Movie RGB type");
        check(reader->SetCurrentMediaType(VideoStream,nullptr,output.Get()),"Movie output format");
        ComPtr<IMFMediaType> format;
        check(reader->GetCurrentMediaType(VideoStream,&format),"Movie negotiated format");
        UINT width=0,height=0;
        check(MFGetAttributeSize(format.Get(),MF_MT_FRAME_SIZE,&width,&height),"Movie dimensions");
        if(!width||!height||uint64_t(width)*height>16777216ull)throw std::runtime_error("Invalid movie dimensions");
        LONG defaultStride=0;UINT32 rawStride=0;
        if(SUCCEEDED(format->GetUINT32(MF_MT_DEFAULT_STRIDE,&rawStride)))defaultStride=static_cast<LONG>(rawStride);
        else check(MFGetStrideForBitmapInfoHeader(MFVideoFormat_RGB32.Data1,width,&defaultStride),"Movie stride");
        LONGLONG sourceOrigin=0;
        bool originKnown=false;
        for(;;){
            uint64_t epoch=0;
            {
                std::unique_lock lock(mutex);
                changed.wait(lock,[&]{return stopping||rewind||(!ended&&ready.size()<3);});
                if(stopping)return;
                if(rewind){
                    PROPVARIANT position{};position.vt=VT_I8;position.hVal.QuadPart=requested+sourceOrigin;
                    check(reader->SetCurrentPosition(GUID_NULL,position),"Movie seek");
                    rewind=false;ended=false;decoded=-1;
                }
                epoch=generation;
            }
            DWORD flags=0;LONGLONG stamp=0;ComPtr<IMFSample> sample;
            check(reader->ReadSample(VideoStream,0,nullptr,&flags,&stamp,&sample),"Decode movie frame");
            if(flags&MF_SOURCE_READERF_ERROR)throw std::runtime_error("Movie reader error");
            if(flags&MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED){
                ComPtr<IMFMediaType> revised;
                check(reader->GetCurrentMediaType(VideoStream,&revised),"Movie updated format");
                UINT revisedWidth=0,revisedHeight=0;GUID subtype{};
                check(MFGetAttributeSize(revised.Get(),MF_MT_FRAME_SIZE,&revisedWidth,&revisedHeight),"Movie updated dimensions");
                check(revised->GetGUID(MF_MT_SUBTYPE,&subtype),"Movie updated pixel format");
                if(revisedWidth!=width||revisedHeight!=height||subtype!=MFVideoFormat_RGB32)
                    throw std::runtime_error("Movie image size or pixel format changed during playback");
                UINT32 revisedStride=0;
                if(SUCCEEDED(revised->GetUINT32(MF_MT_DEFAULT_STRIDE,&revisedStride)))
                    defaultStride=static_cast<LONG>(revisedStride);
                format=std::move(revised);
            }
            std::shared_ptr<MovieFrame> frame;
            if(sample){
                // Present the first decoded composition timestamp at game time zero.
                if(!originKnown){sourceOrigin=stamp;originKnown=true;}
                stamp-=sourceOrigin;
                frame=std::make_shared<MovieFrame>();frame->width=width;frame->height=height;frame->time=stamp;
                frame->sourceTime=stamp+sourceOrigin;
                frame->pixels.resize(size_t(width)*height*4);
                ComPtr<IMFMediaBuffer> buffer;check(sample->ConvertToContiguousBuffer(&buffer),"Movie sample buffer");
                ComPtr<IMF2DBuffer> plane;BYTE* scan=nullptr;LONG stride=defaultStride;
                const bool twoDimensional=SUCCEEDED(buffer.As(&plane));
                if(twoDimensional)check(plane->Lock2D(&scan,&stride),"Lock movie plane");
                else{
                    DWORD length=0;check(buffer->Lock(&scan,nullptr,&length),"Lock movie buffer");
                    const auto required=uint64_t(std::abs(int64_t(stride)))*(height-1)+uint64_t(width)*4;
                    if(length<required){buffer->Unlock();throw std::runtime_error("Truncated movie frame");}
                    if(stride<0)scan+=size_t(height-1)*size_t(-int64_t(stride));
                }
                if(std::abs(int64_t(stride))<int64_t(width)*4){
                    if(twoDimensional)plane->Unlock2D();else buffer->Unlock();
                    throw std::runtime_error("Movie row stride is smaller than its image width");
                }
                for(UINT y=0;y<height;y++){
                    BYTE* row=frame->pixels.data()+size_t(y)*width*4;
                    memcpy(row,scan+int64_t(y)*stride,size_t(width)*4);
                    for(UINT x=0;x<width;x++)row[size_t(x)*4+3]=255;
                }
                if(twoDimensional)plane->Unlock2D();else buffer->Unlock();
            }
            {
                std::lock_guard lock(mutex);
                if(epoch!=generation)continue;
                if(frame){decoded=stamp;ready.push_back(std::move(frame));consume();}
                if(flags&MF_SOURCE_READERF_ENDOFSTREAM)ended=true;
            }
            changed.notify_all();
        }
    }
    template<class Work> void begin(Work work){
        stop();
        {std::lock_guard lock(mutex);ready.clear();current.reset();requested=0;decoded=-1;
            stopping=rewind=ended=false;failure.clear();generation=0;}
        worker=std::thread([this,work=std::move(work)]{
            try{work();}catch(const std::exception& error){
                {std::lock_guard lock(mutex);failure=error.what();}
                OutputDebugStringA(error.what());changed.notify_all();
            }
        });
    }
public:
    std::string error(){std::lock_guard lock(mutex);return failure;}
    std::string positionDescription(){std::lock_guard lock(mutex);return "requested="+std::to_string(requested)+", decoded="+std::to_string(decoded)+", queued="+std::to_string(ready.size())+", firstQueued="+(ready.empty()?std::string("none"):std::to_string(ready.front()->time))+", ended="+(ended?"true":"false")+", seekPending="+(rewind?"true":"false");}
    size_t queuedFrames(){std::lock_guard lock(mutex);return ready.size();}
    bool finished(){std::lock_guard lock(mutex);return ended&&ready.empty();}
    double nextFrameSeconds(){
        std::lock_guard lock(mutex);
        return ready.empty()?-1.0:static_cast<double>(ready.front()->time)/10000000.0;
    }
    MovieDecoder()=default;
    MovieDecoder(const MovieDecoder&)=delete;
    MovieDecoder& operator=(const MovieDecoder&)=delete;
    ~MovieDecoder(){stop();}
    void stop(){
        {std::lock_guard lock(mutex);stopping=true;}
        changed.notify_all();if(worker.joinable())worker.join();
    }
    void start(std::span<const uint8_t> bytes){
        begin([this,bytes]{decode(bytes);});
    }
    void startFile(std::wstring file){
        if(file.empty())throw std::runtime_error("Movie file path is empty");
        begin([this,file=std::move(file)]{decode({},file);});
    }
    MicrosoftFrame frameAt(double seconds,bool wait=false){
        std::unique_lock lock(mutex);
        // Recover the nearest 100 ns tick after subtracting the video origin in seconds.
        const auto time=static_cast<LONGLONG>(std::max(0.0,seconds)*10000000.0+0.5);
        if(time<requested-10000){
            ++generation;rewind=true;ended=false;ready.clear();current.reset();decoded=-1;
        }
        requested=time;consume();changed.notify_all();
        if(wait)changed.wait_for(lock,std::chrono::seconds(8),[&]{
            return stopping||!failure.empty()||(!rewind&&(decoded>=requested||ended));
        });
        consume();changed.notify_all();return current;
    }
};
