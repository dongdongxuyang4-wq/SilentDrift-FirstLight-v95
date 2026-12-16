#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <vector>

// No native audio calls on this route. Only the endpoint clock and WinMM
// outcomes are scripted. The owner, retry policy and mixer are production code.
namespace fault89 {
using Clock=std::chrono::steady_clock;
constexpr size_t Frames=1536,Values=Frames*2;
using Samples=std::array<int16_t,Values>;
inline uint32_t checksum(const void* data,size_t bytes){
    const auto* p=static_cast<const unsigned char*>(data);
    uint32_t bits=0xffffffffu;
    for(size_t i=0;i<bytes;++i){
        bits^=p[i];
        for(unsigned k=0;k<8;++k)bits=(bits>>1)^((bits&1u)?0xedb88320u:0u);
    }
    return ~bits;
}
inline void require89(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
inline void save89(const std::filesystem::path& file89,const std::vector<Samples>& audio89){
    std::ofstream out89(file89,std::ios::binary);
    const auto word89=[&](auto n89){out89.write(reinterpret_cast<const char*>(&n89),sizeof(n89));};
    const auto bytes89=static_cast<uint32_t>(audio89.size()*sizeof(Samples));
    out89.write("RIFF",4);word89(36u+bytes89);out89.write("WAVEfmt ",8);word89(16u);
    word89(uint16_t(1));word89(uint16_t(2));word89(32000u);word89(128000u);
    word89(uint16_t(4));word89(uint16_t(16));out89.write("data",4);word89(bytes89);
    for(const auto& part89:audio89)out89.write(reinterpret_cast<const char*>(part89.data()),sizeof(Samples));
    out89.close();
    require89(bool(out89),"Could not save device evidence");
}

class Script89 final : public ScoreOutput88,public WavePort89 {
    std::ofstream& log89;
    std::ofstream& attempts89;
    const bool music89;
    const Clock::time_point origin89=Clock::now();
    const DWORD caller89=GetCurrentThreadId();
    DWORD owner89=0;
    unsigned generation89=0;
    struct Slot89{
        WAVEHDR* header=nullptr;
        bool prepared=false,queued=false;
        unsigned serial=0;
        int block=-1;
        uint32_t tag=0;
    };
    std::array<Slot89,4> slots89{};
    unsigned sequence89=0;
    bool opened89=false;
    unsigned held89()const{
        unsigned total89=0;
        for(const auto& s89:slots89)if(s89.queued)++total89;
        return total89;
    }
    void record89(const char* operation89,MMRESULT result89=0,int slot89=-1,int block89=-1,
                  unsigned frames89=0,uint32_t crc89=0){
        const DWORD id89=GetCurrentThreadId();
        if(!owner89)owner89=id89;
        if(owner89!=id89||(id89==caller89)==music89)bad89=true;
        const auto wall89=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-origin89).count();
        log89<<(music89?"music":"effects")<<','<<step89<<','<<time89<<','<<id89<<','<<operation89<<','
             <<result89<<','<<generation89<<','<<slot89<<','<<block89<<','<<frames89<<','<<crc89<<','
             <<held89()<<','<<wall89<<'\n';
    }
    int slotOf89(WAVEHDR* packet89){
        for(unsigned j89=0;j89<slots89.size();++j89){
            if(!slots89[j89].header)slots89[j89].header=packet89;
            if(slots89[j89].header==packet89)return int(j89);
        }
        throw std::runtime_error("Extra driver slot");
    }
    void checkOwned89(){
        for(const auto& item89:slots89)if(item89.queued){
            const auto& h89=*item89.header;
            if(!(h89.dwFlags&WHDR_INQUEUE)||checksum(h89.lpData,h89.dwBufferLength)!=item89.tag)bad89=true;
        }
    }
public:
    unsigned step89=0;
    ULONGLONG time89=0;
    bool bad89=false;
    std::vector<Samples> reference89,returned89;
    Script89(std::ofstream& stream89,std::ofstream& pcm89,bool score89):
        log89(stream89),attempts89(pcm89),music89(score89){}
    bool closed89()const{return !opened89&&held89()==0&&!bad89;}
    ULONGLONG nowMs()const override{return time89;}
    WavePort89* port89()override{return this;}
    bool realtime()const override{return false;}
    bool writable(unsigned)override{throw std::runtime_error("Bypassed device submission");}
    bool write(unsigned,const int16_t*,int,int,float,float)override{throw std::runtime_error("Bypassed transport");}
    void incident(const char* label89,unsigned detail89)override{record89(label89,0,-1,-1,detail89);}
    void focus(bool paused89)override{record89(paused89?"freeze":"resume");}
    void natural89(){
        Slot89* oldest89=nullptr;
        for(auto& el89:slots89)if(el89.queued&&(!oldest89||el89.serial<oldest89->serial))oldest89=&el89;
        require89(oldest89!=nullptr,"Missing natural return");
        auto& h89=*oldest89->header;
        checkOwned89();
        if(music89){
            Samples received89{};
            std::memcpy(received89.data(),h89.lpData,sizeof(received89));
            returned89.push_back(received89);
        }
        oldest89->queued=false;
        h89.dwFlags=WHDR_PREPARED|WHDR_DONE;
        record89("return",0,int(oldest89-slots89.data()),oldest89->block,h89.dwBufferLength/(music89?4u:2u),oldest89->tag);
    }
    void apply(uint64_t serial89,int wanted89,int volume89,int sceneDuck89)override{
        require89(serial89==step89&&wanted89==int(MusicCue::Hull)&&volume89==65&&sceneDuck89==75,
                  "Unexpected device fault input");
        record89("tick");
        if(step89==4||step89==7||step89==18||step89==23||(step89>=28&&step89<=39))natural89();
    }
    bool effect(LPCWSTR bytes89,DWORD flags89)override{
        if(music89)bad89=true;
        if(!bytes89){record89("stop");return true;}
        const bool rejected89=step89==1||(flags89&SND_NOSTOP)!=0;
        if(!(flags89&SND_MEMORY)||!(flags89&SND_ASYNC))bad89=true;
        const auto* raw89=reinterpret_cast<const uint8_t*>(bytes89);
        uint32_t length89=0;
        std::memcpy(&length89,raw89+40,sizeof(length89));
        record89("play",rejected89?MMSYSERR_ERROR:0,-1,-1,length89/2,checksum(raw89+44,length89));
        return !rejected89;
    }
    MMRESULT call(Op op89,HWAVEOUT& handle89,WAVEHDR* packet89,WAVEFORMATEX* format89,HANDLE signal89)override{
        checkOwned89();
        const auto mock89=reinterpret_cast<HWAVEOUT>(this);
        if(op89==Op::Open){
            if(!format89||format89->nSamplesPerSec!=(music89?32000u:22050u)||
               format89->nChannels!=(music89?2u:1u)||format89->wBitsPerSample!=16u||
               (signal89!=nullptr)!=music89||opened89)bad89=true;
            const MMRESULT code89=step89==(music89?1u:3u)?MMSYSERR_BADDEVICEID:MMSYSERR_NOERROR;
            if(!code89){++generation89;handle89=mock89;opened89=true;}
            record89("open",code89);return code89;
        }
        if(!opened89||handle89!=mock89)bad89=true;
        if(op89==Op::Pause){record89("pause");return 0;}
        if(op89==Op::Restart){
            const MMRESULT code89=step89==20?MMSYSERR_ERROR:0;
            record89("restart",code89);return code89;
        }
        if(op89==Op::Reset){
            const MMRESULT code89=music89&&step89==9?WAVERR_STILLPLAYING:0;
            if(!code89)for(auto& el89:slots89)if(el89.queued){
                el89.queued=false;
                el89.header->dwFlags=WHDR_PREPARED|WHDR_DONE;
            }
            record89("reset",code89);return code89;
        }
        if(op89==Op::Close){
            for(const auto& el89:slots89)if(el89.prepared||el89.queued)bad89=true;
            const MMRESULT code89=music89&&step89==13?WAVERR_STILLPLAYING:0;
            if(!code89)opened89=false;
            record89("close",code89);return code89;
        }
        require89(packet89&&packet89->lpData&&(!music89||packet89->dwBufferLength==sizeof(Samples)),
                  "Unusable packet");
        const int pos89=slotOf89(packet89);
        auto& slot89=slots89[size_t(pos89)];
        if(slot89.queued)bad89=true;
        if(op89==Op::Prepare){
            if(slot89.prepared)bad89=true;
            slot89.prepared=true;packet89->dwFlags=WHDR_PREPARED;
            record89("prepare",0,pos89);return 0;
        }
        if(!slot89.prepared)bad89=true;
        if(op89==Op::Unprepare){
            const MMRESULT code89=music89&&step89==11?WAVERR_STILLPLAYING:0;
            if(!code89){slot89.prepared=false;packet89->dwFlags=0;}
            record89("unprepare",code89,pos89);return code89;
        }
        require89(op89==Op::Write,"Unexpected device operation");
        if(music89){
            Samples copy89{};
            std::memcpy(copy89.data(),packet89->lpData,sizeof(copy89));
            const auto found89=std::find(reference89.begin(),reference89.end(),copy89);
            slot89.block=found89==reference89.end()?-1:int(found89-reference89.begin());
            if(slot89.block<0)bad89=true;
            attempts89.write(packet89->lpData,sizeof(copy89));
        }
        const bool deny89=music89?(step89==4||step89==7||step89==8||step89==9):step89==6;
        if(!deny89){
            packet89->dwFlags=WHDR_PREPARED|WHDR_INQUEUE;
            slot89.queued=true;slot89.serial=++sequence89;
        }
        slot89.tag=checksum(packet89->lpData,packet89->dwBufferLength);
        const MMRESULT code89=deny89?MMSYSERR_ERROR:0;
        record89("write",code89,pos89,slot89.block,packet89->dwBufferLength/(music89?4u:2u),slot89.tag);
        return code89;
    }
};
}

inline int verifyMusicDevice89(const std::filesystem::path& output89){
    using fault89::require89;
    std::ofstream logFile89(output89/L"events.csv"),rawFile89(output89/L"attempts.pcm",std::ios::binary);
    require89(bool(logFile89)&&bool(rawFile89),"Cannot open recovery evidence");
    logFile89<<"case,step,ms,thread,api,result,generation,slot,block,frames,crc32,held,wall_us\n";
    fault89::Script89 musicProof89(logFile89,rawFile89,true);
    {
        auto baseline89=std::make_unique<MusicDeck>();
        baseline89->volume=65;
        musicProof89.reference89.resize(20);
        for(auto& block89:musicProof89.reference89)
            require89(baseline89->renderPcm(MusicCue::Hull,block89.data(),1536,75),"Unable to decode Hull");
    }
    {
        LiveMusic88 owner89;
        owner89.attach(&musicProof89);
        ScoreFrame88 scene89;
        scene89.wanted=MusicCue::Hull;scene89.volume=65;scene89.sceneDuck=75;
        constexpr unsigned times89[]={0,1999,2000,2048,2068,2088,2136,2176,2216,2300,5000,5499,5500,6499,
                                      6500,8499,8500,8548,8560,12560,12599,12600,12648,14147,14148,14198,18000};
        for(unsigned k89=1;k89<=40;++k89){
            musicProof89.step89=k89;
            musicProof89.time89=k89<=27?times89[k89-1]:18000u+(k89-27)*48u;
            if(k89==10||k89==19||k89==26){owner89.pauseForFocus();owner89.drain();}
            else owner89.post(scene89,true);
        }
        owner89.stop();
    }
    fault89::save89(output89/L"reference.wav",musicProof89.reference89);
    fault89::save89(output89/L"accepted.wav",musicProof89.returned89);
    fault89::Script89 effectsProof89(logFile89,rawFile89,false);
    {
        SoundDeck sounds89(effectsProof89);
        const auto mark89=[&](unsigned index89,unsigned time89){
            effectsProof89.step89=index89;
            effectsProof89.time89=time89;
        };
        mark89(1,0);sounds89.play(SoundDeck::Blade);
        mark89(2,100);sounds89.play(SoundDeck::Ring);
        mark89(3,200);sounds89.playFootstep(FootSurface::Water,1);
        mark89(4,2199);sounds89.playFootstep(FootSurface::Water,2);
        mark89(5,2200);sounds89.playFootstep(FootSurface::Water,3);
        mark89(6,2500);effectsProof89.natural89();sounds89.playFootstep(FootSurface::Water,4);
        mark89(7,4499);sounds89.playFootstep(FootSurface::Water,5);
        mark89(8,4500);sounds89.playFootstep(FootSurface::Water,6);
        mark89(9,4800);effectsProof89.natural89();sounds89.stop();
    }
    logFile89.close();rawFile89.close();
    require89(bool(logFile89)&&bool(rawFile89),"Could not write recovery evidence");
    require89(musicProof89.closed89()&&effectsProof89.closed89(),"Unreleased device or ownership violation");
    require89(musicProof89.returned89.size()==16&&std::equal(musicProof89.returned89.begin(),
              musicProof89.returned89.end(),musicProof89.reference89.begin()),"Recovery changed the returned PCM");
    return 0;
}
