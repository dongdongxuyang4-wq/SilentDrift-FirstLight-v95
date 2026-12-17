#pragma once
#include <mmsystem.h>
#include <new>
#include <condition_variable>
#include <chrono>
#include <cwchar>
#include <atomic>
#include <stdexcept>
#include <memory>
#include <mutex>
#include <stop_token>
#include <thread>
#include "Assets.h"
#include "World.h"
#include "GardenMusic138.h"
#include "SaltDuet145.h"

// Shared by music and the independent footstep channel. A review port may
// substitute the endpoints only. Buffer ownership and recovery stay in the decks.
struct WavePort89 {
    inline static std::atomic<bool> musicLost89=false,stepsLost89=false,effectLost89=false;
    enum class Op : unsigned {Open,Prepare,Write,Pause,Restart,Reset,Unprepare,Close,Count};
    virtual ~WavePort89()=default;
    virtual ULONGLONG nowMs()const{return GetTickCount64();}
    virtual void incident(const char*,unsigned){}
    virtual bool effect(LPCWSTR bytes,DWORD flags){
        return !effectLost89.load()&&PlaySoundW(bytes,nullptr,flags)!=FALSE;
    }
    virtual MMRESULT call(Op operation,HWAVEOUT& handle,WAVEHDR* packet=nullptr,
                          WAVEFORMATEX* format=nullptr,HANDLE signal=nullptr){
        switch(operation){
        case Op::Open:
            if(format->nChannels==2?musicLost89.load():stepsLost89.load())return MMSYSERR_NODRIVER;
            return waveOutOpen(&handle,WAVE_MAPPER,format,reinterpret_cast<DWORD_PTR>(signal),0,
                                         signal?CALLBACK_EVENT:CALLBACK_NULL);
        case Op::Prepare:return waveOutPrepareHeader(handle,packet,sizeof(WAVEHDR));
        case Op::Write:return waveOutWrite(handle,packet,sizeof(WAVEHDR));
        case Op::Pause:return waveOutPause(handle);
        case Op::Restart:return waveOutRestart(handle);
        case Op::Reset:return waveOutReset(handle);
        case Op::Unprepare:return waveOutUnprepareHeader(handle,packet,sizeof(WAVEHDR));
        case Op::Close:return waveOutClose(handle);
        default:return MMSYSERR_INVALPARAM;
        }
    }
    static WavePort89& native(){static WavePort89 port;return port;}
};

// First watch: the hull-like low note stays centred. Only the transient
// travels to one ear. Summing the two channels cancels the pan term.
struct WatchImpact105{
    static constexpr int rate=22050;
    static constexpr float shieldSpan=.083f,woundSpan=.111f;
    static constexpr float shape(float x) noexcept{
        x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);
    }
    static constexpr uint32_t step(double hz) noexcept{
        return uint32_t(hz*(4294967296.0/rate)+.5);
    }
    static constexpr float pulse(uint32_t p) noexcept{
        const float x=float(p>>16)*(1.f/32768.f)-1.f;
        return -4.f*x*(1.f-(x<0.f?-x:x));
    }
    uint32_t seed=0x5f4d8c19u;
    float texture=0.f,bodyNoise=0.f;
    void frame(int i,bool wound,int side,float& l,float& r) noexcept{
        const float t=float(i)/rate,span=wound?woundSpan:shieldSpan;
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        const float grit=float(seed>>16)*(1.f/32768.f)-1.f;
        texture+=(grit-texture)*.26f;bodyNoise+=(texture-bodyNoise)*.050f;
        const float attack=shape(t/.0012f),fall=shape(1.f-t/span);
        const uint32_t p=uint32_t(i),q=p*step(wound?126.0:242.0);
        const float center=fall*fall*(pulse(q)*(wound?.37f:.21f)+bodyNoise*(wound?.50f:.24f));
        const float click=shape(1.f-t/(wound?.017f:.029f));
        const float hollow=shape(1.f-t/(wound?.033f:.057f));
        const float edge=click*(wound?.35f*(texture-bodyNoise)+.11f*(grit-texture):.31f*(grit-texture))
            +hollow*hollow*(wound?.12f*pulse(p*step(411.0)):.22f*pulse(p*step(509.0))+.085f*pulse(p*step(1371.0)));
        const float pan=float(side)*.23f;
        l=attack*(center+edge*(.84f-pan));r=attack*(center+edge*(.84f+pan));
    }
};

class SoundDeck{
public:
    enum Sample{Blade,Impact,Perfect,Trace,Ring,Success,Horn,Interference,WitnessRecord,RecallMotif,
        WadeSoft,WadeFirm,DeckSoft,DeckFirm,SoilSoft,SoilFirm,StoneSoft,StoneFirm,CryoRelease,LinSignal,TapShort,TapLong,
        ShoreWestBell,ShoreEastClock,ShoreWestComplete,ShoreEastComplete,ShoreWindow,
        ReactorLatch,LogbookCommit,BridgePort,BridgeStarboard,BridgePortLast,BridgeStarboardLast,
        VaultWind,VaultRewind,VaultEngage,VaultSlip,VaultRelease,
        BeaconShoreLights,BeaconUplink,BeaconShoreAnswer,BeaconRadioAnswer,
        WestPrime,WestRelay,WestBleed,EastBolts,EastValve,
        MastHeel,MastToe,MastCatch,MastUnwind,MastWestSeal,MastEastSeal,
        MastWestSend,MastEastSend,MastPair,MastUnlock,GuardSeat103,GuardReturn103,
        WatchShieldL105,WatchShieldC105,WatchShieldR105,WatchWoundL105,WatchWoundC105,WatchWoundR105,ArchiveFolio118,RampSoft119,RampFirm119,LookoutSoft119,LookoutFirm119,ArchiveWax127,WellDraw139,WellExhale139,BulkheadNear141,BulkheadRepeat141,BulkheadAnswer141,Count};
    static bool isBridgeLamp(Sample id){return id>=BridgePort&&id<=BridgeStarboardLast;}
    static bool isPumpAction(Sample id){return id>=WestPrime&&id<=EastValve;}
    static bool isMastAction(Sample id){return id>=MastHeel&&id<=MastUnlock;}
    static constexpr float ReleaseTime=4.55f,LeafTime=5.38f,SeatTime=8.66f,ReplyGap=.58f;
    static std::vector<uint8_t> wakePreview(Sample id){return compose(id,1.f);}
    // A fixed reference envelope keeps the wrist display legible even with SFX muted.
    static float wakeLevel(Sample cue,float age){
        if(cue<LinSignal||cue>TapLong||age<0.f||age>=2.1f)return 0.f;
        static const auto bands=[](){
            std::array<std::array<float,252>,3> shape{};
            for(int track=0;track<3;++track){
                const auto bytes=compose(static_cast<Sample>(int(LinSignal)+track),1.f);
                const int count=static_cast<int>((bytes.size()-WaveHeaderBytes)/2);
                for(int window=0;window<252;++window){
                    const int begin=window*EffectRate/120;
                    const int end=std::min(count,(window+1)*EffectRate/120);
                    if(begin>=end)break;
                    float energy=0.f;
                    for(int frameIndex=begin;frameIndex<end;++frameIndex){
                        const size_t offset=WaveHeaderBytes+size_t(frameIndex)*2;
                        const int raw=int(bytes[offset])+(int(bytes[offset+1])<<8);
                        const float amp=float(raw>=32768?raw-65536:raw)/32768.f;
                        energy+=amp*amp;
                    }
                    shape[track][window]=std::min(1.f,4.8f*std::sqrt(energy/float(end-begin)));
                }
            }
            return shape;
        }();
        const auto& band=bands[int(cue)-int(LinSignal)];
        const float position=age*120.f;
        const int bin=std::min(251,int(position));
        return mix(band[bin],band[std::min(251,bin+1)],position-float(bin));
    }
    void warmWake(){
        (void)wakeLevel(LinSignal,0.f);
        if(!audible())return;
        for(auto id:{CryoRelease,LinSignal,TapShort,TapLong})
            if(clips[id].empty())clips[id]=compose(id,volumePercent/100.f);
    }
    static Sample footstepSound(FootSurface surface,unsigned contact,ShipDeck deck119=ShipDeck::Lower){
        constexpr Sample first[]{DeckSoft,SoilSoft,StoneSoft,WadeSoft};
        Sample base119=first[static_cast<int>(surface)];
        if(surface==FootSurface::Metal){
            if(deck119==ShipDeck::Ramp)base119=RampSoft119;
            else if(deck119==ShipDeck::Lookout)base119=LookoutSoft119;
        }
        return static_cast<Sample>(static_cast<int>(base119)+((contact&1u)?0:1));
    }
    static std::vector<uint8_t> footstepPreview(FootSurface surface,unsigned contact){
        return compose(footstepSound(surface,contact),1.f);
    }
    static std::vector<uint8_t> waterStepPreview(unsigned contact){return footstepPreview(FootSurface::Water,contact);}
    bool enabled=true;
    // The isolated A08 window observes actual requests at the device boundary.
    // It never submits a clip to PlaySound or opens a wave output device.
    struct FocusTapeA08{
        bool observe=false;
        unsigned effects=0,steps=0,stops=0;
        Sample last=Count;
        size_t clipBytes=0;
    } focusTape;
    SoundDeck()=default;
    explicit SoundDeck(WavePort89& output):effects89(&output){}
    SoundDeck(const SoundDeck&)=delete;
    SoundDeck& operator=(const SoundDeck&)=delete;
    ~SoundDeck(){
        stop();
        if(playing89){
            parkEffect89();
            (void)reserve89.release();
            if(effects89==&WavePort89::native())WavePort89::effectLost89.store(true);
        }
        if(step89&&!releaseStep89()){
            // The driver can still dereference the header and its PCM.
            (void)step89.release();
            if(effects89==&WavePort89::native())WavePort89::stepsLost89.store(true);
            OutputDebugStringW(L"Footstep driver retained its buffer.\n");
        }
    }
    int volume() const{return volumePercent;}
    bool audible() const{return enabled&&volumePercent>0;}
    void setVolume(int percent){
        percent=std::clamp(percent,0,100);
        if(percent==volumePercent)return;
        stop();
        parkEffect89();
        volumePercent=percent;
        for(auto& clip:clips)clip.clear();
        for(auto& clip:asternLamps)clip.clear();
        if(warmWorker111.joinable())warmWorker111.request_stop();
    }
    bool play(Sample sample,bool waitForSilence=false,bool facingAft=false){
        if(!audible()||static_cast<size_t>(sample)>=clips.size())return false;
        const bool mirrorLamp=facingAft&&isBridgeLamp(sample);
        auto& clip=mirrorLamp?asternLamps[size_t(sample)-size_t(BridgePort)]:clips[sample];
        if(clip.empty()){
            if(!mirrorLamp)adoptPrepared111(sample,clip);
            if(clip.empty())clip=compose(sample,volumePercent/100.f,mirrorLamp);
        }
        if(focusTape.observe){
            ++focusTape.effects;focusTape.last=sample;focusTape.clipBytes=clip.size();
            return !clip.empty();
        }
        const DWORD flags=SND_MEMORY|SND_ASYNC|SND_NODEFAULT|(waitForSilence?SND_NOSTOP:0);
        if(!reserve89)reserve89=std::make_unique<std::vector<uint8_t>>();
        const bool submitted=effects89->effect(reinterpret_cast<LPCWSTR>(clip.data()),flags);
        if(submitted){lastEffect=sample;playing89=&clip;reserve89->clear();}
        return submitted;
    }
    // The desktop submits contact edges to the native PCM lane. The
    // synchronous port remains the exact path for A08 and injected ports.
    void postFootstep98(FootSurface surface,unsigned contact,ShipDeck deck119=ShipDeck::Lower){
        if(!audible())return;
        const Sample sample119=footstepSound(surface,contact,deck119);
        if(focusTape.observe||step89||effects89!=&WavePort89::native()){
            (void)playFootstepSample119(sample119);return;
        }
        if(!steps98.joinable()){
            try{
                const int gain98=volumePercent;
                const auto bank111=warmBank111;
                steps98=std::jthread([this,gain98,bank111](std::stop_token stop98){
                    // Only this owner touches the PCM storage and WAVEHDR.
                    // Its destructor retains buffers if a driver rejects reset.
                    SoundDeck output98(*effects89);
                    output98.setVolume(gain98);
                    output98.warmBank111=bank111;
                    for(;;){
                        Contact98 cmd98{};
                        {
                            std::unique_lock lock98(stepLock98);
                            stepSignal98.wait(lock98,[&]{return stop98.stop_requested()||pending98.ready;});
                            if(stop98.stop_requested())break;
                            cmd98=pending98;pending98.ready=false;
                        }
                        if(effects89->nowMs()-cmd98.when>130u)continue;
                        bool needsEffect98=false;
                        try{
                            (void)output98.playFootstepSample119(cmd98.sample119,&needsEffect98);
                        }catch(...){needsEffect98=true;}
                        if(needsEffect98){
                            std::lock_guard lock98(stepLock98);
                            deferred98=cmd98;
                        }
                    }
                });
            }catch(const std::system_error&){
                (void)playFootstepSample119(sample119);return;
            }
        }
        {
            std::lock_guard lock98(stepLock98);
            // A stalled device must not create a train of overdue sounds.
            pending98={sample119,effects89->nowMs(),true};
        }
        stepSignal98.notify_one();
    }
    void drainFallback98(){
        prepareEffects111();
        if(!steps98.joinable())return;
        Contact98 cmd98{};
        {
            std::lock_guard lock98(stepLock98);
            cmd98=deferred98;deferred98.ready=false;
        }
        if(cmd98.ready&&audible()&&effects89->nowMs()-cmd98.when<=130u)
            (void)play(cmd98.sample119,true);
    }
    bool playFootstep(FootSurface surface,unsigned contact,bool* routeEffect98=nullptr){
        return playFootstepSample119(footstepSound(surface,contact),routeEffect98);
    }
    bool playFootstepSample119(Sample sample,bool* routeEffect98=nullptr){
        if(!audible())return false;
        if(focusTape.observe){++focusTape.steps;return true;}
        const auto now89=effects89->nowMs();
        const auto fallback98=[&](){
            if(routeEffect98)*routeEffect98=true;
            else (void)play(sample,true);
        };
        if(now89<nextStep89){fallback98();return false;}
        if(!step89)step89=std::make_unique<StepOutput89>();
        auto& stream89=*step89;
        if(stream89.retiring&&!releaseStep89()){nextStep89=now89+2000u;return false;}
        if(!stream89.device){
            WAVEFORMATEX format{WAVE_FORMAT_PCM,1,EffectRate,EffectRate*2,2,16,0};
            HWAVEOUT opened89=nullptr;
            if(effects89->call(StepOp89::Open,opened89,nullptr,&format)!=MMSYSERR_NOERROR){
                nextStep89=now89+2000u;fallback98();return false;
            }
            stream89.device=opened89;
        }
        if(stream89.prepared){
            if((stream89.header.dwFlags&(WHDR_DONE|WHDR_INQUEUE))!=WHDR_DONE){
                if(now89-stream89.issued<1500u)return false;
                return failStep89();
            }
            if(effects89->call(StepOp89::Unprepare,stream89.device,&stream89.header)!=MMSYSERR_NOERROR)return failStep89();
            stream89.prepared=false;
        }
        auto& clip=clips[sample];
        if(clip.empty()){
            adoptPrepared111(sample,clip);
            if(clip.empty())clip=compose(sample,volumePercent/100.f);
        }
        stream89.pcm.assign(clip.begin()+WaveHeaderBytes,clip.end());
        stream89.header={};
        stream89.header.lpData=reinterpret_cast<LPSTR>(stream89.pcm.data());
        stream89.header.dwBufferLength=static_cast<DWORD>(stream89.pcm.size());
        if(effects89->call(StepOp89::Prepare,stream89.device,&stream89.header)!=MMSYSERR_NOERROR)return failStep89();
        stream89.prepared=true;
        if(effects89->call(StepOp89::Write,stream89.device,&stream89.header)!=MMSYSERR_NOERROR)return failStep89();
        stream89.issued=now89;
        return true;
    }
    void toggle(){
        enabled=!enabled;
        if(!enabled)stop();
    }
    // PlaySound is a single asynchronous effects channel. A later successful
    // play owns it; never reset footsteps or music when cancelling one cue.
    void stopEffect(Sample id){
        if(id!=Count&&lastEffect==id&&effects89->effect(nullptr,0)){
            lastEffect=Count;playing89=nullptr;
            if(reserve89)reserve89->clear();
        }
    }
    void stop(){
        if(steps98.joinable()){
            {
                std::lock_guard lock98(stepLock98);
                steps98.request_stop();
            }
            stepSignal98.notify_one();
            steps98.join();
            pending98={};deferred98={};
        }
        if(focusTape.observe){++focusTape.stops;return;}
        stopEffect(lastEffect);
        if(step89&&!releaseStep89())nextStep89=effects89->nowMs()+2000u;
    }
private:
    static constexpr int EffectRate=22050;
    static constexpr size_t WaveHeaderBytes=44;
    Sample lastEffect=Count;
    std::vector<uint8_t>* playing89=nullptr;
    std::unique_ptr<std::vector<uint8_t>> reserve89;
    void parkEffect89(){
        // Failed asynchronous cancellation: retain the exact allocation, even
        // for the reversed lamp bank, before changing the volume cache.
        if(playing89&&playing89!=reserve89.get()){
            reserve89->swap(*playing89);
            playing89=reserve89.get();
        }
    }
    struct Contact98{
        Sample sample119=DeckSoft;
        ULONGLONG when=0;
        bool ready=false;
    };
    std::mutex stepLock98;
    std::condition_variable stepSignal98;
    Contact98 pending98{},deferred98{};
    std::jthread steps98;
    // Immutable, per-gain WAVs. The preparer has no device, owner pointer
    // or command queue; asynchronous playback still owns the usual caches.
    static constexpr std::array<Sample,30> warmCues111{
        DeckSoft,DeckFirm,GuardSeat103,GuardReturn103,Blade,Impact,Perfect,
        WatchShieldC105,WatchWoundC105,WatchShieldL105,WatchShieldR105,
        WatchWoundL105,WatchWoundR105,WadeSoft,WadeFirm,StoneSoft,StoneFirm,
        SoilSoft,SoilFirm,Ring,Trace,RampSoft119,RampFirm119,LookoutSoft119,LookoutFirm119,
        WellDraw139,WellExhale139,BulkheadNear141,BulkheadRepeat141,BulkheadAnswer141
    };
    struct PreparedEffects111{
        const int volume111;
        std::array<std::vector<uint8_t>,warmCues111.size()> wave111;
        std::atomic<size_t> ready111{0};
        std::atomic<bool> done111{false};
        explicit PreparedEffects111(int volume):volume111(volume){}
    };
    std::shared_ptr<PreparedEffects111> warmBank111;
    std::jthread warmWorker111;
    bool warmUnavailable111=false;
    void adoptPrepared111(Sample sample111,std::vector<uint8_t>& clip111){
        const auto* bank111=warmBank111.get();
        if(!bank111||bank111->volume111!=volumePercent)return;
        const size_t ready111=bank111->ready111.load(std::memory_order_acquire);
        for(size_t i111=0;i111<ready111;++i111)if(warmCues111[i111]==sample111){
            // Never move a published buffer: physical steps and the fallback
            // can need the same clip. Their normal lifetimes stay separate.
            clip111=bank111->wave111[i111];
            return;
        }
    }
    void prepareEffects111() noexcept{
        if(warmUnavailable111||!audible()||focusTape.observe||effects89!=&WavePort89::native())return;
        if(warmBank111&&warmBank111->volume111==volumePercent&&
           !warmWorker111.get_stop_token().stop_requested())return;
        if(warmWorker111.joinable()){
            if(!warmBank111->done111.load(std::memory_order_acquire))return;
            warmWorker111.join();
        }
        try{
            auto bank111=std::make_shared<PreparedEffects111>(volumePercent);
            std::jthread worker111([bank111](std::stop_token token111) noexcept{
                (void)SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
                try{
                    const float gain111=static_cast<float>(bank111->volume111)/100.f;
                    for(size_t i111=0;i111<warmCues111.size()&&!token111.stop_requested();++i111){
                        bank111->wave111[i111]=compose(warmCues111[i111],gain111);
                        bank111->ready111.store(i111+size_t{1},std::memory_order_release);
                    }
                }catch(...){/* cold path remains available */}
                bank111->done111.store(true,std::memory_order_release);
            });
            warmBank111=std::move(bank111);
            warmWorker111=std::move(worker111);
        }catch(...){warmUnavailable111=true;}
    }
    using StepOp89=WavePort89::Op;
    struct StepOutput89{
        HWAVEOUT device=nullptr;
        WAVEHDR header{};
        std::vector<uint8_t> pcm;
        ULONGLONG issued=0;
        bool prepared=false,retiring=false;
    };
    WavePort89* effects89=&WavePort89::native();
    std::unique_ptr<StepOutput89> step89;
    ULONGLONG nextStep89=0;
    bool releaseStep89(){
        auto& stream89=*step89;
        if(!stream89.device)return true;
        stream89.retiring=true;
        if(stream89.prepared){
            if(effects89->call(StepOp89::Reset,stream89.device)!=MMSYSERR_NOERROR||
               (stream89.header.dwFlags&WHDR_INQUEUE)||
               effects89->call(StepOp89::Unprepare,stream89.device,&stream89.header)!=MMSYSERR_NOERROR)return false;
            stream89.prepared=false;
        }
        if(effects89->call(StepOp89::Close,stream89.device)!=MMSYSERR_NOERROR)return false;
        stream89.device=nullptr;stream89.retiring=false;return true;
    }
    bool failStep89(){
        nextStep89=effects89->nowMs()+2000u;
        releaseStep89();
        return false;
    }
    int volumePercent=100;
    std::array<std::vector<uint8_t>,Count> clips;
    std::array<std::vector<uint8_t>,BridgeStarboardLast-BridgePort+1> asternLamps;
    static std::vector<uint8_t> compose(Sample sample,float gain,bool mirrorLamp=false){
        const std::array<float,Count> duration={.151f,.22f,.34f,.54f,.29f,.64f,2.45f,.18f,2.82f,2.24f,
            .244f,.264f,.168f,.192f,.157f,.174f,.185f,.209f,6.45f,2.02f,.61f,1.47f,
            .68f,.56f,1.12f,1.12f,.144f,1.24f,.69f,.48f,.48f,.91f,.91f,
            .215f,.185f,.174f,.132f,.86f,3.12f,1.31f,1.86f,1.09f,
            .68f,.39f,.32f,.49f,.43f,
            .23f,.31f,.43f,.25f,.36f,.36f,1.24f,1.24f,.86f,1.43f,.150f,.240f,
            WatchImpact105::shieldSpan,WatchImpact105::shieldSpan,WatchImpact105::shieldSpan,
            WatchImpact105::woundSpan,WatchImpact105::woundSpan,WatchImpact105::woundSpan,.387f,.184f,.204f,.159f,.178f,.896f,.800f,1.250f,.540f,.580f,.780f};
        const std::array<float,Count> pitch={310,140,610,280,480,570,73.4f,109,0,0,181,157,132,116,84,74,106,94,0,0,0,0,
            659.26f,659.26f,659.26f,659.26f,587.33f,82.41f,493.88f,
            329.63f,493.88f,329.63f,493.88f,186.f,234.f,151.f,127.f,96.f,
            349.228f,349.228f,391.995f,391.995f,
            146.832f,293.665f,146.832f,176.f,110.f,
            293.665f,440.f,587.33f,293.665f,293.665f,440.f,293.665f,440.f,293.665f,146.832f,293.665f,293.665f,0,0,0,0,0,0,0,114.f,104.f,174.f,157.f,0.f,0.f,0.f,0.f,0.f,0.f};
        const float span=duration[sample],freq=pitch[sample];
        constexpr int rate=EffectRate;
        const int n=int(rate*span);
        std::vector<uint8_t> wave;
        const bool shipAction=sample==ReactorLatch||sample==LogbookCommit;
        const bool vaultMechanism=sample>=VaultWind&&sample<=VaultRelease;
        const bool beaconSound=sample>=BeaconShoreLights&&sample<=BeaconRadioAnswer;
        const bool incoming105=sample>=WatchShieldL105&&sample<=WatchWoundR105;
        const int channels=((sample>=BulkheadNear141&&sample<=BulkheadAnswer141)||sample==WellDraw139||sample==WellExhale139||sample==ArchiveWax127||sample==ArchiveFolio118||incoming105||shipAction||isBridgeLamp(sample)||vaultMechanism||beaconSound||
                            isPumpAction(sample)||isMastAction(sample))?2:1;
        const int frameBytes=channels*2;
        wave.reserve(WaveHeaderBytes+size_t(n)*size_t(frameBytes));
        const auto word=[&](uint32_t value,int bytes){for(int i=0;i<bytes;i++)wave.push_back(uint8_t(value>>(i*8)));};
        const auto tag=[&](const char* name){wave.insert(wave.end(),name,name+4);};
        tag("RIFF");word(36+n*frameBytes,4);tag("WAVE");tag("fmt ");word(16,4);word(1,2);word(channels,2);
        word(rate,4);word(frameBytes*rate,4);word(frameBytes,2);word(16,2);tag("data");word(n*frameBytes,4);
        if(sample>=BulkheadNear141&&sample<=BulkheadAnswer141){
            // Palm through painted steel, fully different from Lin's distant two-knock wake.
            const int hit141=int(sample)-int(BulkheadNear141);
            const bool third141=hit141==2;
            const float bow141=third141?.88f:hit141==1?1.065f:1.f;
            const float level141=third141?.76f:hit141==1?.88f:1.f;
            uint32_t rng141=0xa61d4b99u+uint32_t(hit141)*5u;
            float dull141=0.f;
            const auto body141=[](float at141,float hz141,float damp141,float phase141) {
                return std::sin((2.f*PI*hz141)*at141+phase141)*std::exp(-damp141*at141);
            };
            const auto plate141=[&](float at141){
                if(at141<=0.f)return 0.f;
                const float rise141=smooth(at141/.0032f);
                const float lower141=body141(at141,101.f*bow141,third141?6.4f:11.4f,.13f)+
                    .52f*body141(at141,208.5f*bow141,third141?9.6f:14.5f,.42f);
                const float edge141=body141(at141,383.f*bow141,third141?23.f:15.f,.07f)+
                    .34f*body141(at141,618.7f*bow141,third141?33.f:25.f,-.23f);
                return rise141*(.56f*lower141+(third141?.19f:.28f)*edge141);
            };
            for(int i141=0;i141<n;++i141){
                const float t141=float(i141)/rate;
                rng141^=rng141<<13;rng141^=rng141>>17;rng141^=rng141<<5;
                const float raw141=float(rng141>>16)*(1.f/32768.f)-1.f;
                dull141+=(raw141-dull141)*.21f;
                const float paint141=(third141?.11f:.18f)*dull141*smooth(t141/.0009f)*std::exp(-96.f*t141);
                const float steel141=plate141(t141);
                const float end141=level141*gain*12200.f*smooth((span-t141)/.07f);
                const auto emit141=[&](float v141){
                    word(static_cast<uint16_t>(static_cast<int16_t>(std::clamp(v141*end141,-32767.f,32767.f))),2);
                };
                // Scene-local left edge with returning, darker corridor reflections on the right.
                emit141(1.04f*steel141+paint141+.16f*plate141(t141-.027f)+.071f*plate141(t141-.063f));
                emit141(.56f*steel141+.43f*paint141+.21f*plate141(t141-.044f)+.095f*plate141(t141-.095f));
            }
            return wave;
        }
        if(sample==WellDraw139||sample==WellExhale139){
            // Banded air through a column plus two damped glass modes, not a voiced breath.
            const bool drawing139=sample==WellDraw139;
            const float a139=2.f*.960f*std::cos(2.f*PI*(drawing139?392.f:307.f)/rate);
            const float b139=2.f*.948f*std::cos(2.f*PI*(drawing139?705.f:641.f)/rate);
            uint32_t seed139=drawing139?0x1ca4c71fu:0x7636d819u;
            float fast139=0.f,slow139=0.f,l139=0.f,ll139=0.f,h139=0.f,hh139=0.f;
            std::array<float,1024> taps139{};
            for(int i139=0;i139<n;++i139){
                const float t139=float(i139)/rate;
                seed139^=seed139<<13;seed139^=seed139>>17;seed139^=seed139<<5;
                const float air139=float(seed139>>16)*(1.f/32768.f)-1.f;
                fast139+=(air139-fast139)*.27f;slow139+=(fast139-slow139)*.026f;
                const float grain139=fast139-slow139;
                const float low139=.065f*grain139+a139*l139-.9216f*ll139;
                const float high139=.038f*grain139+b139*h139-.898704f*hh139;
                ll139=l139;l139=low139;hh139=h139;h139=high139;
                const float rise139=drawing139?.48f:.14f, fall139=drawing139?.29f:1.07f;
                const float breath139=smooth(t139/rise139)*smooth((span-t139)/fall139);
                const float struck139=smooth((t139-(drawing139?.53f:.12f))/.026f)*
                    (1.f-smooth((t139-(drawing139?.55f:.22f))/(drawing139?.14f:.43f)));
                const float dry139=breath139*(.24f*grain139+.32f*l139)
                    +struck139*(.047f*grain139+.16f*h139);
                const size_t p139=static_cast<size_t>(i139);
                const float short139=taps139[(p139+1024u-317u)&1023u];
                const float long139=taps139[(p139+1024u-743u)&1023u];
                taps139[p139&1023u]=dry139;
                const float push139=drawing139?.055f:-.042f;
                const float amp139=12600.f*gain*smooth((span-t139)/.048f);
                const auto emit139=[&](float x139){
                    word(static_cast<uint16_t>(static_cast<int16_t>(
                        std::clamp(x139*amp139,-32767.f,32767.f))),2);
                };
                emit139((1.f-push139)*dry139+.095f*short139+.042f*long139);
                emit139((1.f+push139)*dry139+.041f*short139+.113f*long139);
            }
            return wave;
        }
        if(sample==ArchiveWax127){
            // A wax edge gives twice. One stiff leaf lifts, catches and relaxes.
            // No chime, drawer or latch. Reflect the same sheet, not extra noise.
            const auto stroke127=[](float t,float start,float attack,float length){
                const float u=t-start;
                if(u<=0.f||u>=length)return 0.f;
                return smooth(u/attack)*smooth((length-u)/(length-attack));
            };
            uint32_t seed127=0x30bc128fu;
            float silk127=0.f,leaf127=0.f,flap127=0.f,air127=0.f,wall127=0.f;
            std::array<float,1024> echo127{};
            for(int i127=0;i127<n;++i127){
                const float t127=static_cast<float>(i127)/static_cast<float>(rate);
                seed127^=seed127<<13;seed127^=seed127>>17;seed127^=seed127<<5;
                const float raw127=float(seed127>>16)*(1.f/32768.f)-1.f;
                silk127+=.65f*(raw127-silk127);
                leaf127+=.26f*(silk127-leaf127);
                flap127+=.105f*(leaf127-flap127);
                air127+=.038f*(flap127-air127);
                const float edge127=silk127-leaf127,grain127=leaf127-flap127;
                const float body127=flap127-air127;
                const float wax127=(.50f*edge127+.62f*grain127)*
                    (stroke127(t127,0.f,.0008f,.015f)+.53f*stroke127(t127,.022f,.0015f,.009f))+
                    .82f*body127*stroke127(t127,.004f,.0034f,.059f);
                const float pull127=stroke127(t127,.043f,.071f,.293f);
                const float turn127=stroke127(t127,.235f,.145f,.426f);
                const float tip127=stroke127(t127,.629f,.043f,.209f);
                const float fold127=.51f*stroke127(t127,.174f,.0024f,.023f)+
                    .36f*stroke127(t127,.305f,.0031f,.035f)+
                    .21f*stroke127(t127,.539f,.005f,.027f);
                const float dry127=wax127+(.35f*grain127+.19f*edge127)*pull127+
                    (.50f*body127+.23f*grain127)*turn127+(.21f*grain127+.35f*body127)*tip127+
                    (.33f*edge127+.61f*grain127)*fold127;
                const size_t cursor127=static_cast<size_t>(i127);
                const auto tap127=[&](size_t frames){return echo127[(cursor127+1024u-frames)&1023u];};
                wall127+=.39f*(dry127-wall127);
                echo127[cursor127&1023u]=wall127;
                const float pan127=.085f+.047f*pull127-.061f*turn127;
                const float l127=(1.f-pan127)*dry127+.168f*tap127(269)+.072f*tap127(941);
                const float r127=(1.f+pan127)*dry127+.135f*tap127(433)+.082f*tap127(757);
                const float amp127=10400.f*gain*smooth((span-t127)/.026f);
                const auto emit127=[&](float x){
                    word(static_cast<uint16_t>(static_cast<int16_t>(
                        std::clamp(x*amp127,-32767.f,32767.f))),2);
                };
                emit127(l127);emit127(r127);
            }
            return wave;
        }
        if(sample==ArchiveFolio118){
            // Two fibers, a short brass catch, then the nearby wooden box.
            // Unpitched and dry: not a second mast or ship-horn voice.
            const auto swipe118=[](float t118,float at118,float attack118,float end118){
                const float age118=t118-at118;
                return smooth(age118/attack118)*smooth((end118-age118)/(end118-attack118));
            };
            const auto knock118=[](float age118,float hz118,float loss118){
                if(age118<=0.f)return 0.f;
                return smooth(age118/.0017f)*std::sin(2.f*PI*hz118*age118)*std::exp(-age118*loss118);
            };
            float grainL118=0.f,grainR118=0.f,edgeL118=0.f,edgeR118=0.f;
            for(int i118=0;i118<n;++i118){
                const float t118=static_cast<float>(i118)/static_cast<float>(rate);
                const uint32_t tick118=static_cast<uint32_t>(i118);
                const float rawL118=rand01(tick118*953u+817u)*2.f-1.f,rawR118=rand01(tick118*701u+157u)*2.f-1.f;
                grainL118+=(rawL118-grainL118)*.34f;grainR118+=(rawR118-grainR118)*.32f;
                edgeL118+=(grainL118-edgeL118)*.085f;edgeR118+=(grainR118-edgeR118)*.071f;
                const float fiberL118=grainL118-edgeL118,fiberR118=grainR118-edgeR118;
                const float paperL118=fiberL118*(.47f*swipe118(t118,.006f,.018f,.105f)+
                      .24f*swipe118(t118,.037f,.004f,.023f));
                const float paperR118=fiberR118*(.43f*swipe118(t118,.052f,.021f,.093f)+
                      .22f*swipe118(t118,.092f,.003f,.019f));
                const float seat118=t118-.154f;
                const float latch118=.235f*knock118(seat118,237.f,49.f)+.115f*knock118(seat118,863.f,96.f)
                    +.068f*knock118(seat118,1329.f,116.f)+.17f*fiberL118*swipe118(t118,.154f,.002f,.013f);
                const float wood118=.20f*knock118(seat118-.019f,129.f,36.f)+.09f*knock118(seat118-.019f,211.f,45.f);
                const float tail118=gain*10900.f*smooth((span-t118)/.060f);
                word(static_cast<uint16_t>(static_cast<int16_t>(
                    (paperL118+.56f*paperR118+latch118+wood118+.040f*knock118(seat118-.046f,277.f,40.f))*tail118)),2);
                word(static_cast<uint16_t>(static_cast<int16_t>(
                    (paperR118+.56f*paperL118+latch118+wood118+.039f*knock118(seat118-.058f,272.f,43.f))*tail118)),2);
            }
            return wave;
        }
        if(incoming105){
            const bool wound105=sample>=WatchWoundL105;
            const int side105=int(sample)-int(wound105?WatchWoundL105:WatchShieldL105)-1;
            static_assert(EffectRate==WatchImpact105::rate);
            WatchImpact105 synth105;
            for(int i=0;i<n;++i){
                float l105,r105;synth105.frame(i,wound105,side105,l105,r105);
                word(static_cast<uint16_t>(static_cast<int16_t>(l105*gain*9500.f)),2);
                word(static_cast<uint16_t>(static_cast<int16_t>(r105*gain*9500.f)),2);
            }
            return wave;
        }
        if(sample==GuardSeat103||sample==GuardReturn103){
            // "扣弦 / 回锋": one contact, one voice. The two cues share the
            // exact same wrist impact; the fifth answers on a paid riposte.
            const auto steel103=[](float t,float hz,float loss){
                if(t<=0.f)return 0.f;
                const float p=2.f*PI*hz*t,e=std::exp(-loss*t);
                return smooth(t/.0016f)*e*(std::sin(p)+e*(.33f*std::sin(2.013f*p)+.14f*std::sin(4.73f*p)));
            };
            for(int i=0;i<n;++i){
                const float t=float(i)/rate,u=t-.068f;
                const float seat=.36f*steel103(t,freq,36.f)+.22f*steel103(t,147.f,57.f)+.11f*steel103(t,1631.f,108.f);
                const float edge=sample==GuardReturn103&&u>0.f?.34f*steel103(u,440.f,24.f)+.095f*steel103(u,1325.f,65.f):0.f;
                const float value=(seat*smooth((.15f-t)/.023f)+edge)*smooth((span-t)/.023f);
                word(static_cast<uint16_t>(static_cast<int16_t>(value*gain*9200.f)),2);
            }
            return wave;
        }
        if(isMastAction(sample)){
            // The two recordings share D and A with Tomorrow. A footfall and
            // a clock escapement keep their identities when the lines meet.
            const auto mastMode=[](float age,float hz,float loss){
                if(age<=0.f)return 0.f;
                const float p=2.f*PI*hz*age,e=std::exp(-loss*age);
                return smooth(age/.003f)*e*(std::sin(p)+.24f*e*std::sin(2.012f*p)
                    +.11f*e*e*std::sin(3.85f*p));
            };
            float cloth=0.f;
            for(int i=0;i<n;++i){
                const float t=float(i)/rate;
                float mid=0.f,side=0.f;
                if(sample==MastHeel||sample==MastToe){
                    const bool heel=sample==MastHeel;
                    cloth=mix(cloth,rand01(uint32_t(i)*353u+13u)*2.f-1.f,.18f);
                    const float print=.27f*mastMode(t,heel?128.f:169.f,34.f)
                        +.26f*cloth*smooth(t/.004f)*std::exp(-t*38.f);
                    const float imprint=.215f*mastMode(t-.026f,freq,heel?15.f:11.f);
                    mid=print+imprint;
                    side=(heel?.21f:-.16f)*mid;
                }else if(sample==MastCatch){
                    const float tickA=mastMode(t,1468.f,64.f),tickB=mastMode(t-.049f,883.f,49.f);
                    mid=.20f*tickA+.17f*tickB+.225f*mastMode(t-.058f,freq,9.f);
                    side=.065f*(tickB-tickA);
                }else if(sample==MastUnwind){
                    const float unwind=2.f*PI*freq*t*(1.f-.24f*t/span);
                    mid=.12f*mastMode(t,883.f,61.f)+.14f*smooth(t/.009f)*std::exp(-t*13.f)*std::sin(unwind);
                }else if(sample==MastWestSeal||sample==MastEastSeal){
                    const float stamp=.27f*mastMode(t,176.f,28.f)+.12f*mastMode(t-.043f,712.f,42.f);
                    mid=stamp+.19f*mastMode(t-.066f,freq,12.f);
                    side=(sample==MastWestSeal?.24f:-.24f)*mid;
                }else if(sample==MastWestSend||sample==MastEastSend){
                    const bool fromWest=sample==MastWestSend;
                    const float source=.25f*mastMode(t,freq,4.7f);
                    const float answer=.205f*mastMode(t-.31f,fromWest?440.f:293.665f,4.4f);
                    mid=source+answer+.14f*mastMode(t-.63f,587.33f,6.1f);
                    side=(fromWest?.49f:-.49f)*(source-answer)*(1.f-smooth(t/.94f));
                }else if(sample==MastPair){
                    const float first=.23f*mastMode(t,freq,6.5f);
                    const float second=.22f*mastMode(t-.092f,440.f,6.8f);
                    mid=first+second+.12f*mastMode(t-.203f,587.33f,6.f);
                    side=.38f*(first-second);
                }else{
                    const float westPin=mastMode(t,181.f,19.f),eastPin=mastMode(t-.062f,227.f,19.f);
                    const float lift=smooth((t-.08f)/.16f)*smooth((1.12f-t)/.49f);
                    mid=.24f*(westPin+eastPin)+.16f*lift*std::sin(2.f*PI*freq*t)
                        +.21f*mastMode(t-.19f,440.f,3.4f)+.18f*mastMode(t-.39f,587.33f,3.6f);
                    side=.12f*(westPin-eastPin)+.038f*mastMode(t-.427f,587.33f,3.8f);
                }
                const float mastGain=gain*10900.f*smooth((span-t)/.046f);
                for(float ear:{mid+side,mid-side})
                    word(static_cast<uint16_t>(static_cast<int16_t>(ear*mastGain)),2);
            }
            return wave;
        }
        if(isPumpAction(sample)){
            // A rising west pipe shares its resonance with the relay. The east
            // gate has two distinct bolts, then a separate handwheel action.
            const auto pipeMode=[](float age,float hz,float loss){
                if(age<=0.f)return 0.f;
                const float p=2.f*PI*hz*age,e=std::exp(-loss*age);
                return smooth(age/.0024f)*e*(std::sin(p)+.25f*e*std::sin(2.14f*p)
                    +.13f*e*std::sin(4.31f*p));
            };
            float pipeFast=0.f,pipeSlow=0.f;
            for(int i=0;i<n;++i){
                const float t=float(i)/rate;
                const float hiss=rand01(uint32_t(i)*439u+733u)*2.f-1.f;
                pipeFast=mix(pipeFast,hiss,.24f);
                pipeSlow=mix(pipeSlow,pipeFast,.038f);
                const float air=pipeFast-pipeSlow;
                float centre=0.f,width=0.f;
                if(sample==WestPrime){
                    const float rotor=2.f*PI*freq*(t-.085f*(1.f-std::exp(-5.2f*t)));
                    const float build=smooth(t/.13f)*smooth((span-t)/.27f);
                    centre=.24f*pipeMode(t,235.f,23.f)+.12f*pipeMode(t-.072f,420.f,32.f)
                        +build*(.21f*std::sin(rotor)+.069f*std::sin(2.01f*rotor)+.18f*air);
                    width=.055f*build*std::sin(rotor-.52f);
                }else if(sample==WestRelay){
                    const float pin=pipeMode(t,281.f,33.f),seat=pipeMode(t-.058f,freq*.5f,15.f);
                    centre=.29f*pin+.32f*seat+.20f*pipeMode(t-.095f,freq,10.f);
                    width=.074f*pin-.061f*seat;
                }else if(sample==WestBleed){
                    const float fall=2.f*PI*freq*t*(1.f-.27f*t/span);
                    centre=smooth(t/.011f)*std::exp(-t*9.f)*(.14f*std::sin(fall)+.26f*air);
                }else if(sample==EastBolts){
                    const float westBolt=pipeMode(t,freq,16.f),eastBolt=pipeMode(t-.079f,219.f,17.f);
                    centre=.245f*(westBolt+eastBolt)+.17f*pipeMode(t-.157f,127.f,13.f);
                    width=.12f*(westBolt-eastBolt);
                }else{
                    const float turn=smooth(t/.042f)*smooth((.27f-t)/.097f);
                    centre=.17f*pipeMode(t,302.f,37.f)+.14f*pipeMode(t-.068f,275.f,32.f)
                        +turn*(.39f*air+.29f*pipeSlow)+.32f*pipeMode(t-.197f,freq,16.f)
                        +.15f*pipeMode(t-.223f,221.f,17.f);
                    width=.057f*pipeMode(t-.252f,221.f,19.f)-.065f*turn*air;
                }
                const float pipeGain=gain*11100.f*smooth((span-t)/.062f);
                for(float pumpEar:{centre+width,centre-width})
                    word(static_cast<uint16_t>(static_cast<int16_t>(pumpEar*pipeGain)),2);
            }
            return wave;
        }
        if(beaconSound){
            // The score moves from F under the lamps to G under the ship's reply.
            // Keep each phrase in one buffer so later lamps retain earlier tails.
            const bool uplink=sample==BeaconUplink||sample==BeaconRadioAnswer;
            const bool answered=sample==BeaconShoreAnswer||sample==BeaconRadioAnswer;
            struct BeaconNote{float onset,hz,pan,level,loss;};
            const std::array<BeaconNote,3> phrase=uplink?
                (answered?std::array<BeaconNote,3>{{
                    {0.f,783.991f,0.f,.22f,19.f},{.135f,493.883f,0.f,.21f,16.f},
                    {.270f,freq,0.f,.27f,6.f}}}:
                std::array<BeaconNote,3>{{
                    {.24f,freq,-.71f,.23f,15.f},{.35f,440.f,.42f,.22f,14.f},
                    {.46f,698.456f,0.f,.24f,5.7f}}}):
                (answered?std::array<BeaconNote,3>{{
                    {0.f,freq,.13f,.25f,3.6f},{.38f,587.330f,-.37f,.18f,4.f},
                    {.79f,493.883f,.48f,.14f,4.8f}}}:
                std::array<BeaconNote,3>{{
                    {0.f,freq,-.73f,.27f,3.1f},{.82f,440.f,.69f,.24f,3.4f},
                    {1.64f,523.251f,.22f,.22f,2.9f}}});
            float carrierLow=0.f,carrierHigh=0.f;
            for(int i=0;i<n;++i){
                const float t=float(i)/rate;
                float beaconL=0.f,beaconR=0.f;
                if(uplink){
                    // A short band-limited receiver breath under the keying transient.
                    const float whiteSample=rand01(uint32_t(i)*719u+29u)*2.f-1.f;
                    carrierHigh=mix(carrierHigh,whiteSample,.59f);
                    carrierLow=mix(carrierLow,carrierHigh,.15f);
                    const float breath=.074f*(carrierHigh-carrierLow)*smooth(t/.012f)*std::exp(-t*7.f);
                    beaconL=beaconR=breath;
                }
                for(const auto& note:phrase){
                    const float age=t-note.onset;
                    if(age<=0.f)continue;
                    const float p=2.f*PI*note.hz*age;
                    const float e=std::exp(-note.loss*age);
                    const float ring=uplink?
                        std::sin(p+.23f*e*std::sin(2.f*p))+.14f*e*std::sin(3.f*p):
                        std::sin(p)+.33f*e*std::sin(2.004f*p)+.11f*e*e*std::sin(3.53f*p)
                            +.18f*std::sin(.5f*p);
                    const float tone=note.level*e*smooth(age/(uplink?.006f:.012f))*ring;
                    const float pan=note.pan*(uplink?e:1.f);
                    beaconL+=tone*(.78f-.39f*pan);
                    beaconR+=tone*(.78f+.39f*pan);
                }
                const float beaconGain=11300.f*gain*smooth((span-t)/.092f);
                for(float component:{beaconL,beaconR})
                    word(static_cast<uint16_t>(static_cast<int16_t>(component*beaconGain)),2);
            }
            return wave;
        }
        if(vaultMechanism){
            // Short mechanical transients leave the pitched answers to StationChimes.
            // No timed success tail: the gameplay clock alone releases the lock.
            const auto pawl=[](float age,float hz,float loss){
                if(age<=0.f)return 0.f;
                const float angle=2.f*PI*hz*age;
                const float e=std::exp(-loss*age);
                return smooth(age/.0016f)*e*(std::sin(angle)+.34f*e*std::sin(2.79f*angle)
                    +.16f*e*e*std::sin(6.12f*angle));
            };
            float rollerNoise=0.f;
            for(int i=0;i<n;++i){
                const float t=float(i)/rate;
                float body=0.f,spread=0.f;
                if(sample==VaultWind||sample==VaultRewind){
                    const bool winding=sample==VaultWind;
                    const float firstTooth=pawl(t,freq,35.f);
                    const float secondTooth=pawl(t-(winding?.086f:.054f),winding?312.f:156.f,38.f);
                    body=.24f*firstTooth+.19f*secondTooth;
                    spread=(winding?1.f:-1.f)*.055f*(firstTooth-secondTooth);
                }else if(sample==VaultEngage){
                    const float catchA=pawl(t,freq,27.f),catchB=pawl(t-.031f,203.f,32.f);
                    body=.31f*catchA+.20f*catchB;
                    spread=.073f*(catchA-catchB);
                }else if(sample==VaultSlip){
                    // A muted spring returning, with no warning tone or repeated alarm.
                    body=.17f*pawl(t,253.f,53.f)+.12f*pawl(t-.034f,freq,40.f);
                }else{
                    const float leftBolt=pawl(t,184.f,18.f),rightBolt=pawl(t-.047f,214.f,21.f);
                    const float travel=smooth((t-.064f)/.111f)*smooth((.605f-t)/.143f);
                    rollerNoise=mix(rollerNoise,rand01(uint32_t(i)*233u+17u)*2.f-1.f,.17f);
                    const float rail=2.f*PI*freq*(.59f*t+.31f*t*t);
                    body=.29f*leftBolt+.26f*rightBolt+.22f*pawl(t-.086f,freq,10.f)
                        +travel*(.12f*std::sin(rail)+.057f*std::sin(rail*2.07f)+.17f*rollerNoise)
                        +.24f*pawl(t-.603f,112.f,17.f);
                    spread=.112f*(leftBolt-rightBolt)+.032f*pawl(t-.645f,112.f,16.f);
                }
                const float vaultGain=10400.f*gain*smooth((span-t)/.029f);
                for(float sideValue:{body+spread,body-spread})
                    word(static_cast<uint16_t>(static_cast<int16_t>(sideValue*vaultGain)),2);
            }
            return wave;
        }
        if(isBridgeLamp(sample)){
            // Each fixture keeps its own pitch when the camera turns. The last
            // one calls back across the bridge before both settle over low E.
            const bool portLamp=sample==BridgePort||sample==BridgePortLast;
            const bool linkedLamps=sample==BridgePortLast||sample==BridgeStarboardLast;
            const float answerHz=pitch[portLamp?BridgeStarboard:BridgePort];
            const auto lampMode=[](float age,float hz,float damping){
                if(age<=0.f)return 0.f;
                const float p=2.f*PI*hz*age,e=std::exp(-damping*age);
                return smooth(age/.004f)*e*(std::sin(p)+e*(.24f*std::sin(2.009f*p)+
                    .09f*e*std::sin(4.17f*p)));
            };
            for(int i=0;i<n;++i){
                const float t=float(i)/rate;
                const float contact=.15f*lampMode(t,1310.f,86.f)+.13f*lampMode(t,218.f,52.f);
                const float lamp=.43f*lampMode(t-.012f,freq,8.6f);
                float nearEar=contact+lamp;
                float farEar=.42f*contact+.48f*lamp+.075f*lampMode(t-.054f,freq,9.8f);
                if(linkedLamps){
                    const float reply=.29f*lampMode(t-.108f,answerHz,7.4f);
                    const float joint=.18f*lampMode(t-.189f,164.815f,4.9f)+
                        .105f*lampMode(t-.217f,659.26f,6.3f);
                    nearEar+=.45f*reply+joint;
                    farEar+=reply+joint;
                }
                const float lampGain=gain*smooth((span-t)/.071f)*10800.f;
                const bool sourceLeft=portLamp!=mirrorLamp;
                word(static_cast<uint16_t>(static_cast<int16_t>((sourceLeft?nearEar:farEar)*lampGain)),2);
                word(static_cast<uint16_t>(static_cast<int16_t>((sourceLeft?farEar:nearEar)*lampGain)),2);
            }
            return wave;
        }
        if(shipAction){
            // Center the physical contact. Two unequal, darker returns give
            // the switch room and the recorder recess different depths.
            const bool latch=sample==ReactorLatch;
            const auto mode=[](float age,float hz,float loss){
                if(age<=0.f)return 0.f;
                return smooth(age/.0018f)*std::sin(2.f*PI*hz*age)*std::exp(-loss*age);
            };
            for(int i=0;i<n;++i){
                const float t=float(i)/rate;
                const float grain=rand01(uint32_t(i)*167u+23u)*2.f-1.f;
                float direct=0.f,returnL=0.f,returnR=0.f;
                if(latch){
                    // Lever detent, contactor seat, then the motor spins up.
                    const float seat=t-.087f,spin=std::max(0.f,seat);
                    direct=.22f*mode(t,413.f,41.f)+.16f*mode(t,1517.f,73.f)
                        +.19f*grain*smooth(t/.001f)*std::exp(-t*105.f)
                        +.43f*mode(seat,107.f,13.f)+.24f*mode(seat,248.f,22.f)
                        +.11f*mode(seat,864.f,47.f)+.12f*mode(seat-.116f,313.f,23.f);
                    const float rotor=2.f*PI*freq*(spin-.074f*(1.f-std::exp(-spin*5.8f)));
                    direct+=smooth(spin/.145f)*smooth((span-t)/.72f)*
                        (.135f*std::sin(rotor)+.062f*std::sin(2.f*rotor)+.022f*std::sin(4.f*rotor));
                    returnL=.11f*mode(seat-.036f,107.f,9.f)+.046f*mode(seat-.093f,248.f,13.f);
                    returnR=.10f*mode(seat-.057f,107.f,9.f)+.054f*mode(seat-.074f,248.f,13.f);
                }else{
                    // Write head, spring return and a short B-E acknowledgement.
                    direct=.24f*mode(t,723.f,58.f)+.15f*mode(t,2210.f,102.f)
                        +.13f*grain*smooth(t/.001f)*std::exp(-t*142.f)
                        +.18f*mode(t-.058f,327.f,37.f)+.09f*mode(t-.058f,1342.f,67.f);
                    const float readback=t-.094f;
                    direct+=.245f*mode(readback,freq,10.f)+.065f*mode(readback,freq*2.01f,23.f)
                        +.20f*mode(readback-.119f,659.26f,8.2f);
                    returnL=.043f*mode(readback-.018f,freq,8.f)+.033f*mode(readback-.161f,659.26f,7.f);
                    returnR=.047f*mode(readback-.032f,freq,8.f)+.030f*mode(readback-.146f,659.26f,7.f);
                }
                const float outputGain=gain*smooth((span-t)/.076f)*10800.f;
                for(float reflected:{returnL,returnR})
                    word(static_cast<uint16_t>(static_cast<int16_t>((direct+reflected)*outputGain)),2);
            }
            return wave;
        }
        const bool shoreComplete=sample==ShoreWestComplete||sample==ShoreEastComplete;
        const bool west=sample==ShoreWestBell||sample==ShoreWestComplete;
        // One PlaySound buffer per capture. The original Success cue follows
        // the tower's phrase in the same buffer, so it cannot cut off the bell.
        const int successStart=n-int(duration[Success]*rate);
        const bool percussion=sample==Blade||sample==Impact||sample==Interference;
        const bool wading=sample==WadeSoft||sample==WadeFirm;
        const bool deckVoicing119=sample>=RampSoft119&&sample<=LookoutFirm119;
        const bool landStep=(sample>=DeckSoft&&sample<=StoneFirm)||deckVoicing119;
        float roomNoise=0,liquidNoise=0;
        for(int i=0;i<n;i++){
            float t=float(i)/rate,phase=t/span;
            if(sample==ShoreWindow){
                // A single soft D rising into focus, below the E of either receipt.
                const float glint=2.f*PI*freq*(t-.00056f*(1.f-std::exp(-t*44.f)));
                const float shape=smooth(t/.008f)*std::exp(-t*19.f)*smooth((span-t)/.032f);
                const float tone=std::sin(glint)+.19f*std::sin(glint*2.002f)*std::exp(-t*37.f);
                word(static_cast<uint16_t>(static_cast<int16_t>(tone*shape*gain*2750.f)),2);
                continue;
            }
            if(sample>=ShoreWestBell&&sample<=ShoreEastComplete&&(!shoreComplete||i<successStart)){
                // Recall's E-G-C, one octave up. A metallic westward echo
                // contrasts with the dry, evenly spaced time pips on the ridge.
                const auto bell=[](float age,float hz,float loss){
                    if(age<=0.f)return 0.f;
                    const float p=2.f*PI*hz*age,e=std::exp(-loss*age);
                    return smooth(age/.003f)*e*(std::sin(p)+e*(.28f*std::sin(2.008f*p)+
                        .13f*e*std::sin(3.83f*p)));
                };
                float shoreSignal=0.f;
                if(west){
                    shoreSignal=.49f*bell(t,freq,6.8f)+.32f*bell(t-.165f,784.f,8.1f)
                        +.10f*bell(t-.235f,freq,13.f);
                }else{
                    for(int beat=0;beat<3;++beat){
                        const float age=t-.109f*beat;
                        if(age<0.f)continue;
                        const float hz=beat==2?784.f:freq;
                        const float gate=smooth(age/.002f)*smooth(((beat==2?.115f:.060f)-age)/.018f);
                        shoreSignal+=gate*(.43f*std::sin(2.f*PI*hz*age)+.12f*bell(age,1960.f,74.f));
                    }
                }
                const float end=shoreComplete?float(successStart)/rate:span;
                if(shoreComplete||!west)shoreSignal+=.35f*bell(t-.327f,1046.50f,12.f);
                const float fade=smooth((end-t)/.055f);
                word(static_cast<uint16_t>(static_cast<int16_t>(std::clamp(shoreSignal,-1.f,1.f)*fade*gain*10300.f)),2);
                continue;
            }
            if(sample>=CryoRelease&&sample<=TapLong){
                const float noise=rand01(uint32_t(i)*157u+uint32_t(sample)*631u)*2.f-1.f;
                roomNoise=mix(roomNoise,noise,.245f);
                liquidNoise=mix(liquidNoise,roomNoise,.036f);
                const float air=roomNoise-liquidNoise;
                const auto ringMode=[](float age,float hz,float decay){
                    if(age<=0.f)return 0.f;
                    return std::sin(2.f*PI*hz*age)*std::exp(-age*decay)*smooth(age/.0013f);
                };
                float value=0.f;
                if(sample==CryoRelease){
                    const float slide=t-(LeafTime-ReleaseTime);
                    const float seated=t-(SeatTime-ReleaseTime);
                    for(float offset:{0.f,.19f,SeatTime-ReleaseTime,SeatTime-ReleaseTime+.118f}){
                        const float age=t-offset;
                        if(age<0.f)continue;
                        const float heft=offset>1.f?.82f:1.f;
                        value+=heft*(.42f*ringMode(age,86.f*heft,12.f)+.25f*ringMode(age,237.f*heft,16.f)+
                            .11f*ringMode(age,1164.f*heft,26.f)+.38f*noise*std::exp(-age*103.f)*smooth(age/.001f));
                    }
                    const float vent=smooth((t-.215f)/.115f)*(1.f-smooth((t-1.15f)/2.05f));
                    value+=vent*(air*.40f+(noise-roomNoise)*.068f);
                    if(slide>0.f&&seated<0.f){
                        const float u=slide/(SeatTime-LeafTime);
                        const float run=smooth(u/.23f)*smooth((1.f-u)/.24f);
                        const float rail=2.f*PI*(53.f*slide+66.f*(SeatTime-LeafTime)*(u*u*.5f-u*u*u/3.f));
                        value+=run*(.129f*std::sin(rail)+.052f*std::sin(rail*2.018f)+
                            .029f*std::sin(rail*5.97f)+.31f*liquidNoise+.067f*air);
                    }
                    if(seated>0.f){
                        const float bell=seated-.38f;
                        value+=.084f*ringMode(bell,659.255f,2.47f)+.038f*ringMode(bell,988.81f,3.05f)+
                            .19f*air*std::exp(-seated*1.75f);
                    }
                }else{
                    const bool farSide=sample==LinSignal;
                    const auto knock=[&](float age,bool held){
                        if(age<0.f)return 0.f;
                        const float loss=held?1.f:2.48f;
                        const float key=held?.957f:1.f;
                        const float wall=.49f*ringMode(age,172.f*key,12.f*loss)+.30f*ringMode(age,324.f*key,9.6f*loss)
                            +.144f*ringMode(age,547.f*key,5.45f*loss)+.069f*ringMode(age,829.f*key,8.22f*loss);
                        const float touch=.23f*ringMode(age,1350.f,68.f)+.31f*noise*std::exp(-age*97.f)*smooth(age/.0008f);
                        const float room=.16f*ringMode(age-.053f,172.f*key,11.f*loss)+.082f*ringMode(age-.097f,324.f*key,9.f*loss);
                        return farSide?.66f*wall+.13f*touch+room:wall+touch+room*.65f;
                    };
                    value=knock(t,sample==TapLong);
                    if(farSide)value+=knock(t-ReplyGap,true);
                }
                const float tail=smooth((span-t)/.065f);
                word(static_cast<uint16_t>(static_cast<int16_t>(std::clamp(value*tail*gain,-1.f,1.f)*18300.f)),2);
                continue;
            }
            if(wading){
                const bool firm=sample==WadeFirm;
                const float white=rand01(uint32_t(i)*23u+(firm?5021u:7027u))*2.f-1.f;
                roomNoise=mix(roomNoise,white,firm?.105f:.16f);
                liquidNoise=mix(liquidNoise,white,.028f);
                const float attack=smooth(t/.004f);
                const float splash=(roomNoise-liquidNoise)*std::exp(-t*(firm?25.f:29.f))*1.27f;
                const float fizz=(white-roomNoise)*std::exp(-t*44.f)*.087f;
                const float shove=liquidNoise*.68f*std::exp(-t*20.f)+
                    .15f*std::sin(2*PI*freq*t*(1.f-t*.73f))*std::exp(-t*46.f);
                float drips=0;
                for(int j=0;j<4;j++){
                    const float age=t-(firm?.034f:.027f)-j*.019f;
                    if(age<0||age>.085f)continue;
                    const float pitchDrop=(firm?428.f:517.f)+118.f*j;
                    const float droplet=std::sin(2*PI*pitchDrop*age*(1.f-age*2.3f))*.31f+roomNoise*.62f;
                    drips+=droplet*smooth(age/.004f)*std::exp(-age*79.f);
                }
                const float tail=1-smooth((t-.171f)/(span-.171f));
                const float value=(splash+shove+fizz+drips*.26f)*attack*tail*(firm?1.f:.82f);
                word(static_cast<uint16_t>(static_cast<int16_t>(std::clamp(value*gain,-1.f,1.f)*13600)),2);
                continue;
            }
            if(landStep){
                const bool firm=((sample-(deckVoicing119?RampSoft119:DeckSoft))%2)!=0;
                const bool metal=sample==DeckSoft||sample==DeckFirm||deckVoicing119,soil=sample==SoilSoft||sample==SoilFirm;
                const Sample texture119=deckVoicing119?(firm?DeckFirm:DeckSoft):sample;
                const float random=rand01(uint32_t(i)*87u+uint32_t(texture119)*419u)*2.f-1.f;
                roomNoise=mix(roomNoise,random,soil?.31f:.20f);
                liquidNoise=mix(liquidNoise,random,.039f);
                const float heel=smooth(t/.0034f)*std::exp(-t*(soil?45.f:57.f));
                const float scrape=(roomNoise-liquidNoise)*smooth(t/.010f)*std::exp(-t*(soil?25.f:39.f));
                const float toeAge=std::max(0.f,t-(firm?.047f:.051f));
                const float toe=smooth(toeAge/.006f)*std::exp(-toeAge*41.f)*.22f;
                const float weight=std::sin(2*PI*freq*t*(1.f-t*1.03f))*.49f*heel;
                const float ring=metal?
                    (.42f*std::sin(2*PI*362.f*t)+.18f*std::sin(2*PI*695.f*t))*smooth(t/.004f)*std::exp(-t*34.f):
                    .17f*std::sin(2*PI*247.f*t)*heel*(soil?.16f:1.f);
                float body=weight+ring+scrape*(soil?.85f:.48f)+(random*.23f+roomNoise*.54f)*toe;
                if(deckVoicing119){
                    // Keep the same dry boot. Only the response under the plate changes.
                    const bool hollow119=sample==RampSoft119||sample==RampFirm119;
                    const auto tap119=[](float age119,float hz119,float loss119){
                        if(age119<=0.f)return 0.f;
                        return smooth(age119/.0031f)*std::sin(2.f*PI*hz119*age119)*std::exp(-age119*loss119);
                    };
                    const float support119=hollow119?
                        .31f*tap119(t-.009f,179.f,27.f)+.15f*tap119(t-.019f,286.f,33.f)+
                        .09f*tap119(t-.041f,164.f,43.f):
                        .24f*tap119(t-.002f,579.f,53.f)+.11f*tap119(t-.009f,908.f,61.f)+
                        .065f*tap119(toeAge,712.f,74.f);
                    body=body*(hollow119?.72f:.78f)+support119;
                }else if(!metal&&!soil){
                    // A leather heel, then the front of the sole. Short, inharmonic
                    // stone modes are excited separately by each impact.
                    const float hardAttack=smooth(t/.0012f)*std::exp(-t*138.f);
                    const float attackNoise=(random-roomNoise)*hardAttack;
                    const float toeClick=smooth(toeAge/.0018f)*std::exp(-toeAge*89.f);
                    const float resonance=(.16f*std::sin(2*PI*(firm?628.f:661.f)*t)
                        +.083f*std::sin(2*PI*1136.f*t)+.047f*std::sin(2*PI*2421.f*t))
                        *smooth(t/.0015f)*std::exp(-t*51.f);
                    body=body*.84f+.37f*attackNoise+resonance+
                        (.18f*random+.23f*roomNoise+.14f*std::sin(2*PI*325.f*toeAge))*toeClick;
                }else if(soil){
                    // Loose grass and grit drag out behind the weight transfer.
                    const float scuff=smooth(toeAge/.014f)*std::exp(-toeAge*22.f);
                    body+=scuff*((roomNoise-liquidNoise)*.65f+(random-roomNoise)*.088f);
                }
                const float tail=1-smooth((t-span*.61f)/(span*.39f));
                word(static_cast<uint16_t>(static_cast<int16_t>(body*tail*(firm?1.f:.77f)*gain*(metal?13200.f:soil?5550.f:6480.f))),2);
                continue;
            }
            if(sample==RecallMotif){
                float chord=0;
                constexpr float notes[]={329.63f,392.00f,523.25f};
                for(int index=0;index<3;index++){
                    const float age=t-index*.31f;
                    if(age<0)continue;
                    const float tone=2*PI*notes[index]*age;
                    chord+=smooth(age/.025f)*std::exp(-age*2.6f)*
                        (.50f*std::sin(tone)+.19f*std::sin(tone*2.004f)+.086f*std::sin(tone*3.02f));
                }
                const float tail=1-smooth((t-1.74f)/.5f);
                word(static_cast<uint16_t>(static_cast<int16_t>(chord*tail*10050*gain)),2);
                continue;
            }
            if(sample==WitnessRecord){
                roomNoise=mix(roomNoise,rand01(uint32_t(i)*29+63)*2-1,.15f);
                float value=roomNoise*.16f*(.76f+std::sin(t*7.8f)*.24f);
                for(float beat:{.78f,1.38f,1.76f}){
                    const float age=t-beat;
                    if(age<0||age>.29f)continue;
                    value+=std::min(1.f,age*155.f)*std::exp(-age*22.f)*
                        (.49f*std::sin(2*PI*103*age)+.22f*std::sin(2*PI*197*age));
                }
                const float envelope=smooth(t/.22f)*(1-smooth((t-2.25f)/.57f));
                word(static_cast<uint16_t>(static_cast<int16_t>(value*envelope*13900*gain)),2);
                continue;
            }
            if(sample==Horn){
                const float p=2*PI*freq*t;
                const float breath=smooth(t/.17f)*(1-smooth((t-1.10f)/1.32f));
                const float brass=std::sin(p)*.43f+std::sin(p*2.002f)*.22f+std::sin(p*2.998f)*.11f;
                const float reflection=t>.34f?smooth((t-.34f)/.30f)*std::sin(p*.999f-1.1f)*.16f:0.f;
                word(static_cast<uint16_t>(static_cast<int16_t>((brass+reflection)*breath*11400*gain)),2);
                continue;
            }
            const int frame=shoreComplete?i-successStart:i;
            if(shoreComplete){t=float(frame)/rate;phase=t/duration[Success];}
            const float envelope=smooth(t/.012f)*std::pow(1.f-phase,percussion?2.8f:1.7f);
            const float sweep=2*PI*(shoreComplete?pitch[Success]:freq)*t*(percussion?1.f-phase*.42f:1.f+phase*.11f);
            const float chord=std::sin(sweep)*.60f+std::sin(sweep*1.503f+t*12)*.22f+std::sin(sweep*((sample==Success||shoreComplete)?2.51f:2.01f))*.10f;
            const float transient=(rand01(uint32_t(frame)*15+83)*2-1)*std::pow(1.f-phase,4.f);
            const float value=chord*.72f+transient*(percussion?.42f:.09f);
            word(static_cast<uint16_t>(static_cast<int16_t>(value*envelope*10200*gain)),2);
        }
        return wave;
    }
};

#include "StationScore.h"
// Digital receivers use the same four buffers and render path, without opening a device.
struct ScoreOutput88 {
    virtual ~ScoreOutput88()=default;
    virtual WavePort89* port89(){return nullptr;}
    virtual bool writable(unsigned slot)=0;
    virtual bool write(unsigned slot,const int16_t* pcm,int frames,int selected,float before,float after)=0;
    virtual void focus(bool paused)=0;
    virtual bool realtime()const{return true;}
    virtual void apply(uint64_t sequence,int wanted,int volumeValue,int sceneDuck){
        (void)sequence;(void)wanted;(void)volumeValue;(void)sceneDuck;
    }
};
// Persistent stereo environment in the existing 32 kHz owner, not a
// sequence of retriggered WAV files. No device, allocation or lock per step.
class GangwayAir104 {
    float wantHull=0.f,wantWind=0.f,hull=0.f,wind=0.f;
    float wantPane136=0.f,pane136=0.f;
    float wantWard120=0.f,wantWatch120=0.f,ward120=0.f,watch120=0.f;
    uint32_t pipe120=0u,vent120=0u;
    float bodyL=0.f,bodyR=0.f,edgeL=0.f,edgeR=0.f;
    uint32_t motor=0u,panel=0u,slow=0u,grain=0x7bb4a231u;
    static constexpr uint32_t step(double hz) noexcept {return uint32_t(hz*(4294967296.0/32000.0)+.5);}
    static float mode(uint32_t p) noexcept {
        const float x=float(p>>16)*(1.f/32768.f)-1.f;
        return -4.f*x*(1.f-std::abs(x));
    }
    float noise() noexcept{
        grain^=grain<<13;grain^=grain>>17;grain^=grain<<5;
        return float(grain>>16)*(1.f/32768.f)-1.f;
    }
public:
    void set(float mechanical,float saltWind,float glass136=0.f) noexcept {
        wantPane136=std::clamp(glass136,0.f,1.f);
        wantHull=std::clamp(mechanical,0.f,1.f);wantWind=std::clamp(saltWind,0.f,1.f);
    }
    void northAir120(float ward,float watch) noexcept {
        wantWard120=std::clamp(ward,0.f,1.f);wantWatch120=std::clamp(watch,0.f,1.f);
    }
    bool active() const noexcept {return wantHull>0.f||wantWind>0.f||hull>0.f||wind>0.f||wantPane136>0.f||pane136>0.f||
        wantWard120>0.f||wantWatch120>0.f||ward120>0.f||watch120>0.f;}
    void mix(float& l,float& r) noexcept {
        hull+=(wantHull-hull)*.00020f;wind+=(wantWind-wind)*.00013f;
        if(wantHull==0.f&&hull<.00006f)hull=0.f;
        if(wantWind==0.f&&wind<.00006f)wind=0.f;
        motor+=step(93.3);panel+=step(281.8);slow+=step(.29);
        const float low=mode(motor),bloom=.86f+.14f*mode(slow);
        const float cabin=hull*bloom*(475.f*low+208.f*mode(motor*2u+0x18000000u));
        const float lPanel=hull*92.f*mode(panel),rPanel=hull*92.f*mode(panel+0x14000000u);
        const float air=.64f*noise(),splay=.36f*noise();
        const float srcL=air+splay,srcR=air-splay;
        bodyL+=(srcL-bodyL)*.014f;bodyR+=(srcR-bodyR)*.014f;
        edgeL+=(srcL-edgeL)*.19f;edgeR+=(srcR-edgeR)*.19f;
        const float gust=.79f+.15f*mode(slow*2u+0x40000000u)+.06f*mode(slow*3u);
        l+=cabin+lPanel+wind*gust*(1870.f*bodyL+485.f*(edgeL-bodyL));
        r+=cabin+rPanel+wind*gust*(1870.f*bodyR+485.f*(edgeR-bodyR));
        if(wantPane136>0.f||pane136>0.f){
            // These are the same grains heard outside, narrowed and muffled by the pane.
            pane136+=(wantPane136-pane136)*.00016f;
            if(wantPane136==0.f&&pane136<.00006f)pane136=0.f;
            const float centre136=(bodyL+bodyR)*.5f;
            const float soft136=pane136*gust;
            l+=soft136*(1490.f*centre136+285.f*bodyL+48.f*(edgeL-bodyL));
            r+=soft136*(1490.f*centre136+285.f*bodyR+48.f*(edgeR-bodyR));
        }
        if(wantWard120>0.f||wantWatch120>0.f||ward120>0.f||watch120>0.f){
            // A pump under the ward, a narrow air pipe at the watch. Eb2 / Bb2, not another melody.
            const auto ease120=[](float& a,float target){
                a+=(target-a)*(target<a?.00039f:.000105f);
                if(target==0.f&&a<.00006f)a=0.f;
            };
            ease120(ward120,wantWard120);ease120(watch120,wantWatch120);
            pipe120+=step(77.7817);vent120+=step(116.541);
            const float bed120=ward120*bloom*(290.f*mode(pipe120)+104.f*mode(pipe120*2u));
            const float breath120=watch120*gust*(131.f*mode(vent120)+56.f*mode(vent120*3u));
            l+=bed120+breath120*.86f+bodyL*(ward120*470.f+watch120*1340.f*gust);
            r+=bed120+breath120+bodyR*(ward120*470.f+watch120*1340.f*gust);
        }
    }
};
// The ferry has an unpitched foley bed, not a second horn or score.
class FerryBed123 {
    float rope=0.f,wash=0.f,berth=0.f,toRope=0.f,toWash=0.f,toBerth=0.f;
    float hull=0.f,foamL=0.f,foamR=0.f,creak=0.f;
    uint32_t seed=0xb716d09du,roll=0u,stretch=0u;
    static constexpr uint32_t step(double hz) noexcept {return uint32_t(hz*(4294967296.0/32000.0)+.5);}
    static float tilt(uint32_t phase) noexcept {
        const float x=float(phase>>16)*(1.f/32768.f)-1.f;
        return -4.f*x*(1.f-std::abs(x));
    }
    float noise() noexcept {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return float(seed>>16)*(1.f/32768.f)-1.f;
    }
    static void ease(float& value,float target) noexcept {
        value+=(target-value)*(target<value?.00051f:.00025f);
        if(target==0.f&&value<.00005f)value=0.f;
    }
public:
    void set(float knot,float water,float fender) noexcept {
        toRope=std::clamp(knot,0.f,1.f);toWash=std::clamp(water,0.f,1.f);
        toBerth=std::clamp(fender,0.f,1.f);
    }
    bool active() const noexcept {
        return rope>0.f||wash>0.f||berth>0.f||toRope>0.f||toWash>0.f||toBerth>0.f;
    }
    void mix(float& left,float& right) noexcept {
        ease(rope,toRope);ease(wash,toWash);ease(berth,toBerth);
        roll+=step(.62);stretch+=step(5.35);
        const float center=noise(),side=.45f*noise();
        hull+=(center-hull)*.009f;creak+=(center-creak)*.11f;
        foamL+=(.55f*center+side-foamL)*.067f;
        foamR+=(.55f*center-side-foamR)*.067f;
        const float passage=wash*(.83f+.17f*tilt(roll));
        const float slack=rope*(.73f+.27f*tilt(stretch))*
            (869.f*(creak-hull)+255.f*(center-creak));
        const float thud=berth*(1730.f*hull+204.f*(creak-hull));
        left+=.85f*slack+.92f*thud+passage*(1090.f*hull+1000.f*(foamL-.55f*hull));
        right+=slack+thud+passage*(1090.f*hull+1000.f*(foamR-.55f*hull));
    }
};

// Independent chapter-four air. Its noise, oscillators and fades belong to
// the score owner, not the game or a separate audio device.
class ArchiveAir122 {
    float wantOpen=0.f,wantHall=0.f,wantShore=0.f,open=0.f,hall=0.f,shore=0.f;
    float lowL=0.f,lowR=0.f,edgeL=0.f,edgeR=0.f;
    uint32_t seed=0x6a1ef39bu,cell=0u,gust=0u,tide=0u;
    static constexpr uint32_t step(double hz) noexcept {return uint32_t(hz*(4294967296.0/32000.0)+.5);}
    static float wave(uint32_t phase) noexcept {
        const float x=float(phase>>16)*(1.f/32768.f)-1.f;
        return -4.f*x*(1.f-std::abs(x));
    }
    float noise() noexcept {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return float(seed>>16)*(1.f/32768.f)-1.f;
    }
    static void fade(float& value,float target) noexcept {
        value+=(target-value)*(target<value?.00030f:.000175f);
        if(target==0.f&&value<.00005f)value=0.f;
    }
public:
    void set(float openAir,float hallTone,float shoreAir) noexcept {
        wantOpen=std::clamp(openAir,0.f,1.f);
        wantHall=std::clamp(hallTone,0.f,1.f);
        wantShore=std::clamp(shoreAir,0.f,1.f);
    }
    bool active() const noexcept {
        return wantOpen>0.f||wantHall>0.f||wantShore>0.f||open>0.f||hall>0.f||shore>0.f;
    }
    void mix(float& left,float& right) noexcept {
        fade(open,wantOpen);fade(hall,wantHall);fade(shore,wantShore);
        const float center=noise(),side=noise();
        const float l=.64f*center+.36f*side,r=.64f*center-.36f*side;
        lowL+=(l-lowL)*.016f;lowR+=(r-lowR)*.016f;
        edgeL+=(l-edgeL)*.16f;edgeR+=(r-edgeR)*.16f;
        cell+=step(49.0);gust+=step(.31);tide+=step(.21);
        const float weather=open*(.78f+.16f*wave(gust)+.06f*wave(gust*3u+0x22000000u));
        const float waveLevel=shore*(.74f+.26f*wave(tide+0x18000000u));
        const float shelter=hall*(114.f*wave(cell)+118.f*wave(cell*3u+0x20000000u)+
            216.f*(lowL+lowR));
        const float wash=waveLevel*(.85f+.15f*wave(gust));
        left+=shelter+weather*(765.f*lowL+806.f*(edgeL-lowL))+
            wash*(1880.f*lowL+359.f*(edgeL-lowL));
        right+=shelter+weather*(765.f*lowR+806.f*(edgeR-lowR))+
            wash*(1880.f*lowR+359.f*(edgeR-lowR));
    }
};

// Three names travelling north. An original short score sitting between
// the 124 BPM glass combat bed and the 85 BPM dawn shoreline, both in Eb.
// A held note has its own decaying reed, metal rim and sympathetic octave.
// Keep the synth inside the score owner. The game only sends cue positions.
struct Crossing109 {
    int scene=0;
    bool west=false,held=false;
    float position=0.f;
    static constexpr float dawn=60.f/85.f,glass=60.f/124.f;
    static constexpr float stroke(int slot)noexcept{
        return 1.34f+float(slot)*dawn+(slot==2?.25f:0.f);
    }
    static constexpr float seal=8.61f;
    // The same small ensemble is idle when the player leaves the northern
    // ward. Its descending answer returns at the gate in a different mode.
    static constexpr int towers113=4,crystal113=5,sign113=6,ferry113=7;
    static constexpr float tomorrow113=60.f/72.f,horn113=60.f/75.f;
    static constexpr float approach113=ArchiveConfluenceGate+.47f;
    static constexpr float reply113=ArchiveFarewellHorn+1.76f;
    bool shared113=false;
    FinishSource strike113=FinishSource::Blade;
};
class NightRound109 {
    struct Voice109{
        uint32_t phase=0,step=0,edge=0,rimStep=0;
        float level=0.f,damp=0.f,attack=0.f,bright=0.f,pan=0.f,edgeAttack113=.005f;
    };
    std::array<Voice109,6> voices109{};
    int scene109=0;
    size_t next109=0;
    float last109=-1.f;
    bool alive109=false;
    static uint32_t step109(double frequency109)noexcept{
        return static_cast<uint32_t>(frequency109*(4294967296.0/32000.0)+.5);
    }
    static float reed109(uint32_t x109)noexcept{
        const float p109=float(x109>>16)*(1.f/32768.f)-1.f;
        const float y109=-4.f*p109*(1.f-std::abs(p109));
        return y109*(.775f+.225f*std::abs(y109));
    }
    void pluck109(double pitch109,float level109,float pan109,bool felt109)noexcept{
        auto& v109=voices109[next109];
        next109=(next109+1u)%voices109.size();
        v109={};v109.step=step109(pitch109);
        v109.rimStep=step109(pitch109*(felt109?2.011:2.717));
        v109.pan=pan109;v109.level=level109;v109.bright=felt109?.21f:.33f;
        v109.damp=felt109?.999927f:.999836f;alive109=true;
        if(scene109>=Crossing109::towers113){
            // Softer knee than the ward bell. Crisp brass only on the
            // answering voice; the sustained one has a quiet moving fifth.
            v109.edgeAttack113=felt109?.00047f:.0022f;
            v109.damp=felt109?.999936f:.999865f;
            v109.bright=felt109?.19f:.24f;
            v109.rimStep=step109(pitch109*(felt109?1.5007:2.004));
        }
    }
public:
    void set(const Crossing109& line109)noexcept{
        if(line109.held)return;
        if(line109.scene!=scene109||line109.position<last109-.04f){
            // Let the released note ring down, never finish a skipped cue.
            for(auto& snd109:voices109)snd109.damp=std::min(snd109.damp,.9978f);
            scene109=line109.scene;last109=-1.f;
        }
        if(!scene109)return;
        const float now109=line109.position;
        const auto note109=[&](float at109,double hz109,float level109,float pan109,bool felt109){
            if(last109<at109&&now109>=at109&&now109-at109<.24f)
                pluck109(hz109,level109,pan109,felt109);
        };
        constexpr double eb109=311.12698,gb109=369.99442,bb109=466.16376,db109=554.36526;
        constexpr float quick109=Crossing109::glass,slow109=Crossing109::dawn;
        const float side109=line109.west?-.31f:.31f;
        if(scene109==1){
            // A back-and-forth echo on the west lead. The east rail
            // answers in three close bell strikes as the lock releases.
            note109(.085f,eb109*.5,1860.f,side109,false);
            if(line109.west){
                note109(.085f+quick109*.75f,eb109,1230.f,-side109,false);
                note109(.085f+quick109*1.5f,bb109,1390.f,side109,false);
            }else{
                note109(.085f+quick109*.5f,gb109,1260.f,0.f,false);
                note109(.085f+quick109,bb109,1530.f,-side109,false);
            }
        }else if(scene109==2){
            // Widen the last cadence, leaving space for the gameplay cue.
            note109(.17f,bb109,1330.f,side109,false);
            note109(.17f+quick109,gb109,1600.f,0.f,true);
            note109(.17f+quick109+slow109,eb109,1900.f,-side109,true);
            note109(.26f+quick109+slow109,bb109*.5,1020.f,0.f,true);
        }else if(scene109==3){
            note109(.54f,eb109*.5,1160.f,.06f,true);
            for(int n109=0;n109<3;n109++){
                const double pitch109=n109==0?eb109:n109==1?gb109:bb109;
                note109(Crossing109::stroke(n109),pitch109,n109==2?2020.f:1760.f,
                    -.28f+.22f*float(n109),true);
            }
            note109(4.44f,line109.west?gb109:db109,1390.f,side109,false);
            note109(4.44f+(line109.west?slow109:quick109),line109.west?eb109:bb109,1210.f,-side109,true);
            note109(Crossing109::seal,eb109*.5,1800.f,-.07f,true);
            note109(Crossing109::seal+.106f,bb109*.5,1470.f,.24f,true);
            note109(Crossing109::seal+slow109,eb109*2.,1020.f,-.21f,true);
        }else{
            // "The name left open": D A C [rest] D. Dispatch only a
            // crossed note, never play through a skipped passage.
            constexpr double d113=293.664768,a113=440.,c113=523.25113,f113=349.228231;
            constexpr float beat113=Crossing109::tomorrow113;
            const float side113=line109.west?-.37f:.37f;
            const bool shared113=line109.shared113;
            if(scene109==Crossing109::towers113){
                // The last station takes the first phrase. The other end
                // completes it from across the stereo field before unlock.
                const float at113=Crossing109::approach113;
                note109(1.07f,d113,1280.f,side113,true);
                note109(1.07f+beat113,a113,980.f,side113,false);
                note109(1.07f+beat113*1.5f,c113,1020.f,side113,true);
                note109(1.07f+beat113*3.f,a113*.5,1140.f,-side113,true);
                note109(at113,d113*.5,1520.f,-side113,true);
                note109(at113+beat113*.5f,f113,980.f,-side113,false);
                note109(at113+beat113,a113,1120.f,side113,true);
                note109(ArchiveConfluenceOpen+.55f,d113,1180.f,0.f,true);
                note109(ArchiveConfluenceOpen+.62f,a113*.5,800.f,-side113,true);
            }else if(scene109==Crossing109::crystal113){
                const float at113=ArchiveFinishPortrait+.26f;
                // A single memory of the last move, not a second impact.
                switch(line109.strike113){
                case FinishSource::Blade:note109(at113,a113,980.f,-.19f,false);break;
                case FinishSource::Parry:
                    note109(at113,d113*.5,1200.f,-.32f,true);
                    note109(at113+.19f,a113,940.f,.32f,false);break;
                case FinishSource::Pulse:
                    note109(at113,d113,990.f,0.f,true);
                    note109(at113+.38f,d113*2.,680.f,-.20f,true);break;
                case FinishSource::Spell:
                    note109(at113,f113,940.f,.27f,true);
                    note109(at113+.21f,c113,870.f,-.27f,true);break;
                case FinishSource::Echo:
                    note109(at113,c113,980.f,-.26f,false);
                    note109(at113+beat113*.5f,c113,530.f,.26f,true);break;
                }
                note109(ArchiveKeyOffer-.36f,d113*.5,1210.f,-.20f,true);
                note109(ArchiveKeyOffer+1.02f,a113*.5,1230.f,-.19f,true);
                note109(ArchiveKeyOffer+1.02f+beat113*.5f,d113,860.f,.24f,true);
            }else if(scene109==Crossing109::sign113){
                note109(.87f,d113,1120.f,0.f,true);
                note109(.87f+beat113,a113,1080.f,-.15f,true);
                note109(.87f+beat113*1.5f,c113,880.f,.15f,false);
                const float at113=ArchiveEndingResolve+.59f;
                if(shared113){
                    note109(at113,d113,1100.f,-.33f,true);
                    note109(at113+beat113*.5f,f113,960.f,.33f,true);
                    note109(at113+beat113,a113,1000.f,-.33f,true);
                    note109(at113+beat113*1.5f,c113,820.f,.33f,false);
                    note109(at113+beat113*2.5f,d113*2.,720.f,0.f,true);
                }else{
                    note109(at113,c113*.5,960.f,.08f,true);
                    note109(at113+beat113,a113*.5,1140.f,.04f,true);
                    note109(at113+beat113*2.f,d113*.5,1260.f,0.f,true);
                }
            }else if(scene109==Crossing109::ferry113){
                constexpr float pace113=Crossing109::horn113;
                const float at113=Crossing109::reply113;
                note109(.68f,d113,1180.f,-.21f,true);
                note109(.68f+pace113,a113,920.f,-.16f,false);
                note109(.68f+pace113*1.5f,c113,870.f,-.09f,true);
                note109(3.02f,shared113?f113:a113*.5,1060.f,-.18f,true);
                // Keep both banks clear around the real horn, even if it
                // has been muted. No later phrase is queued on the device.
                if(last109<4.78f&&now109>=4.78f)
                    for(auto& v113:voices109)v113.damp=std::min(v113.damp,.9992f);
                note109(at113,d113*.5,1210.f,.28f,true);
                note109(at113+pace113*.5f,shared113?f113:a113*.5,940.f,shared113?-.28f:.16f,true);
                note109(at113+pace113,shared113?a113:d113,810.f,shared113?.23f:.04f,true);
                note109(at113+pace113*1.75f,shared113?d113*2.:d113*.5,730.f,0.f,true);
            }
        }
        last109=now109;
    }
    bool active()const noexcept{return alive109;}
    void mix(float& l109,float& r109)noexcept{
        alive109=false;
        for(auto& v109:voices109){
            if(v109.level<.035f)continue;
            alive109=true;
            v109.phase+=v109.step;v109.edge+=v109.rimStep;
            v109.attack+=v109.edgeAttack113*(1.f-v109.attack);
            const float fundamental109=reed109(v109.phase);
            const float rim109=v109.bright*reed109(v109.edge);
            const float octave109=.116f*reed109(v109.phase*2u+0x0d000000u);
            const float breath109=(fundamental109+octave109+rim109)*v109.level*v109.attack;
            l109+=breath109*(.91f-v109.pan);
            r109+=breath109*(.91f+v109.pan);
            v109.level*=v109.damp;v109.bright*=.99958f;
        }
    }
};
class MusicDeck{
    static constexpr int Rate=32000,Frames=1536;
    struct Block{
        std::array<int16_t,Frames*2> pcm{};
        WAVEHDR header{};
        uint64_t sequence=0;
        bool prepared=false,accepted=false;
    };
    HWAVEOUT device=nullptr;
    using Pool89=std::array<Block,4>;
    std::unique_ptr<Pool89> pool89;
    WavePort89* wave89=&WavePort89::native();
    uint64_t generated89=0;
    bool retiring89=false,resetDone89=false;
    unsigned errorsInRow89=0,backoff89=250;
    ULONGLONG retryAt89=0,lastReturn89=0;
    uint64_t stalledSequence89=0;
    ULONGLONG stalledSince89=0;
    bool pausedForFocus=false;
    static constexpr size_t TrackCount=size_t(MusicCue::Count);
    std::array<std::vector<int16_t>,TrackCount> tracks;
    // Exactly one cursor per cue, even when an outgoing cue becomes the target.
    std::array<size_t,TrackCount> cueSampleOffsets{},fadingIds{};
    std::array<double,TrackCount> bed{};
    size_t fadingCount=0;
    MusicCue cue=MusicCue::Count;
    static constexpr int Crossfade=Rate*3/2;
    static constexpr double QuarterTurn=1.57079632679489661923;
    int fadeIn=0,fadeLength=Crossfade;
    double fadeArc=0,silence=1;
    float gain=0;
    double nextAngle()const{
        return QuarterTurn-fadeArc*(double(fadeIn)/fadeLength);
    }
    void mixTrack(size_t id,float* pair,float weight){
        const auto& pcm=tracks[id];
        auto& offset=cueSampleOffsets[id];
        const float seam=musicSeamWeight(offset/2,pcm.size()/2);
        for(int c=0;c<2;++c){
            float value=pcm[offset+c];
            if(seam!=0.f)value+=seam*(pcm[pcm.size()-2+c]-pcm[c]);
            pair[c]+=weight*value;
        }
        offset+=2;
        if(offset==pcm.size())offset=0;
    }
    void finishFade(){
        for(size_t j=0;j<fadingCount;++j){
            const size_t id=fadingIds[j];
            cueSampleOffsets[id]=0;
            bed[id]=0;
        }
        fadingCount=0;
        silence=0;
    }
    float targetGain(int duck)const{return (volume/100.f)*(duck/100.f)*.72f;}
public:
    StationScore station;
    GardenMusic138 garden138;
    SaltDuet145::Bus saltDuet145;
    GangwayAir104 gangwayAir104;
    ArchiveAir122 archiveAir122;
    FerryBed123 ferryBed123;
    NightRound109 north109;
    int volume=65;
    // Preserve queued and rejected PCM and the mix cursor across temporary focus loss.
    struct FocusAudioStats{
        uint64_t pauseCalls=0,restartCalls=0;
        MMRESULT pauseResult=MMSYSERR_NOERROR,restartResult=MMSYSERR_NOERROR;
    } focusAudio;
    using DriverOp88=WavePort89::Op;
    void bindPort89(WavePort89& port){wave89=&port;}
    struct DriverError88 {uint64_t count=0;MMRESULT last=MMSYSERR_NOERROR;};
    std::array<DriverError88,size_t(DriverOp88::Count)> errors88{};
    bool driverOk88(DriverOp88 operation,MMRESULT result){
        if(result==MMSYSERR_NOERROR)return true;
        auto& issue=errors88[size_t(operation)];
        issue.last=result;
        ++issue.count;
        if((issue.count&(issue.count-1))==0){
            static constexpr const wchar_t* names[]={L"open",L"prepare",L"write",L"pause",L"restart",L"reset",L"unprepare",L"close"};
            wchar_t detail88[128]{};
            swprintf_s(detail88,L"Music waveOut %ls failed (%u), count %llu\n",names[size_t(operation)],
                       unsigned(result),static_cast<unsigned long long>(issue.count));
            OutputDebugStringW(detail88);
        }
        return false;
    }
    bool pauseForFocus(){
        if(!device||pausedForFocus||resetDone89)return true;
        ++focusAudio.pauseCalls;
        focusAudio.pauseResult=wave89->call(DriverOp88::Pause,device);
        pausedForFocus=driverOk88(DriverOp88::Pause,focusAudio.pauseResult);
        if(!pausedForFocus&&++pauseErrors89>=3){
            beginRetire89(false);
            if(!closeDevice88())return false;
            pauseErrors89=0;
            return true;
        }
        if(pausedForFocus)pauseErrors89=0;
        return pausedForFocus;
    }
    bool suspend(){
        if(device)beginRetire89(false);
        if(device&&!closeDevice88())return false;
        if(pool89)for(auto& b:*pool89)b.sequence=0;
        gain=0;
        return true;
    }
    MusicDeck()=default;
    MusicDeck(const MusicDeck&)=delete;
    MusicDeck& operator=(const MusicDeck&)=delete;
    bool closeDevice88(){
        if(!device)return true;
        if(!resetDone89){
            if(!driverOk88(DriverOp88::Reset,wave89->call(DriverOp88::Reset,device)))return false;
            resetDone89=true;
        }
        for(auto& b:*pool89)if(b.prepared){
            if((b.header.dwFlags&WHDR_INQUEUE)||
               !driverOk88(DriverOp88::Unprepare,wave89->call(DriverOp88::Unprepare,device,&b.header)))return false;
            b.prepared=false;
        }
        if(!driverOk88(DriverOp88::Close,wave89->call(DriverOp88::Close,device)))return false;
        device=nullptr;
        for(auto& b:*pool89){b.header={};b.accepted=false;}
        retiring89=resetDone89=pausedForFocus=false;
        stalledSequence89=0;
        errorsInRow89=pauseErrors89=0;
        return true;
    }
    void quarantine89()noexcept{
        // Driver calls may still refer to these addresses. Release only the
        // four fixed packets to process lifetime, never the decoded score.
        (void)pool89.release();
        if(wave89==&WavePort89::native())WavePort89::musicLost89.store(true);
        device=nullptr;
    }
    ~MusicDeck(){if(!closeDevice88())quarantine89();}
private:
    unsigned pauseErrors89=0;
    // Only natural returns observed before the first Reset attempt advance the
    // confirmed cursor. DONE after Reset establishes ownership, never playback.
    unsigned acknowledge89(){
        unsigned pending89=0;
        uint64_t oldest89=0,newestDone89=0;
        for(auto& b:*pool89)if(b.accepted){
            if((b.header.dwFlags&(WHDR_DONE|WHDR_INQUEUE))==WHDR_DONE){
                newestDone89=std::max(newestDone89,b.sequence);
                b.sequence=0;b.accepted=false;
                lastReturn89=wave89->nowMs();backoff89=250;
            }else{
                ++pending89;
                if(!oldest89||b.sequence<oldest89)oldest89=b.sequence;
            }
        }
        if(stalledSequence89!=oldest89)stalledSequence89=0;
        if(!stalledSequence89&&oldest89&&newestDone89>oldest89){
            stalledSequence89=oldest89;
            stalledSince89=wave89->nowMs();
        }
        return pending89;
    }
    void beginRetire89(bool watchdog89){
        if(retiring89||resetDone89)return;
        const unsigned uncertain89=acknowledge89();
        if(watchdog89)wave89->incident("watchdog",uncertain89);
        wave89->incident("overlap",uncertain89);
        retiring89=true;
        retryAt89=0;
    }
    void serviceRetire89(){
        if(!closeDevice88())wave89->incident("retained",0);
        retryAt89=wave89->nowMs()+backoff89;
        backoff89=std::min(2000u,backoff89*2u);
    }
    void failure89(){
        if(++errorsInRow89<3){retryAt89=wave89->nowMs()+40u;return;}
        beginRetire89(false);
        serviceRetire89();
    }
    bool send89(Block& b){
        if(!b.prepared){
            b.header.lpData=reinterpret_cast<LPSTR>(b.pcm.data());
            b.header.dwBufferLength=DWORD(sizeof(b.pcm));
            if(!driverOk88(DriverOp88::Prepare,wave89->call(DriverOp88::Prepare,device,&b.header))){
                failure89();return false;
            }
            b.prepared=true;
        }
        if((b.header.dwFlags&WHDR_INQUEUE)||
           !driverOk88(DriverOp88::Write,wave89->call(DriverOp88::Write,device,&b.header))){
            failure89();return false;
        }
        b.accepted=true;
        errorsInRow89=0;
        return true;
    }
    struct ScoreDecode {
        std::span<const uint8_t> remaining;
        std::vector<int16_t> pcm;
        int predicted[2]{},index[2]{};
        bool begin(MusicCue track){
            if(size_t(track)>=size_t(MusicCue::Count))return false;
            const auto bytes=embeddedResource(static_cast<WORD>(1000+static_cast<int>(track)));
            if(bytes.empty()||bytes.size()>pcm.max_size()/2)return false;
            try{pcm.reserve(bytes.size()*2);}catch(const std::bad_alloc&){return false;}
            // RT_RCDATA lives in the executable and stays valid between frames.
            remaining=bytes;
            return true;
        }
    };
    ScoreDecode ahead87;
    MusicCue aheadCue87=MusicCue::Count;
    static void decodeFrames(ScoreDecode& state,size_t budget){
        static constexpr int steps[]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,
            80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,
            963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,
            7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
        static constexpr int offsets[]={-1,-1,-1,-1,2,4,6,8};
        auto& predicted=state.predicted;
        auto& index=state.index;
        auto& pcm=state.pcm;
        const auto bytes=state.remaining.first(std::min(budget,state.remaining.size()));
        for(unsigned v:bytes)for(int c=0;c<2;c++){
            const int q=(v>>(c*4))&15,step=steps[index[c]];
            const int amount=(step>>3)+((q&4)?step:0)+((q&2)?step>>1:0)+((q&1)?step>>2:0);
            predicted[c]=std::clamp(predicted[c]+((q&8)?-amount:amount),-32768,32767);
            index[c]=std::clamp(index[c]+offsets[q&7],0,88);
            pcm.push_back(static_cast<int16_t>(predicted[c]));
        }
        state.remaining=state.remaining.subspan(bytes.size());
    }
public:
    static std::vector<int16_t> decode(MusicCue track){
        ScoreDecode state;
        if(!state.begin(track))return {};
        decodeFrames(state,state.remaining.size());
        return std::move(state.pcm);
    }
    // Share the original one-slot decoder. Finishing early does not select a
    // track, start the fade, publish a cursor or disturb the device queue.
    void prepareUpcomingScore(MusicCue wanted){
        if(size_t(wanted)>=tracks.size()||!tracks[size_t(wanted)].empty())wanted=MusicCue::Count;
        if(aheadCue87!=wanted){
            ahead87=ScoreDecode{};
            aheadCue87=wanted;
            // Remember a failed prefetch until the target changes. The actual
            // select still retries through the normal synchronous path.
            if(wanted!=MusicCue::Count&&!ahead87.begin(wanted))return;
        }
        if(!ahead87.remaining.empty())decodeFrames(ahead87,16384u);
    }
    bool prepareTrack(MusicCue wanted){
        if(size_t(wanted)>=tracks.size())return false;
        auto& samples=tracks[size_t(wanted)];
        if(samples.empty()){
            if(wanted==aheadCue87&&!ahead87.pcm.empty()){
                if(!ahead87.remaining.empty())decodeFrames(ahead87,ahead87.remaining.size());
                samples.swap(ahead87.pcm);
                ahead87=ScoreDecode{};
                aheadCue87=MusicCue::Count;
            }else samples=decode(wanted);
        }
        return !samples.empty();
    }
    bool selectTrack(MusicCue wanted){
        if(wanted==cue)return cue!=MusicCue::Count;
        if(!prepareTrack(wanted))return false;
        // Freeze the gains of the NEXT sample. Include silence during startup
        // so interrupting the first fade never boosts a quiet intro to full gain.
        if(cue!=MusicCue::Count){
            const double angle=nextAngle();
            const double outgoing=fadeIn?std::cos(angle):0.;
            silence*=outgoing;
            for(size_t j=0;j<fadingCount;++j)bed[fadingIds[j]]*=outgoing;
            bed[size_t(cue)]=fadeIn?std::sin(angle):1.;
        }
        cue=wanted;
        const size_t target=size_t(wanted);
        const double incoming=bed[target];
        bed[target]=0;
        double power=silence*silence;
        fadingCount=0;
        for(size_t id=0;id<TrackCount;++id){
            if(id==target)continue;
            if(bed[id]<1.e-12){bed[id]=0;cueSampleOffsets[id]=0;continue;}
            fadingIds[fadingCount++]=id;
            power+=bed[id]*bed[id];
        }
        // Rotate the normalized residual mix toward the requested cue. A new
        // cue takes 48000 frames; reversing a two-cue fade retraces its arc.
        const double residual=std::sqrt(power);
        fadeArc=std::atan2(residual,incoming);
        fadeIn=int(std::lround(Crossfade*fadeArc/QuarterTurn));
        if(!fadeIn){finishFade();return true;}
        fadeLength=fadeIn;
        silence/=residual;
        for(size_t j=0;j<fadingCount;++j)bed[fadingIds[j]]/=residual;
        return true;
    }
    // Diagnostics refer to the next rendered stereo frame, before scene gain.
    double trackWeight(MusicCue id)const{
        if(size_t(id)>=TrackCount||cue==MusicCue::Count)return 0.;
        if(!fadeIn)return id==cue?1.:0.;
        return id==cue?std::sin(nextAngle()):bed[size_t(id)]*std::cos(nextAngle());
    }
    size_t trackFrame(MusicCue id)const{return size_t(id)<TrackCount?cueSampleOffsets[size_t(id)]/2:0;}
    void mixSamples(int16_t* output,int count,float desired){
        if(!output||count<=0||cue==MusicCue::Count)return;
        const bool mixSaltDuet145=saltDuet145.active();
        for(int i=0;i<count;++i){
            float pair[2]{};
            if(fadeIn){
                const double angle=nextAngle(),outgoing=std::cos(angle);
                mixTrack(size_t(cue),pair,float(std::sin(angle)));
                for(size_t j=0;j<fadingCount;++j){
                    const size_t id=fadingIds[j];
                    mixTrack(id,pair,float(bed[id]*outgoing));
                }
                if(--fadeIn==0)finishFade();
            }else mixTrack(size_t(cue),pair,1.f);
            if(garden138.active())garden138.mix(pair[0],pair[1]);
            if(mixSaltDuet145)saltDuet145.mix(pair[0],pair[1]);
            station.mix(pair[0],pair[1]);
            if(north109.active())north109.mix(pair[0],pair[1]);
            gain+=(desired-gain)*.00065f;
            // Equal-power fades do not bound correlated peaks. Keep both
            // channels linked, with unity response below the last 0.21 dB.
            float scale=gain;
            const bool shipAir122=gangwayAir104.active(),ringAir122=archiveAir122.active();
            const bool boatAir123=ferryBed123.active();
            if(shipAir122||ringAir122||boatAir123){
                pair[0]*=gain;pair[1]*=gain;
                if(shipAir122)gangwayAir104.mix(pair[0],pair[1]);
                if(ringAir122)archiveAir122.mix(pair[0],pair[1]);
                if(boatAir123)ferryBed123.mix(pair[0],pair[1]);
                scale=1.f;
            }
            const float peak=std::max(std::abs(pair[0]),std::abs(pair[1]))*scale;
            if(peak>32000.f){
                const float excess=peak-32000.f;
                scale*=(32000.f+767.f*excess/(767.f+excess))/peak;
            }
            for(float value:pair)*output++=int16_t(std::clamp(value*scale,-32768.f,32767.f));
        }
    }
    // Device-free rendering and waveOut share the same state and mixer.
    // Supply count stereo frames (2*count samples) at 32000 Hz.
    bool renderPcm(MusicCue wanted,int16_t* output,int count,int duck=100){
        if(!output||count<=0||!selectTrack(wanted))return false;
        mixSamples(output,count,targetGain(duck));
        return true;
    }
    bool tick(MusicCue wanted,int duck=100,HANDLE wake88=nullptr,ScoreOutput88* output88=nullptr){
        // Only the owner can restart, after receiving an active gameplay decision.
        const auto now89=wave89->nowMs();
        if(now89<retryAt89)return false;
        if(retiring89||resetDone89){serviceRetire89();return false;}
        if(!pool89)pool89=std::make_unique<Pool89>();
        auto& buffers=*pool89;
        if(pausedForFocus){
            if(!device)return false;
            ++focusAudio.restartCalls;
            focusAudio.restartResult=wave89->call(DriverOp88::Restart,device);
            if(!driverOk88(DriverOp88::Restart,focusAudio.restartResult)){failure89();return false;}
            pausedForFocus=false;
            lastReturn89=now89;
            stalledSince89=now89;
        }
        if(!device&&!output88){
            WAVEFORMATEX format{WAVE_FORMAT_PCM,2,Rate,Rate*4,4,16,0};
            HWAVEOUT opened=nullptr;
            if(!driverOk88(DriverOp88::Open,wave89->call(DriverOp88::Open,opened,nullptr,&format,wake88))){
                retryAt89=wave89->nowMs()+2000u;return false;
            }
            device=opened;
            lastReturn89=wave89->nowMs();
        }
        bool submitted=false;
        if(!output88){
            const auto outstanding89=acknowledge89();
            if(outstanding89&&(wave89->nowMs()-lastReturn89>=1500u||
                              (stalledSequence89&&wave89->nowMs()-stalledSince89>=1500u))){
                beginRetire89(true);serviceRetire89();return false;
            }
            if(stalledSequence89)return false;
            if(!outstanding89)lastReturn89=wave89->nowMs();
            // Retry rejected writes and any uncertain tail in original order,
            // without advancing the decoder or recomputing the previous gain.
            for(;;){
                Block* oldest89=nullptr;
                for(auto& b:buffers)if(!b.accepted&&b.sequence&&(!oldest89||b.sequence<oldest89->sequence))
                    oldest89=&b;
                if(!oldest89)break;
                if(!send89(*oldest89))return submitted;
                submitted=true;
            }
        }
        if(!selectTrack(wanted))return submitted;
        for(auto& b:buffers){
            const unsigned slot88=static_cast<unsigned>(&b-buffers.data());
            if(output88&&!output88->writable(slot88))continue;
            if(b.sequence||(b.header.dwFlags&WHDR_INQUEUE))continue;
            const float priorGain88=gain;
            if(!renderPcm(wanted,b.pcm.data(),Frames,duck))return false;
            if(output88){
                if(!output88->write(slot88,b.pcm.data(),Frames,int(cue),priorGain88,gain))
                    throw std::runtime_error("Music receiver rejected PCM");
                submitted=true;
                continue;
            }
            b.sequence=++generated89;
            if(!send89(b))break;
            submitted=true;
        }
        return submitted;
    }
};

// A complete value snapshot. No game, renderer or menu object crosses threads.
struct ScoreFrame88 {
    MusicCue wanted=MusicCue::Count,upcoming=MusicCue::Count;
    int volume=65,sceneDuck=100,nearDuck=100;
    float distance=100.f,sync=0.f;
    unsigned pressure=0;
    bool explore=false,opened=false,carrying=false,letterRegion=false,prefetch=false;
    float hull104=0.f,wind104=0.f,ward120=0.f,watch120=0.f,lookoutPane136=0.f;
    float open122=0.f,hall122=0.f,shore122=0.f;
    float rope123=0.f,wash123=0.f,berth123=0.f;
    Crossing109 north109{};
    GardenMusic138::Stage garden138=GardenMusic138::Stage::Off;
    bool gardenQuiet138=false;
    SaltDuet145::MixFrame saltDuet145{};
    unsigned refreshBanks124=0;
    int applyTo(MusicDeck& target)const{
        // The owner may clear a stale open failure, never a running sample head.
        target.station.retryUnmapped124(refreshBanks124);
        target.north109.set(north109);
        target.garden138.set(garden138,gardenQuiet138);
        if(saltDuet145.play||target.saltDuet145.active())target.saltDuet145.set(saltDuet145);
        target.gangwayAir104.set(hull104,wind104,lookoutPane136);
        target.gangwayAir104.northAir120(ward120,watch120);
        target.archiveAir122.set(open122,hall122,shore122);
        target.ferryBed123.set(rope123,wash123,berth123);
        target.volume=volume;
        target.station.set(explore,distance,pressure,sync,opened);
        target.station.letter.set(carrying,letterRegion);
        return target.station.length()?std::min(sceneDuck,nearDuck):sceneDuck;
    }
};

// One owner for all mutable mixer, decoder and waveOut state. The inbox lock
// protects only value copies. Neither the driver nor the mixer runs under it.
class LiveMusic88 {
    enum class Action {Play,Pause,Movie};
    struct Entry {
        ScoreFrame88 state{};
        Action operation=Action::Play;
        uint64_t serial=0;
    };
    struct Session {
        ScoreOutput88* const receiver;
        const bool continuous;
        std::mutex gate;
        std::condition_variable progress;
        std::array<Entry,32> inbox{};
        uint64_t sent=0,done=0;
        uint64_t rejected89=0;
        bool failed=false;
        HANDLE wake=nullptr;
        std::jthread owner;
        explicit Session(ScoreOutput88* endpoint):receiver(endpoint),continuous(!endpoint||endpoint->realtime()){
            wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
            if(!wake)throw std::runtime_error("Cannot open music event");
            try{owner=std::jthread([this](std::stop_token stop){run(stop);});}
            catch(...){CloseHandle(wake);throw;}
        }
        Session(const Session&)=delete;
        Session& operator=(const Session&)=delete;
        bool submit(const ScoreFrame88& value,Action kind,bool wait){
            std::unique_lock lock(gate);
            const auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(receiver?5000:250);
            if(!progress.wait_until(lock,until,[this]{return failed||sent-done<inbox.size();})){
                if(receiver)throw std::runtime_error("Music inbox timed out");
                // Preserve the latest transport state even if a driver is wedged.
                // The in-progress entry was copied under gate before servicing.
                auto& last=inbox[(sent-1)%inbox.size()];
                if(last.operation==Action::Play||kind!=Action::Play)last={value,kind,sent};
                OutputDebugStringW(L"Music backlog overflow, transport state prioritized.\n");
                SetEvent(wake);
                return false;
            }
            if(failed)throw std::runtime_error("Music owner stopped");
            const auto next=sent+1;
            inbox[sent%inbox.size()]={value,kind,next};
            sent=next;
            SetEvent(wake);
            if(wait){
                if(!progress.wait_until(lock,until,[this,next]{return failed||done>=next;})){
                    if(receiver)throw std::runtime_error("Music barrier timed out");
                    OutputDebugStringW(L"Music transport acknowledgement delayed.\n");
                    return false;
                }
                if(failed)throw std::runtime_error("Music owner failed");
                if(rejected89==next){
                    if(receiver)throw std::runtime_error("Music transport refused control");
                    return false;
                }
            }
            return true;
        }
        void drain(){
            std::unique_lock lock(gate);
            if(!progress.wait_for(lock,std::chrono::seconds(5),[this]{return failed||done==sent;}))
                throw std::runtime_error("Music drain timed out");
            if(failed)throw std::runtime_error("Music owner failed before drain");
        }
        void run(std::stop_token stop)noexcept{
            std::unique_ptr<MusicDeck> player;
            try{
                player=std::make_unique<MusicDeck>();
                auto* faultPort89=receiver?receiver->port89():nullptr;
                if(faultPort89)player->bindPort89(*faultPort89);
                auto* direct88=faultPort89?nullptr:receiver;
                bool playing=false,paused=false;
                MusicCue selected=MusicCue::Count;
                int duck=100;
                while(!stop.stop_requested()){
                    Entry command;
                    {
                        const std::lock_guard lock(gate);
                        if(sent!=done)command=inbox[done%inbox.size()];
                    }
                    if(command.serial){
                        bool complete89=true;
                        if(command.operation==Action::Pause){
                            if(receiver&&!paused)receiver->focus(true);
                            for(unsigned n89=0;n89<3;++n89){
                                complete89=player->pauseForFocus();
                                if(complete89||stop.stop_requested())break;
                                if(n89<2)Sleep(16u<<n89);
                            }
                            playing=false;paused=true;
                        }else if(command.operation==Action::Movie){
                            for(unsigned n89=0;n89<3;++n89){
                                complete89=player->suspend();
                                if(complete89||stop.stop_requested())break;
                                if(n89<2)Sleep(16u<<n89);
                            }
                            playing=false;paused=false;
                        }else{
                            const auto& scene=command.state;
                            selected=scene.wanted;
                            duck=scene.applyTo(*player);
                            if(receiver){
                                if(paused)receiver->focus(false);
                                receiver->apply(command.serial,int(selected),scene.volume,duck);
                            }
                            paused=false;playing=true;
                            player->tick(selected,duck,wake,direct88);
                            if(scene.prefetch)player->prepareUpcomingScore(scene.upcoming);
                        }
                        {
                            const std::lock_guard lock(gate);
                            if(!complete89)rejected89=command.serial;
                            done=command.serial;
                        }
                        progress.notify_all();
                        continue;
                    }
                    // Completion notifications can coalesce. Scan every header
                    // on wake, with a bounded retry after transient driver errors.
                    const DWORD waited=WaitForSingleObject(wake,playing&&continuous?12u:INFINITE);
                    if(waited==WAIT_FAILED)throw std::runtime_error("Music completion wait failed");
                    if(stop.stop_requested())break;
                    {
                        const std::lock_guard lock(gate);
                        if(sent!=done)continue;
                    }
                    if(playing&&continuous)player->tick(selected,duck,wake,direct88);
                }
            }catch(...){
                {
                    const std::lock_guard lock(gate);
                    failed=true;
                }
                progress.notify_all();
            }
            if(player){
                for(unsigned attempt=0;attempt<4&&!player->closeDevice88();++attempt)Sleep(8);
                if(!player->closeDevice88()){
                    // A failed driver can still own the headers and signal the
                    // handle. Quarantine both until process exit in this case.
                    player->quarantine89();
                    retained=true;
                    OutputDebugStringW(L"Music driver did not release its buffers.\n");
                }
            }
        }
        bool retained=false;
        ~Session(){
            owner.request_stop();
            SetEvent(wake);
            owner.join();
            if(!retained)CloseHandle(wake);
        }
    };
    ScoreOutput88* destination=nullptr;
    std::unique_ptr<Session> session;
    DWORD lastFailure88=0;
    bool cooling88=false,probePauseFailure88=false;
    void isolateFailure88()noexcept{
        session.reset();
        cooling88=true;
        lastFailure88=GetTickCount();
        OutputDebugStringW(L"Music worker unavailable, delaying recovery.\n");
    }
public:
    void attach(ScoreOutput88* endpoint){
        if(session||!endpoint)throw std::runtime_error("Unexpected music receiver attachment");
        destination=endpoint;
    }
    bool attached()const{return destination!=nullptr;}
    void post(const ScoreFrame88& value,bool wait=false){
        if(probePauseFailure88)throw std::runtime_error("Music receiver pause failed");
        if(!destination&&cooling88&&GetTickCount()-lastFailure88<2000u)return;
        try{
            if(!session)session=std::make_unique<Session>(destination);
            session->submit(value,Action::Play,wait);
            cooling88=false;
        }catch(...){
            if(destination)throw;
            isolateFailure88();
        }
    }
    void pauseForFocus()noexcept{
        try{if(session)session->submit({},Action::Pause,true);}
        catch(...){
            if(destination){session.reset();probePauseFailure88=true;}
            else isolateFailure88();
        }
    }
    bool suspend(){
        try{return !session||session->submit({},Action::Movie,true);}
        catch(...){
            if(destination)throw;
            isolateFailure88();
            return false;
        }
    }
    void drain(){
        if(probePauseFailure88)throw std::runtime_error("Music receiver pause failed");
        if(session)session->drain();
    }
    void stop(){session.reset();destination=nullptr;}
};
