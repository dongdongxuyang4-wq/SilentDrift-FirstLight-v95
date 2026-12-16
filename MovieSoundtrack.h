#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include "MovieAudio.h"

// Control methods and tick belong to the presentation thread.
// The decoder alone owns Media Foundation on its worker thread.
class MovieSoundtrack {
    static constexpr size_t BlockFrames=2048,BlockCount=4;
    struct Block {
        std::array<int16_t,BlockFrames*2> pcm{};
        WAVEHDR header{};
        bool prepared=false;
    };
    MovieAudioDecoder decoder;
    std::array<Block,BlockCount> blocks;
    HWAVEOUT device=nullptr;
    std::shared_ptr<const MovieAudioChunk> pending;
    size_t pendingFrame=0;
    uint32_t rate=0,channels=0;
    uint64_t submittedFrames=0,playedFrames=0;
    int64_t sourceOrigin=0;
    int volumePercent=65;
    float currentGain=0.f,targetGain=0.f;
    uint32_t gainFramesLeft=0;
    bool active=false,wantsPlay=false,devicePaused=true;
    std::string failure;
    static void check(MMRESULT value,const char* action){
        if(value!=MMSYSERR_NOERROR)throw std::runtime_error(std::string(action)+" ["+std::to_string(value)+"]");
    }
    void closeDevice(){
        if(device){
            waveOutReset(device);
            for(auto& block:blocks)if(block.prepared)
                waveOutUnprepareHeader(device,&block.header,sizeof(block.header));
            waveOutClose(device);
        }
        device=nullptr;
        for(auto& block:blocks){block.header={};block.prepared=false;}
        devicePaused=true;
    }
    void fail(std::string message){
        failure=std::move(message);
        closeDevice();decoder.stop();pending.reset();pendingFrame=0;
        wantsPlay=false;active=false;
    }
    void openDevice(){
        rate=pending->sampleRate;channels=pending->channels;sourceOrigin=pending->time;
        WAVEFORMATEX format{};
        format.wFormatTag=WAVE_FORMAT_PCM;
        format.nChannels=static_cast<WORD>(channels);
        format.nSamplesPerSec=rate;
        format.wBitsPerSample=16;
        format.nBlockAlign=static_cast<WORD>(channels*sizeof(int16_t));
        format.nAvgBytesPerSec=rate*format.nBlockAlign;
        HWAVEOUT opened=nullptr;
        check(waveOutOpen(&opened,WAVE_MAPPER,&format,0,0,CALLBACK_NULL),"Open movie output device");
        device=opened;
        check(waveOutPause(device),"Prepare paused movie output");
        devicePaused=true;
    }
    bool takePacket(){
        if(pending)return true;
        pending=decoder.read();
        pendingFrame=0;
        if(!pending)return false;
        if(!device){openDevice();return true;}
        if(pending->sampleRate!=rate||pending->channels!=channels)
            throw std::runtime_error("Movie output sample layout changed");
        const int64_t expected=sourceOrigin+static_cast<int64_t>(submittedFrames*10000000ull/rate);
        // Continuous mastered soundtracks should not silently lose or
        // concatenate a gap. Tiny rounding differences in codec PTS are allowed.
        if(pending->time<expected-20000||pending->time>expected+20000)
            throw std::runtime_error("Movie soundtrack has a timestamp discontinuity");
        return true;
    }
    void updatePosition(){
        if(!device)return;
        MMTIME value{};value.wType=TIME_SAMPLES;
        check(waveOutGetPosition(device,&value,sizeof(value)),"Read movie output clock");
        // Extend the 32-bit counter in its native units before converting to frames.
        // Only four blocks can advance between ticks. Ignore small backwards jumps.
        const auto extend=[](uint32_t raw,uint64_t previous){
            const uint32_t delta=raw-static_cast<uint32_t>(previous);
            return delta<0x80000000u?previous+delta:previous;
        };
        uint64_t position=0;
        if(value.wType==TIME_SAMPLES)position=extend(value.u.sample,playedFrames);
        else if(value.wType==TIME_BYTES){
            const uint64_t frameBytes=channels*sizeof(int16_t);
            position=extend(value.u.cb,playedFrames*frameBytes)/frameBytes;
        }else if(value.wType==TIME_MS){
            const uint64_t ms=extend(value.u.ms,playedFrames*1000ull/rate);
            position=ms*rate/1000;
        }
        else throw std::runtime_error("Movie output returned an unsupported playback clock");
        playedFrames=std::max(playedFrames,std::min(position,submittedFrames));
    }
    void applyTransport(){
        if(!device)return;
        if(wantsPlay&&devicePaused&&submittedFrames>playedFrames){
            check(waveOutRestart(device),"Resume movie soundtrack");
            devicePaused=false;
        }else if(!wantsPlay&&!devicePaused){
            check(waveOutPause(device),"Pause movie soundtrack");
            devicePaused=true;
        }
    }
public:
    MovieSoundtrack()=default;
    MovieSoundtrack(const MovieSoundtrack&)=delete;
    MovieSoundtrack& operator=(const MovieSoundtrack&)=delete;
    ~MovieSoundtrack(){stop();}
    void startFile(std::wstring file){
        stop();failure.clear();
        decoder.startFile(std::move(file));
        active=true;
    }
    void stop(){
        closeDevice();decoder.stop();pending.reset();pendingFrame=0;
        submittedFrames=playedFrames=0;rate=channels=0;sourceOrigin=0;
        wantsPlay=false;active=false;
    }
    void setVolume(int percent){volumePercent=std::clamp(percent,0,100);}
    void play(){
        wantsPlay=true;
        try{applyTransport();}catch(const std::exception& error){fail(error.what());}
    }
    void pause(){
        wantsPlay=false;
        try{applyTransport();updatePosition();}catch(const std::exception& error){fail(error.what());}
    }
    bool tick(){
        if(!active)return failure.empty();
        try{
            const auto decodingError=decoder.error();
            if(!decodingError.empty())throw std::runtime_error(decodingError);
            for(auto& block:blocks){
                if(block.prepared&&(block.header.dwFlags&WHDR_INQUEUE))continue;
                if(!takePacket())break;
                if(!block.prepared){
                    block.header.lpData=reinterpret_cast<LPSTR>(block.pcm.data());
                    block.header.dwBufferLength=static_cast<DWORD>(sizeof(block.pcm));
                    check(waveOutPrepareHeader(device,&block.header,sizeof(block.header)),"Prepare movie output block");
                    block.prepared=true;
                }
                const size_t frames=std::min(BlockFrames,pending->frames()-pendingFrame);
                // Fade in on the first queued frame. Carry each 10 ms ramp across packets.
                if(submittedFrames==0){
                    currentGain=targetGain=0.f;
                    gainFramesLeft=0;
                }
                const float requestedGain=volumePercent/100.f;
                if(requestedGain!=targetGain){
                    targetGain=requestedGain;
                    gainFramesLeft=std::max<uint32_t>(1,rate/100);
                }
                const size_t samples=frames*channels,offset=pendingFrame*channels;
                for(size_t frame=0;frame<frames;++frame){
                    if(gainFramesLeft){
                        currentGain+=(targetGain-currentGain)/gainFramesLeft;
                        if(--gainFramesLeft==0)currentGain=targetGain;
                    }
                    for(size_t channel=0;channel<channels;++channel){
                        const size_t i=frame*channels+channel;
                        const float sample=pending->pcm[offset+i]*currentGain;
                        block.pcm[i]=static_cast<int16_t>(std::clamp(sample,-32768.f,32767.f));
                    }
                }
                block.header.dwBufferLength=static_cast<DWORD>(samples*sizeof(int16_t));
                check(waveOutWrite(device,&block.header,sizeof(block.header)),"Queue movie output block");
                submittedFrames+=frames;pendingFrame+=frames;
                if(pendingFrame==pending->frames()){pending.reset();pendingFrame=0;}
            }
            updatePosition();applyTransport();
            if(!device&&decoder.finished())throw std::runtime_error("Movie soundtrack contains no audio packets");
        }catch(const std::exception& error){fail(error.what());return false;}
        return true;
    }
    bool readyForPlayback() const{return device&&submittedFrames>0;}
    bool paused() const{return !wantsPlay;}
    size_t queuedOutputBlocks() const{
        size_t count=0;
        for(const auto& block:blocks)if(block.prepared&&(block.header.dwFlags&WHDR_INQUEUE))++count;
        return count;
    }
    bool finished(){return active&&decoder.finished()&&!pending&&queuedOutputBlocks()==0;}
    double elapsedSeconds(){
        try{updatePosition();}catch(const std::exception& error){fail(error.what());}
        return rate?static_cast<double>(playedFrames)/rate:0;
    }
    double sourceTimeSeconds(){return static_cast<double>(sourceOrigin)/10000000.0+elapsedSeconds();}
    std::string error(){return failure.empty()?decoder.error():failure;}
};

