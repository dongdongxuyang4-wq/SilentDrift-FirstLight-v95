#pragma once
#include "StationChimes.h"
// Spread only the endpoint mismatch across 2 ms on each side of a loop.
// No skipped frames, so score markers stay aligned with the game clock.
inline float musicSeamWeight(size_t frame,size_t length){
    constexpr size_t width=64;
    if(length<2*width||(frame>=width&&frame<length-width))return 0.f;
    const size_t distance=frame<width?frame:length-1-frame;
    const float x=1.f-float(distance)/float(width);
    return (frame<width?.5f:-.5f)*x*x*(3.f-2.f*x);
}
// Single pass from the clock to the letter desk, pausing outside the region.
class LetterScore {
    const short* samples=nullptr;
    const void* mapping=nullptr;
    unsigned frames=0,head=0;
    float gain=0;
    bool attempted=false,desired=false;
    bool load(){
        if(attempted)return samples!=nullptr;
        attempted=true;
        wchar_t path[32768]{};
        const DWORD len=GetModuleFileNameW(nullptr,path,32768);
        if(!len||len>=32768)return false;
        std::wstring base(path,len);
        auto slash=base.find_last_of(L"\\/");
        if(slash==std::wstring::npos)return false;
        base.resize(slash+1);
        base+=L"Unaddressed-v1.sdr";
        HANDLE file=CreateFileW(base.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        LARGE_INTEGER size{};
        HANDLE section=nullptr;
        if(GetFileSizeEx(file,&size)&&size.QuadPart>16+32000*4*30&&size.QuadPart<=16+32000*4*180)
            section=CreateFileMappingW(file,nullptr,PAGE_READONLY,0,0,nullptr);
        CloseHandle(file);
        if(!section)return false;
        const auto* data=static_cast<const DWORD*>(MapViewOfFile(section,FILE_MAP_READ,0,0,0));
        CloseHandle(section);
        if(!data)return false;
        if(data[0]!=0x31524453u||data[1]!=32000u||data[3]!=2u||size.QuadPart!=16LL+4LL*data[2]){
            UnmapViewOfFile(data);return false;
        }
        mapping=data;frames=data[2];samples=reinterpret_cast<const short*>(data+4);
        return true;
    }
public:
    LetterScore()=default;
    void retryUnmapped124() noexcept {if(!samples)attempted=false;}
    LetterScore(const LetterScore&)=delete;
    LetterScore& operator=(const LetterScore&)=delete;
    ~LetterScore(){if(mapping)UnmapViewOfFile(mapping);}
    void set(bool hasList,bool inRegion){
        if(!hasList&&gain==0.f)head=0;
        desired=hasList&&inRegion&&load();
    }
    void mix(float& left,float& right){
        if(!samples||head>=frames||(!desired&&gain==0.f))return;
        const float tail=std::clamp(float(frames-head)/96000.f,0.f,1.f);
        gain=desired?std::min(tail,gain+1.f/39680.f):std::max(0.f,gain-1.f/16000.f);
        const float dry=std::cos(gain*1.57079633f),wet=std::sin(gain*1.57079633f);
        left=left*dry+samples[head*2]*wet;
        right=right*dry+samples[head*2+1]*wet;
        if(++head==frames)gain=0;
    }
    unsigned position()const{return head;}
    float level()const{return gain;}
};

// One immutable, sample-interleaved bank. Only the music candidate ships with it.
// Existing builds keep their original score when the optional bank is absent.
class StationScore {
    const short* samples=nullptr;
    const void* mapping=nullptr;
    unsigned frames=0,head=0;
    bool attempted=false;
    float blend=0,reply=0,ensemble=0;
    float nearTarget=0,answerTarget=0,bowTarget=0;
    unsigned mediaEpoch124=0;
    static float curve(float x){
        x=std::clamp(x,0.f,1.f);
        return x*x*(3.f-2.f*x);
    }
    bool load(){
        if(attempted)return samples!=nullptr;
        attempted=true;
        wchar_t path[32768]{};
        const DWORD len=GetModuleFileNameW(nullptr,path,32768);
        if(!len||len>=32768)return false;
        std::wstring base(path,len);
        auto slash=base.find_last_of(L"\\/");
        if(slash==std::wstring::npos)return false;
        base.resize(slash+1);
        base+=L"BorrowedSecond-v2.sdb";
        HANDLE file=CreateFileW(base.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        LARGE_INTEGER size{};
        HANDLE section=nullptr;
        if(GetFileSizeEx(file,&size)&&size.QuadPart>16+32000*12*30&&size.QuadPart<=16+32000*12*180)
            section=CreateFileMappingW(file,nullptr,PAGE_READONLY,0,0,nullptr);
        CloseHandle(file);
        if(!section)return false;
        const auto* data=static_cast<const DWORD*>(MapViewOfFile(section,FILE_MAP_READ,0,0,0));
        CloseHandle(section);
        if(!data)return false;
        if(data[0]!=0x32424453u||data[1]!=32000u||data[3]!=3u||size.QuadPart!=16LL+12LL*data[2]){
            UnmapViewOfFile(data);return false;
        }
        mapping=data;frames=data[2];samples=reinterpret_cast<const short*>(data+4);
        return true;
    }
public:
    StationChimes chimes;
    LetterScore letter;
    StationScore()=default;
    void retryUnmapped124(unsigned epoch124) noexcept {
        if(!epoch124||epoch124<=mediaEpoch124)return;
        mediaEpoch124=epoch124;
        if(!samples)attempted=false;
        letter.retryUnmapped124();
    }
    StationScore(const StationScore&)=delete;
    StationScore& operator=(const StationScore&)=delete;
    ~StationScore(){if(mapping)UnmapViewOfFile(mapping);}
    void set(bool explore,float meters,unsigned pressure,float sync,bool opened){
        nearTarget=explore?curve((22.f-meters)/12.f):0.f;
        if(nearTarget>0&&!load())nearTarget=0;
        chimes.follow(nearTarget>.75f,pressure,sync,opened,head);
        answerTarget=opened||pressure||sync>0.f?1.f:.25f;
        bowTarget=opened?1.f:.15f+.85f*curve(sync);
    }
    void mix(float& left,float& right){
        mixStation(left,right);
        letter.mix(left,right);
    }
    void mixStation(float& left,float& right){
        if(!samples||(!nearTarget&&!blend))return;
        blend+=(nearTarget-blend)*(nearTarget>blend?.000065f:.000117f);
        if(nearTarget==0.f&&blend<.0001f){blend=reply=ensemble=0;head=0;chimes.reset();return;}
        reply+=(answerTarget-reply)*(answerTarget>reply?.00023f:.000097f);
        ensemble+=(bowTarget-ensemble)*(bowTarget>ensemble?.00021f:.000084f);
        const short* s=samples+6u*head;
        // The previous exploration cue keeps running underneath the station.
        const float dry=std::cos(blend*1.57079633f),wet=std::sin(blend*1.57079633f);
        // Leave the principal line intact while the glass takes the answer.
        const float responseGain=reply*(1.f-.18f*chimes.activity());
        const auto stem=[&](const short* p){return p[0]+responseGain*p[2]+ensemble*p[4];};
        const float seam=musicSeamWeight(head,frames);
        const short* last=samples+6u*(frames-1);
        const auto channel=[&](int c){
            const float value=stem(s+c);
            return seam==0.f?value:value+seam*(stem(last+c)-stem(samples+c));
        };
        left=left*dry+wet*channel(0);
        right=right*dry+wet*channel(1);
        chimes.add(left,right,wet);
        if(++head==frames)head=0;
    }
    unsigned length()const{return frames;}
    unsigned position()const{return head;}
    float weight()const{return blend;}
    float response()const{return reply;}
    float strings()const{return ensemble;}
};
