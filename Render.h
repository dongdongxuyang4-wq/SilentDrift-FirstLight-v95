#pragma once

#include <windows.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

struct WindowPlayTraceV99 {
    using Path=std::filesystem::path;
    struct Row { long long begin{},end{},hostBegin{},hostEnd{}; long hr{}; unsigned seq{},width{},height{},chapter{},screen{},deck{},flags{},epoch{}; };
    static constexpr unsigned Capacity=262144;
    enum Flag:unsigned {Visible=1,Foreground=2,Focused=4,Minimized=8,Active=16,RegionMap=32,Dialogue=64,Cinema=128};
    Path root;
    std::vector<Row> rows;
    Row current{};
    long long frequency{};
    unsigned attempts{},dropped{},epoch{};
    bool finalized=false;
    static long long qpc() noexcept { LARGE_INTEGER t{}; QueryPerformanceCounter(&t); return t.QuadPart; }
    static bool realDir(const Path& p) {
        const DWORD a=GetFileAttributesW(p.c_str());
        return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY)&&!(a&FILE_ATTRIBUTE_REPARSE_POINT);
    }
    static Path session(std::wstring_view slug){
        if(slug.empty()||slug.size()>48) throw std::invalid_argument("Use a new alphanumeric trace label");
        for(auto c:slug) if(!((c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'-'||c==L'_'))
            throw std::invalid_argument("Invalid trace label");
        Path base=LR"(D:\SilentDrift\Reviews)";
        if(!realDir(base.parent_path())||!realDir(base))throw std::runtime_error("Unsafe trace parent");
        base/=L"SilentDrift-FirstLight-v158";
        std::filesystem::create_directory(base);
        if(!realDir(base))throw std::runtime_error("Unsafe trace candidate directory");
        Path out=base/(L"window-play-"+std::wstring(slug));
        if(!std::filesystem::create_directory(out))throw std::runtime_error("Trace label already used");
        return out;
    }
    explicit WindowPlayTraceV99(std::wstring_view slug):root(session(slug)){
        LARGE_INTEGER q{};if(!QueryPerformanceFrequency(&q))throw std::runtime_error("No QPC");
        frequency=q.QuadPart;
        std::ofstream pending(root/L"status.txt");
        pending<<"version=FirstLight-v158\nclosed=0\nqpc_hz="<<frequency<<"\ndisplay_events=not_recorded\n";
        pending.close();if(!pending)throw std::runtime_error("Cannot create trace status");
        rows.reserve(Capacity);
    }
    ~WindowPlayTraceV99(){if(!finalized)try{flush(false);}catch(...){}}
    void hostStart(HWND win,unsigned w,unsigned h) noexcept{
        current={};current.hostBegin=qpc();current.width=w;current.height=h;current.epoch=epoch;
        if(IsWindowVisible(win))current.flags|=Visible;
        if(GetForegroundWindow()==win)current.flags|=Foreground;
        if(GetFocus()==win)current.flags|=Focused;
        if(IsIconic(win))current.flags|=Minimized;
    }
    void mark(unsigned chapter,unsigned screen,unsigned deck,unsigned flags) noexcept{
        current.chapter=chapter;current.screen=screen;current.deck=deck;current.flags|=flags;
    }
    void presented(long hr,long long begin,long long end) noexcept{
        if(current.begin)hostEnd();
        current.seq=++attempts;current.begin=begin;current.end=end;current.hr=hr;
    }
    void hostEnd() noexcept{
        if(!current.begin)return;
        current.hostEnd=qpc();
        if(rows.size()<Capacity)rows.push_back(current);else ++dropped;
        current.begin=0;
    }
    void flush(bool clean=true){
        hostEnd();
        std::ofstream raw(root/L"window-play.csv");
        raw<<"seq,present_begin_qpc,present_end_qpc,host_begin_qpc,host_end_qpc,present_hr,client_w,client_h,chapter,screen,deck,flags,epoch\n";
        for(const auto& r:rows) raw<<r.seq<<','<<r.begin<<','<<r.end<<','<<r.hostBegin<<','<<r.hostEnd<<','<<r.hr<<','<<r.width<<','<<r.height<<','<<r.chapter<<','<<r.screen<<','<<r.deck<<','<<r.flags<<','<<r.epoch<<'\n';
        raw.close();if(!raw)throw std::runtime_error("Cannot write trace CSV");
        std::ofstream done(root/L"summary.txt");
        done<<"version=FirstLight-v158\nclosed="<<int(clean)<<"\nqpc_hz="<<frequency<<"\npresent_attempts="<<attempts<<"\nrows="<<rows.size()<<"\noverflow_rows="<<dropped<<"\ndisplay_events=not_recorded\n";
        done.close();if(!done)throw std::runtime_error("Cannot finalize trace summary");
        finalized=true;
    }
};

#include <map>
#include <atomic>
#include <memory>
#include <thread>
#include <stop_token>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <DirectXMath.h>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <cstdlib>
#include "Art.h"
#include "PostalShelf143.h"
#include "WallPoemArt147.h"
#include "BreakwaterLensArt.h"
#include "PassageHoodArt.h"
#include "EastHandoffArt.h"
#include "ArchiveReceiptReveal.h"
#include "DawnGardenArt138.h"
#include "Assets.h"
#include "HeroRearArt.h"
#include "HeroRearRestArt.h"
#include "HeroFrontWalkArt.h"
#include "HeroFrontRestArt.h"
#include "Movie.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <vector>

// Route-only probe. A single render thread owns all marks, including resource
// misses. Never write files, wait for the GPU, or query a worker inside a frame.
namespace boat92 {
using Clock=std::chrono::steady_clock;
using Time=Clock::time_point;
struct Trace;
inline thread_local Trace* sink=nullptr;
struct Trace {
    struct Row {
        unsigned frame;
        int destination,scene;
        float cine;
        const char* phase;
        const char* part;
        unsigned resource;
        int grade,previous;
        double begin,end;
    };
    std::vector<Row> rows;
    // These are nested time intervals, not additional frame time.
    struct Stripe97 { unsigned frame,id; size_t before,after,total; double begin,end; bool demand; };
    std::array<Stripe97,128> stripes97{};
    size_t used97=0;
    void record97(unsigned id97,size_t before97,size_t after97,size_t total97,Time begin97,bool demand97){
        if(used97==stripes97.size()){full=true;return;}
        stripes97[used97++]={frame,id97,before97,after97,total97,ms(begin97),ms(Clock::now()),demand97};
    }
    unsigned frame=0;
    int destination=0,scene=0;
    float cine=0.f;
    const char* phase=nullptr;
    Time origin{},cursor{};
    bool full=false;
    Trace(){
        if(sink)throw std::runtime_error("Nested boat probe");
        rows.reserve(8192);
        sink=this;
    }
    ~Trace(){sink=nullptr;}
    Trace(const Trace&)=delete;
    Trace& operator=(const Trace&)=delete;
    double ms(Time t)const{return std::chrono::duration<double,std::milli>(t-origin).count();}
    void add(const char* part,Time from,Time until,unsigned id=0,int grade=0,int previous=0){
        if(rows.size()==rows.capacity()){full=true;return;}
        rows.push_back({frame,destination,scene,cine,phase,part,id,grade,previous,ms(from),ms(until)});
    }
    void split(const char* part,Time t){add(part,cursor,t);cursor=t;}
    void finish(Time submitted){
        if(phase)split("afterPresent",submitted);
        phase=nullptr;
    }
    void save(const std::filesystem::path& folder)const{
        std::ofstream file(folder/L"boat-layers.csv");
        file.exceptions(std::ios::badbit|std::ios::failbit);
        file.precision(12);
        file<<"frame,destination,scene,cine_s,phase,part,resource,grade,previous,begin_ms,end_ms,elapsed_ms\n";
        for(const auto& entry:rows)
            file<<entry.frame<<','<<entry.destination<<','<<entry.scene<<','<<entry.cine<<','<<entry.phase
                <<','<<entry.part<<','<<entry.resource<<','<<entry.grade<<','<<entry.previous<<','<<entry.begin
                <<','<<entry.end<<','<<entry.end-entry.begin<<'\n';
        file.close();
        std::ofstream slices97(folder/L"grade-stripes97.csv");
        slices97.exceptions(std::ios::badbit|std::ios::failbit);
        slices97.precision(12);
        slices97<<"frame,resource,before_bytes,after_bytes,total_bytes,begin_ms,end_ms,demand\n";
        for(size_t p97=0;p97<used97;++p97){
            const auto& s97=stripes97[p97];
            slices97<<s97.frame<<','<<s97.id<<','<<s97.before<<','<<s97.after<<','<<s97.total
                    <<','<<s97.begin<<','<<s97.end<<','<<s97.demand<<'\n';
        }
        slices97.close();
        if(full||rows.empty())throw std::runtime_error("Missing or truncated boat timing");
    }
};
inline void split(const char* part){if(sink&&sink->phase)sink->split(part,Clock::now());}
inline Time stamp(){return sink&&sink->phase?Clock::now():Time{};}
inline void cost(const char* part,Time from,unsigned id,int grade=0,int previous=0){
    if(sink&&sink->phase)sink->add(part,from,Clock::now(),id,grade,previous);
}
}

using Microsoft::WRL::ComPtr;
using namespace DirectX;
inline void must(HRESULT hr,const char* context){
    if(FAILED(hr))throw std::runtime_error(std::string(context)+" ["+std::to_string(static_cast<unsigned long>(hr))+"]");
}
inline XMVECTOR xm(V v,float w=0){return XMVectorSet(v.x,v.y,v.z,w);}
struct Constants{
    XMFLOAT4X4 vp,inverse,lightView;
    XMFLOAT4 eyeTime,sunMode,control,coastWeather,gradeGain,gradeLift,shipServices;
    XMFLOAT4 dawnPumpService; // west charge, east hold/latch, left and right contacts
    XMFLOAT4 archiveMastService; // west replay, east latch, dial phase, remaining hold
    XMFLOAT4 watchDeck; // protect view, ordinary return, direction, occupied tread in metres
    XMFLOAT4 beaconService;
    XMFLOAT4 vaultSignal;
    XMFLOAT4 letterSignal;
    XMFLOAT4 deckEmitter; // xyz world-space centre, w signed emission
    XMFLOAT4 ceilingBays[5]; // aft, fore, inverse pitch, rail distance from axis
    XMFLOAT4 hullLightSpace; // origin X, origin Z, luminous inset, reference lighting
    XMFLOAT4 materialResponse; // x = world ink gain, yz = port/starboard bridge guide state
    XMFLOAT4 saltLamps[3];
    XMFLOAT4 shoreRecorders; // xy = approach, zw = recorded, in stop order 2/3
    XMFLOAT4 hospitalService; // relay, both pumps, allocation, three arrivals
    XMFLOAT4 wardSight;
    XMFLOAT4 archiveOriginals; // west, east, duel (-1) / decision (1), final key disposition
    XMFLOAT4 archiveKeySpace; // archive: key centre xz, horn z, heard; Dawn only: w = return boat open
    XMFLOAT4 recallSignal; // three battery counts, blocked / ready / aligned / handed over
    XMFLOAT4 arrivalService; // west and ridge channels, completed mail routes, post opened
};
static_assert(sizeof(Constants)==43*16,"Global scene constants must match the 43 HLSL registers");
struct SceneGrade{
    V gain,lift,rim;
};
inline constexpr std::array<SceneGrade,4> SceneGrades={{
    {{.950f,.989f,1.064f},{.004f,.010f,.023f},{.66f,.83f,.98f}},
    {{1.040f,1.013f,.954f},{.018f,.011f,.005f},{.99f,.89f,.66f}},
    {{1.014f,.980f,1.040f},{.019f,.010f,.024f},{.79f,.82f,.99f}},
    {{1.045f,.987f,.981f},{.021f,.010f,.025f},{.99f,.77f,.62f}}
}};
inline BYTE gradedPremultiplied(BYTE component,BYTE alpha,const std::array<BYTE,256>& curve){
    if(alpha==0)return 0;
    if(alpha==255)return curve[component];
    const unsigned straight=std::min(255u,(unsigned(component)*255u+alpha/2u)/unsigned(alpha));
    return BYTE((unsigned(curve[straight])*alpha+127u)/255u);
}
inline BYTE lightRim(BYTE component,BYTE alpha,BYTE light,unsigned weight){
    const auto lit=(unsigned(light)*alpha+127u)/255u;
    return BYTE((unsigned(component)*(255u-weight)+lit*weight+127u)/255u);
}
struct Atlas{
    UINT width=0,height=0;
    std::vector<BYTE> pixels;
    std::vector<D2D1_RECT_F> cells,inkBounds;
    ComPtr<ID2D1Bitmap> bitmap;
    ComPtr<ID2D1Bitmap> gradedBitmap;
    ComPtr<ID3D11ShaderResourceView> worldTexture;
    int gradedFor=0;
    unsigned resourceId=0;
    bool character=false;
};
inline const char* shading=R"SHADER(
cbuffer Globals : register(b0) {
    row_major float4x4 vp;
    row_major float4x4 inverseVP;
    row_major float4x4 shadowVP;
    float4 eyeTime;
    float4 sunMode;
    float4 ctl;
    float4 coastWeather;
    float4 gradeGain;
    float4 gradeLift;
    float4 shipServices;
    float4 dawnPumpService;
    float4 archiveMastService;
    float4 watchDeck;
    float4 beaconService;
    float4 vaultSignal;
    float4 letterSignal;
    float4 deckEmitter;
    float4 ceilingBays[5];
    float4 hullLightSpace;
    float4 materialResponse;
    float4 saltLamps[3];
    float4 shoreRecorders;
    float4 hospitalService;
    float4 wardSight;
    float4 archiveOriginals;
    float4 archiveKeySpace;
    float4 recallSignal;
    float4 arrivalService;
};
// Only foreground crew receive this ray test. Keep it independent of
// scene shadows, the player cel, and the HUD.
cbuffer CrewSight : register(b2) {
    float4 sightFootRise;
    float4 sightLens;
    float4 sightUV;
    float4 sightFit;
    float4 sightCoat;
};
// The central slit and the boot silhouette stay fixed. Match the free
// region in appendWorldCel for the visibility cut and projected silhouette.
float2 coatAt(float x,float y,float4 tails){
    const float edge=smoothstep(.073,.171,abs(x));
    const float cloth=smoothstep(.145,.218,y)*(1.-smoothstep(.258,.379,y));
    return (x<0.?tails.xy:tails.zw)*(edge*cloth);
}
Texture2D sightInk : register(t12);
SamplerState sightFilter : register(s2);
float sightAlpha(float2 st){
    if(any(st<0.)||any(st>1.))return 0.;
    return sightInk.SampleLevel(sightFilter,sightUV.xy+st*sightUV.zw,0).a;
}
float crewRayCoverage(float3 sightSample){
    float3 ray=sightSample-sightLens.xyz;
    float3 player=sightFootRise.xyz-sightLens.xyz;
    float rayDot=dot(player.xz,ray.xz);
    if(rayDot<=.0001 || sightFootRise.w<=.01)return 0.;
    // Project the fragment onto the actual upright player cel, including
    // asymmetric boot registration and left/right atlas orientation.
    float playerDist2=dot(player.xz,player.xz);
    if(rayDot>=playerDist2)return 0.;
    float t=playerDist2/rayDot;
    float inFront=smoothstep(.05,.62,(t-1.)*length(ray.xz));
    if(inFront<=0.)return 0.;
    float3 rayOffset=(ray*t-player)/sightFootRise.w;
    float lateral=dot(rayOffset.xz,sightFit.xy);
    if(dot(sightCoat,sightCoat)>.00000001){
        const float2 drift=coatAt(-lateral,rayOffset.y,sightCoat);
        const float depthScale=drift.y*sightFootRise.w/max(.01,length(player.xz));
        lateral=lateral*(1.-depthScale)+drift.x;
        rayOffset.y-=depthScale*ray.y*t/sightFootRise.w;
    }
    float2 st=float2(sightFit.z+lateral*sightFit.w,1.-rayOffset.y);
    // Outside the lateral fade or below the body fade, all five taps contribute zero.
    [branch] if(abs(lateral)>=.206 || rayOffset.y<=.135 || st.y<-.015)return 0.;
    float2 sx=float2(.008*sightFit.w,0.);
    float2 sy=float2(0.,.008);
    float core=sightAlpha(st);
    float rim=max(max(sightAlpha(st-sx),sightAlpha(st+sx)),
                  max(sightAlpha(st-sy),sightAlpha(st+sy)));
    float cut=max(smoothstep(.05,.88,core),.81*smoothstep(.10,.92,rim));
    // A nearer hem must still hide the boots. Revealing the full
    // silhouette down to the soles puts the player on top of the skirt.
    // Use height in the registered, animated cel, not a screen-space band.
    float revealBody=smoothstep(.135,.205,rayOffset.y);
    return inFront*cut*revealBody*(1.-smoothstep(.178,.206,abs(lateral)));
}
Texture2D sh : register(t0);
Texture2D sceneColor : register(t1);
Texture2D characterCel : register(t2);
Texture2D playerOccluder : register(t3);
Texture2D crewMask0 : register(t4);
Texture2D crewMask1 : register(t5);
Texture2D crewMask2 : register(t6);
Texture2D crewMask3 : register(t7);
Texture2D crewMask4 : register(t8);
Texture2D crewMask5 : register(t9);
Texture2D crewMask6 : register(t10);
Texture2D crewMask7 : register(t11);
SamplerComparisonState shsam : register(s0);
SamplerState linearSampler : register(s1);
struct Vertex { float3 p : POSITION; float3 n : NORMAL; float3 c : COLOR; float2 tag : TEXCOORD0; float2 uv : TEXCOORD1; };
struct Pixel {
    float4 screen : SV_POSITION;
    float3 world : TEXCOORD0;
    float3 normal : NORMAL;
    float3 color : COLOR;
    nointerpolation float material : TEXCOORD1;
    float4 depth : TEXCOORD2;
    float2 uv : TEXCOORD3;
};
float3 wind(Vertex v){
    if(v.tag.x==110){
        const float theta=.75*sin(eyeTime.w*1.25);
        const float2 off=v.p.xz-archiveKeySpace.xy;
        v.p.xz=archiveKeySpace.xy+float2(off.x*cos(theta)-off.y*sin(theta),off.x*sin(theta)+off.y*cos(theta));
        v.p.y+=.10*sin(eyeTime.w*2.6);
    }
    if(v.tag.x==36||v.tag.x==37){
        const float plateContact=v.tag.x==36?vaultSignal.x:vaultSignal.y;
        v.p.y-=v.uv.x*saturate(plateContact);
    }
    if(v.tag.x==38&&v.uv.x!=0.)
        v.p.x+=v.uv.x*smoothstep(.09,.95,vaultSignal.z);
    if(v.tag.x==39||v.tag.x==40){
        const float turn=(v.tag.x==39?1.95:-1.95)*(1-smoothstep(0,1,vaultSignal.z));
        const float2 delta=v.p.xy-v.uv;
        const float s=sin(turn),c=cos(turn);
        v.p.xy=v.uv+float2(c*delta.x-s*delta.y,s*delta.x+c*delta.y);
    }
    float strength=v.tag.y;
    if(strength!=0){
        float wave=sin(v.p.x*.255 + v.p.z*.061 - eyeTime.w*2.2);
        float drift=strength<0?-.02*strength:.265*strength;
        v.p.x+=wave*drift;
        v.p.z+=cos(v.p.x*.135+v.p.z*.091-eyeTime.w*1.65)*drift*.51;
    }
    if(v.tag.x==5||v.tag.x==8){
        float dist=length(v.p-eyeTime.xyz);
        float thickness=(v.tag.x==8?.0286:.022)*rsqrt(max(1,dist*.071));
        v.p+=v.n*thickness;
    }
    if(v.tag.x==64){
        const float drop=v.uv.y;
        const float phase=eyeTime.w*2.35+v.p.z*.49-3.67*drop;
        v.p.x+=drop*drop*(.106*sin(phase)+.042*sin(phase*1.61+v.uv.x*3.14));
        v.p.z+=drop*.044*sin(phase*.78);
    }
    if(v.tag.x==60||v.tag.x==61){
        const float drift=sin(eyeTime.w*1.73+v.uv.y)*.034+sin(eyeTime.w*2.49-v.uv.y*.61)*.014;
        v.p.xz+=float2(drift,.52*drift)*v.uv.x;
    }
    return v.p;
}
Pixel meshVS(Vertex v){
    Pixel r;
    r.world=wind(v);
    if(v.tag.x==22||v.tag.x==23)r.world.x+=v.uv.y*shipServices.w*1.58;
    r.screen=mul(float4(r.world,1),vp);
    r.normal=v.n; r.color=v.c; r.material=v.tag.x;r.uv=v.uv;
    r.depth=mul(float4(r.world,1),shadowVP);
    return r;
}
// Finite lamp runs. Both actors and floor reflections sample the same
// geometry. Feather intersections in metres instead of switching by room ID.
float2 hullRails(float worldZ){
    const float z=worldZ-hullLightSpace.y;
    float width=1.28;
    float light=0.;
    [unroll] for(int k=0;k<5;k++){
        const float4 room=ceilingBays[k];
        const float boundary=min(z-room.x,room.y-z);
        const float blend=smoothstep(-.78,.78,boundary);
        width+=(room.w-1.28)*blend;
        const float phase=frac((z-room.x)*room.z);
        const float joint=min(phase,1.-phase)/room.z;
        const float local=smoothstep(.04,hullLightSpace.z+.59,joint);
        // End caps continue to cast light a short distance beyond the room.
        const float endFade=smoothstep(-1.22,.60,boundary);
        light=max(light,endFade*lerp(.18,1.,local));
    }
    return float2(width,light);
}
// Only the nearest lamp can reach a surface. Their Z spacing exceeds
// twice the 3.12 m light radius. Cull the full strip before any vector work.
float3 saltLanternBounce(float3 position,float3 surface,float3 base,float fabric){
    if(saltLamps[0].w<.5 || position.z< -49.2 || position.z> -28.5)return float3(0.,0.,0.);
    const float4 lamp=position.z<.5*(saltLamps[0].z+saltLamps[1].z)?saltLamps[0]:
        (position.z<.5*(saltLamps[1].z+saltLamps[2].z)?saltLamps[1]:saltLamps[2]);
    const float3 ray=lamp.xyz-position;
    const float d2=dot(ray,ray);
    if(d2>=9.7344)return float3(0.,0.,0.);
    // Project from the near side of the luminous drum to the octagonal
    // lips in shoreLandingArt. A finite band of glass clears each edge
    // gradually. Both the terrain and the painted figure use this same ray.
    const float2 horizontalRay=abs(ray.xz);
    const float octRadius=max(max(horizontalRay.x,horizontalRay.y),
                              .70710678*(horizontalRay.x+horizontalRay.y));
    const float glassRadius=.169*.92387953;
    const float reach=max(.0,octRadius-glassRadius);
    const float penumbra=.004+.105*reach;
    const float sillClearance=.155*reach-ray.y*(.225*.92387953-glassRadius);
    const float hoodClearance=.148*reach+ray.y*(.276*.92387953-glassRadius);
    const float aperture=smoothstep(-penumbra,penumbra,min(sillClearance,hoodClearance));

    // Rotate into the four staves at 22.5 degrees, then fold opposite pairs.
    // Project the offset onto their radius. The occluded fraction decreases
    // as the extended source becomes visible around the 0.030-wide staves.
    const float2 axis=float2(.92387953,.38268343);
    const float railOffset=min(abs(dot(ray.xz,axis)),abs(dot(ray.xz,float2(-axis.y,axis.x))));
    const float railScale=.222*rsqrt(max(.222*.222,dot(ray.xz,ray.xz)));
    const float spread=.010+.046*(1.-railScale);
    const float railShade=(1.-smoothstep(.0,.015+spread,railOffset*railScale))*
                          (.015/(.015+spread));
    const float visibility=aperture*(1.-railShade);
    const float3 incoming=ray*rsqrt(max(d2,.04));
    const float cutoff=1.-smoothstep(1.28,9.7344,d2);
    const float down=smoothstep(-.54,.34,incoming.y);
    const float cosine=saturate(dot(surface,incoming));
    const float grazed=lerp(.16+.84*cosine,.24+.76*cosine,fabric);
    const float distanceGain=2.3/(1.+1.58*d2);
    const float energy=cutoff*distanceGain*grazed*(.32+.68*down)*visibility;
    const float3 warmth=float3(.32,.165,.051);
    const float3 reflected=warmth*(.25+.75*saturate(base))*energy;
    const float3 spill=reflected*saturate(1.20-base)*lerp(1.,.83,fabric);
    return min(spill,max(0.,1.-base)*.82);
}
float railDistance(float3 world,float halfSpan){
    return abs(abs(world.x-hullLightSpace.x)-halfSpan);
}
float3 deckTint(){
    return deckEmitter.w<0.?float3(.18,.68,.84):float3(1.,.565,.135);
}
float4 characterCelPS(Pixel i):SV_TARGET {
    if(i.material==91){
        const float3 handTint=lerp(float3(.88,.93,1.04),float3(1.04,1.015,.97),saturate(sunMode.w));
        return float4(i.color*handTint,1.);
    }
    if(i.material==67){
        const float3 barkNormal=normalize(i.normal);
        const float sunlit=saturate(.43+.39*dot(barkNormal,sunMode.xyz)+.18*barkNormal.y);
        const float grainPhase=18.84956*i.uv.x+1.7*sin(i.uv.y*8.+i.color.y*5.);
        const float grooves=smoothstep(.30,.88,sin(grainPhase)+.33*sin(2.*grainPhase));
        const float vein=sin(37.6991*i.uv.x+3.*sin(11.*i.uv.y+3.2*i.color.y));
        const float streak=smoothstep(.38,.83,vein)*smoothstep(-.4,.65,cos(15.*i.uv.y+grainPhase));
        const float barkGrain=1.015-.145*grooves+.03*i.color.y+.114*streak;
        const float3 umber=lerp(float3(.234,.201,.227),float3(.397,.338,.296),smoothstep(.06,.51,sunlit));
        const float3 bark=lerp(umber,float3(.723,.591,.422),smoothstep(.56,.90,sunlit));
        const float mist=1-exp(-length(i.world-eyeTime.xyz)*.0044);
        return float4(lerp(bark*barkGrain,float3(.83,.90,.91),mist*.83),i.color.x);
    }
    float4 ink=characterCel.Sample(linearSampler,i.uv);
    // Limit the prefilter to the painted cast. Keep samples premultiplied
    // until reconstruction so transparent hairlines do not acquire a white rim.
    if(i.material==92){
        const float2 footprintX=clamp(ddx(i.uv)*.285,-.00155,.00155);
        const float2 footprintY=clamp(ddy(i.uv)*.285,-.00155,.00155);
        const float2 diagA=footprintX+footprintY,diagB=footprintX-footprintY;
        const float4 gathered=characterCel.SampleLevel(linearSampler,i.uv+diagA,0)+
                              characterCel.SampleLevel(linearSampler,i.uv-diagA,0)+
                              characterCel.SampleLevel(linearSampler,i.uv+diagB,0)+
                              characterCel.SampleLevel(linearSampler,i.uv-diagB,0);
        ink=lerp(ink,gathered*.25,smoothstep(.00024,.00152,length(footprintX)+length(footprintY))*.83);
    }
    if(i.material==25 || i.material==66){
        // Integrate the original premultiplied leaf ink over the pixel.
        // Limit the footprint to protect the other cells in the same atlas.
        const float2 dx=ddx(i.uv);
        const float2 dy=ddy(i.uv);
        const float2 guard=float2(.0022,.0022);
        const float2 da=clamp(.265*(dx+dy),-guard,guard);
        const float2 db=clamp(.265*(dx-dy),-guard,guard);
        const float4 filtered=(characterCel.SampleLevel(linearSampler,i.uv+da,0)+
                               characterCel.SampleLevel(linearSampler,i.uv-da,0)+
                               characterCel.SampleLevel(linearSampler,i.uv+db,0)+
                               characterCel.SampleLevel(linearSampler,i.uv-db,0))*.25;
        ink=lerp(ink,filtered,saturate((length(dx)+length(dy))*852.));
    }
    clip(ink.a-.30);
    float3 color=ink.rgb/max(.001,ink.a);
    float front=saturate(dot(normalize(i.normal),sunMode.xyz));
    color*=lerp(.87,1.09,front);
    if(i.material==25){
        const float height=i.color.y;
        const float foliage=i.color.z;
        const float skyLight=saturate(.40+.60*dot(normalize(i.normal),sunMode.xyz));
        const float svDistance=length(i.world-eyeTime.xyz);
        const float svUnder=1.-smoothstep(.33,.78,height);
        const float svLeafRamp=.61*skyLight+.39*smoothstep(.36,.59,skyLight);
        const float3 shade=lerp(float3(.63,.734,.84),float3(1.072,1.038,.926),svLeafRamp);
        color*=lerp(float3(1.,1.,1.),float3(.73,.795,.888),svUnder*foliage);
        color=lerp(color,color*float3(.782,.881,.956),smoothstep(29.,80.,svDistance)*.57);
        color*=lerp(float3(.84,.85,.83),shade,foliage);
        color*=.74+.26*smoothstep(.0,.16,height);
        const float mist=1-exp(-length(i.world-eyeTime.xyz)*.0044);
        color=lerp(color,float3(.83,.90,.91),mist*.83);
    }
    if(i.material==66){
        // Broad lobes survive at distance. Fade the small scallops as they
        // shrink below a pixel, then let MSAA cover the outside contour.
        const float2 leaf=i.color.yz;
        const float detail=1.-smoothstep(.028,.106,length(fwidth(leaf)));
        const float wave=.064*sin(12.6*leaf.x+5.7*leaf.y)+.034*cos(21.*leaf.y-6.*leaf.x);
        const float fringe=.021*sin(42.*leaf.x+17.*leaf.y)*cos(33.*leaf.y-9.*leaf.x);
        const float density=saturate(dot(color,float3(.17,.74,.09))*1.27);
        const float rim=.75+wave+.127*density+detail*fringe;
        const float boundary=rim-length(leaf*float2(1.,1.04));
        const float feather=clamp(.65*fwidth(boundary),.003,.074);
        const float mask=smoothstep(-feather,feather,boundary);
        clip(mask-.32);
        ink.a*=mask;
        const float sunlit=saturate(.52+.48*dot(normalize(i.normal),sunMode.xyz));
        const float ambient=.74+.22*smoothstep(-.83,.65,leaf.y);
        color*=lerp(float3(.72,.84,.93),float3(1.16,1.12,.95),sunlit)*ambient;
        const float mist=1-exp(-length(i.world-eyeTime.xyz)*.0044);
        color=lerp(color,float3(.83,.90,.91),mist*.83);
    }
    if(i.material==28){
        const float distanceToEye=length(i.world-eyeTime.xyz);
        const float haze=1-exp(-distanceToEye*.00539);
        color*=lerp(float3(.68,.73,.77),float3(1,1,1),smoothstep(.01,.23,i.color.y));
        color=lerp(color,float3(.910,.941,.973),saturate(haze*.89));
    }
    if(i.material==92){
        // Local coordinates are measured from the registered foot, independent
        // of the atlas crop, its mirror flag and the walk cycle.
        const float actorY=saturate(i.color.z);
        const float coat=smoothstep(.14,.36,actorY)*(1.-smoothstep(.42,.61,actorY));
        const float shoulders=smoothstep(.56,.70,actorY)*(1.-smoothstep(.72,.82,actorY));
        const float head=smoothstep(.76,.82,actorY);
        const float span=.112+.060*coat+.042*shoulders-.023*head;
        const float lateral=clamp(i.color.y/span,-1.,1.);
        const float3 viewN=normalize(i.normal);
        const float3 sideN=float3(-viewN.z,0.,viewN.x);
        const float arch=sqrt(saturate(1.-lateral*lateral));
        const float3 formN=normalize(viewN*(.42+.58*arch)+sideN*lateral*.88+
            float3(0.,.15+.31*shoulders+.37*smoothstep(.89,1.,actorY),0.));
        const float cabin=1.-saturate(sunMode.w);
        const float3 ceiling=normalize(float3(clamp(-i.world.x*.41,-1.,1.),1.18,-.48));
        const float3 keyDir=lerp(sunMode.xyz,ceiling,cabin);
        const float facing=dot(formN,keyDir);
        const float keyBand=.36*smoothstep(-.42,.44,facing)+.64*smoothstep(.075,.24,facing);
        const float3 skyFill=lerp(float3(.84,.876,.966),float3(.685,.783,.91),cabin);
        const float3 keyFill=lerp(float3(1.086,1.045,.987),float3(1.035,1.066,1.09),cabin);
        // Cancel the old flat, camera-dependent gain before relighting the ink.
        color/=lerp(.87,1.09,front);
        const float3 wash=lerp(skyFill,keyFill,keyBand);
        const float lum=dot(color,float3(.2126,.7152,.0722));
        const float facialPaper=head*smoothstep(.39,.81,lum);
        // Material masks are read from the original ink, before the light
        // wash. A pale fold should not turn into skin in the sun.
        const float3 pigment=max(color,float3(0.,0.,0.));
        color*=lerp(wash,float3(1.,1.,1.),facialPaper*.57);
        // Project the actual sky or the two ceiling rails into the actor's
        // local frame. Both lamps contribute when crossing the centreline.
        const float2 silkRails=hullRails(i.world.z);
        const float2 silkOffsets=float2(-silkRails.x,silkRails.x)-(i.world.x-hullLightSpace.x);
        const float2 silkWeights=1./(1.+.42*silkOffsets*silkOffsets);
        const float silkSum=silkWeights.x+silkWeights.y;
        const float silkCentre=dot(silkOffsets,silkWeights)/max(.001,silkSum);
        const float silkPool=saturate(.76*silkSum)*(.54+.46*silkRails.y);
        const float3 silkLamp=normalize(float3(silkCentre,1.42-.45*actorY,-.30));
        const float3 silkSource=lerp(keyDir,silkLamp,cabin);
        const float silkSide=clamp(dot(sideN,silkSource),-1.,1.);
        const float silkPower=lerp(.48+.52*keyBand,.39+.61*silkPool,cabin);
        const float silkPixel=max(abs(ddy(actorY)),abs(ddx(actorY)));
        const float silkResolve=1.-smoothstep(.009,.024,silkPixel);
        const float silkH=smoothstep(.115,.255,actorY)*silkResolve;
        const float silkY=dot(pigment,float3(.2126,.7152,.0722));
        const float2 silkGradient=float2(ddx(silkY),ddy(silkY));
        const float silkEdge=dot(silkGradient,silkGradient);
        const float silkContinuous=1.-smoothstep(.012,.067,silkEdge);
        const float silkSlope=clamp(silkGradient.x*3.0-silkGradient.y*1.25,-.42,.42)*silkContinuous;
        const float silkKey=saturate(.31+.34*arch+.40*dot(formN,silkSource)+silkSlope*silkSide);
        const float silkWarm=smoothstep(.018,.125,pigment.r-pigment.b)*smoothstep(.25,.58,silkY);
        const float silkPale=smoothstep(.45,.79,silkY)*(1.-smoothstep(.075,.24,abs(pigment.b-pigment.r)))*(1.-silkWarm);
        const float silkDark=(1.-smoothstep(.21,.45,silkY))*smoothstep(.018,.108,silkY);
        const float lockX=lateral-.32*silkSide;
        const float lockY=actorY+.039*lockX*lockX+.011*silkSlope-.012*silkSource.y;
        const float lockArc=1.-smoothstep(.005+silkPixel,.021+silkPixel,abs(lockY-.924));
        const float lockCap=smoothstep(.799,.884,actorY)*(1.-smoothstep(.964,1.,actorY));
        const float lockFlow=smoothstep(.51,.78,actorY)*(1.-smoothstep(.81,.91,actorY));
        const float lockSheen=lockCap*lockArc*(.48+.52*silkKey)+.30*lockFlow*silkKey*silkKey;
        const float drapeFold=smoothstep(.57,.94,silkKey)*(.45+.55*silkContinuous);
        const float3 silkTint=lerp(float3(1.,.91,.77),float3(.63,.83,1.),cabin);
        const float3 drapeShift=lerp(float3(-.072,-.053,-.026),.053*silkTint*silkPower,drapeFold);
        const float3 skinShift=lerp(float3(-.022,-.033,-.028),float3(.043,.021,.009)*silkPower,silkKey);
        const float3 lockShift=.115*silkTint*silkDark*lockSheen*silkContinuous*silkPower;
        const float3 silkDelta=lockShift+silkPale*drapeShift+silkWarm*skinShift;
        // The comparison draw keeps the same geometry, alpha, depth and rig.
        // Preserve existing HDR values. Taper only positive additions at white.
        const float3 silkResponse=silkH*(silkDelta+color*(silkKey-.67)*.071*(1.-silkWarm));
        const float3 silkRoom=saturate((1.-color)*4.);
        color+=materialResponse.x*(min(silkResponse,0.)+max(silkResponse,0.)*silkRoom);
        color+=saltLanternBounce(i.world,formN,color,1.);
        const float bootShade=(1.-smoothstep(.006,.158,actorY))*.18;
        color*=1.-bootShade;
        const float edge=saturate(abs(ddx(ink.a))+abs(ddy(ink.a)));
        const float facingEdge=saturate(.26+.74*dot(sideN,keyDir)*lateral);
        const float3 rimTone=lerp(float3(1.,.86,.61),float3(.37,.80,1.),cabin);
        color+=rimTone*(.050*(1.-arch)+.125*edge)*facingEdge*(.82-.44*lum);
        // Two rails, one longitudinal phase. Analytic falloff for both sides
        // avoids flipping a single selected light as a face crosses the aisle.
        if(hullLightSpace.w>.5){
            // Fixed illumination for paired captures only. Same geometry, same alpha.
            const float strip=exp(-.29*abs(abs(i.world.x)-1.28))*(.69+.31*cos(i.world.z*1.63+.34));
            color+=float3(.023,.055,.077)*strip*cabin*(.45+.55*actorY);
        }else if(cabin>.0001){
            const float bay=silkRails.y;
            const float railGain=silkSum;
            const float3 railDir=silkLamp;
            const float acrossKey=dot(railDir,sideN)*lateral;
            const float upKey=saturate(.14+.86*dot(formN,railDir));
            const float crown=smoothstep(.864,.995,actorY);
            const float upper=saturate(.12+.50*shoulders+.60*crown+.18*coat);
            const float incidence=saturate(.36+.79*acrossKey+.29*upKey);
            const float bevel=smoothstep(.57,.98,abs(lateral));
            const float grazing=(.62*bevel+.38*edge)*incidence;
            const float pool=saturate(.76*railGain)*(.54+.46*bay);
            const float faceGuard=1.-.83*facialPaper;
            const float floorReturn=(1.-smoothstep(.04,.42,actorY))*smoothstep(.008,.064,actorY);
            const float fill=.15+.49*upKey+.44*upper;
            const float3 railTone=float3(.38,.86,1.);
            // Preserve the ink in dark seams, keep the painted facial values,
            // and give the glancing shoulder a narrower reflected highlight.
            const float reflective=.46+.54*smoothstep(.05,.53,lum);
            const float shade=(1.-pool)*(.072+.036*coat)*(1.-.55*keyBand);
            const float3 keyLight=float3(.035,.095,.128)*fill;
            const float3 hairLight=railTone*(.13+.135*upper)*grazing*reflective;
            const float3 deckReturn=float3(.011,.051,.068)*floorReturn;
            const float3 ambient=float3(.008,.018,.026)*(.54+.46*actorY);
            const float3 reflected=ambient+pool*(keyLight+hairLight+deckReturn);
            color+=cabin*faceGuard*(reflected*(1.-.56*saturate(color))-shade*color);
        }
        color+=float3(.056,.034,.014)*cabin*saturate(shipServices.x)*smoothstep(1.8,6.8,abs(i.world.x));
        if(abs(deckEmitter.w)>.001){
            const float3 rel=i.world-deckEmitter.xyz;
            const float radial=length(rel.xz);
            const float reach=(1.-smoothstep(1.10,2.68,radial))*(1.-smoothstep(.92,1.92,rel.y));
            const float wrap=exp(-1.24*max(0.,rel.y))*(.42+.58*smoothstep(.08,.95,radial));
            const float bounce=abs(deckEmitter.w)*reach*wrap*(.55+.60*lum+.55*edge);
            color+=deckTint()*bounce*.39;
        }
    }
    if(i.material==0&&sunMode.w<1.){
        const float roomLight=1.-saturate(sunMode.w);
        const float2 rails=hullRails(i.world.z);
        const float overhead=exp(-.17*railDistance(i.world,rails.x));
        const float spillBand=hullLightSpace.w>.5?.55+.45*cos(i.world.z*1.63+.34):.54+.46*rails.y;
        const float3 crewCool=float3(.039,.092,.119)*overhead*(.60+.40*spillBand);
        const float3 crewGold=float3(.073,.046,.021)*saturate(shipServices.x)*smoothstep(1.8,6.8,abs(i.world.x));
        const float edgeGain=saturate(abs(ddx(ink.a))+abs(ddy(ink.a)));
        color=lerp(color,color*float3(1.03,1.06,1.10)+crewCool+crewGold+
                    float3(.16,.27,.31)*edgeGain*overhead,roomLight);
    }
    float celAlpha=i.color.x;
    if(i.material==92 && celAlpha>1.5){
        celAlpha=(celAlpha-2.)*(1.-.975*crewRayCoverage(i.world));
    }
    return float4(color,ink.a*celAlpha);
}
float4 shadowVS(Vertex v):SV_POSITION {
    if(v.tag.x==2||v.tag.x==5||v.tag.x==8||v.tag.x==16||v.tag.x==22||v.tag.x==23)return float4(0,0,-1,1);
    return mul(float4(wind(v),1),shadowVP);
}
float hash(float2 p){
    p=frac(p*float2(.1031,.11369));
    p+=dot(p,p.yx+19.19);
    return frac((p.x+p.y)*p.x*4.117);
}
float cloudNoise(float2 uv){
    float2 cell=floor(uv),f=frac(uv);
    float2 v=f*f*(3-2*f);
    return lerp(lerp(hash(cell),hash(cell+float2(1,0)),v.x),lerp(hash(cell+float2(0,1)),hash(cell+1),v.x),v.y);
}
float fbm(float2 coord){
    return .53*cloudNoise(coord)+.27*cloudNoise(coord*2.13+9.1)+.13*cloudNoise(coord*4.37+11.6)+.07*cloudNoise(coord*9.22+37.4);
}
float3 flightSky(float3 d){
    float3 night=lerp(float3(.068,.118,.182),float3(.032,.056,.121),saturate(d.y*.7+.15));
    float2 uv=float2(atan2(d.x,d.z),asin(d.y));
    float lane=fbm(uv*float2(1.3,5)+7)*exp(-abs(d.y+.13-d.x*.34)*2.8);
    night+=float3(.075,.141,.172)*lane;
    float2 stars=uv*float2(184,161);
    float random=hash(floor(stars)+12);
    float star=(1-smoothstep(.015,.17+random*.08,length(frac(stars)-.5)))*step(.955,random);
    return night+star*float3(.79,.91,.95);
}
float3 sky(float3 d,bool clouds){
    const float3 sun=normalize(sunMode.xyz);
    float sunAmount=saturate(dot(sun,d));
    if(sunMode.w<=0)return flightSky(d);
    if(sunMode.w>1.5){
        const float vertical=saturate(d.y*.67+.33);
        float3 coast=lerp(float3(.259,.217,.353),float3(.081,.119,.248),vertical);
        coast+=float3(.31,.114,.095)*pow(saturate(dot(normalize(float3(-.58,.12,.71)),d)),4.6);
        if(sunMode.w<2.5){
            const float band=exp(-abs(d.y-.022)*7.8);
            coast+=band*float3(.146,.118,.175);
            if(clouds&&d.y>-.13){
                const float2 span=float2(atan2(d.x,d.z)*3.6,d.y*21.5);
                const float cloud=cloudNoise(span+float2(eyeTime.w*.019,6.3));
                const float streak=smoothstep(.52,.78,cloud)*exp(-abs(d.y-.11)*3.8);
                coast=lerp(coast,float3(.61,.47,.66),streak*.37);
            }
        }
        return coast;
    }
    const float3 horizon=float3(.991,.913,.787),middle=float3(.648,.832,.932),zenith=float3(.249,.554,.815);
    float upper=smoothstep(.035,.66,d.y);
    float3 atmosphere=lerp(lerp(horizon,middle,smoothstep(-.085,.19,d.y)),zenith,upper);
    atmosphere+=float3(.095,.062,.022)*pow(sunAmount,26);
    // Both cloud masks vanish outside this elevation band.
    [branch] if(clouds && d.y > -.024 && d.y < .83){
        // Project onto a curved sky, avoiding the azimuth seam at +/- pi.
        // The same wind advects both the broad cloud body and its scalloped edge.
        const float2 windPath=float2(.009,-.0038)*eyeTime.w;
        const float2 air=d.xz*(2.75/(.39+d.y))+windPath+float2(7.31,3.67);
        // Wind shear, shaded bases and sun-facing relief on the cloud deck.
        const float2 flow=float2(cloudNoise(air*1.42+4.6),cloudNoise(air*1.21-3.8))-.5;
        const float2 drifted=air+.39*flow;
        const float deck=cloudNoise(drifted*.87);
        const float billow=cloudNoise(drifted*2.84+float2(5.3,7.6)+.29*deck);
        const float curl=cloudNoise(drifted*6.78+.48*billow);
        const float lace=cloudNoise(drifted*15.91+.55*curl);
        const float vapour=.42*deck+.34*billow+.16*curl+.08*lace;
        const float base=.055+.041*deck+.014*curl;
        const float top=.21+.22*deck+.09*billow;
        const float body=vapour-.15*smoothstep(top-.10,top+.09,d.y);
        const float veil=smoothstep(-.024,.103,d.y)*(1-smoothstep(.4,.66,d.y));
        const float lower=smoothstep(base-.045,base+.08,d.y);
        const float coverage=smoothstep(.367,.557,body-.09*(1-lower))*veil;
        const float2 sunward=drifted*2.84+float2(5.3,7.6)+.29*deck+.23*sun.xz-.17*d.xz;
        const float relief=billow-cloudNoise(sunward);
        const float light=saturate(.22+.44*lower+1.07*relief+.38*(curl-.5)+.14*(lace-.5));
        const float rim=(1-smoothstep(.425,.535,body))*smoothstep(.32,.68,curl);
        const float3 under=lerp(float3(.452,.615,.773),float3(.68,.755,.835),lower);
        const float3 pearl=lerp(float3(.895,.898,.88),float3(.975,.937,.851),sunAmount);
        const float3 cotton=lerp(under,pearl,light)+float3(.067,.055,.033)*rim;
        atmosphere=lerp(atmosphere,cotton,coverage*.94);
        const float high=cloudNoise(air*float2(2.4,3.7)+windPath*.38+.28*flow+12.);
        const float thin=smoothstep(.48,.83,high)*smoothstep(.19,.4,d.y)*(1-smoothstep(.54,.83,d.y));
        atmosphere=lerp(atmosphere,float3(.80,.88,.944),thin*.21*(1-coverage));
    }
    if(clouds&&d.y>-.05){
        atmosphere+=float3(.13,.09,.025)*smoothstep(.9980,.9994,sunAmount);
    }
    return sunMode.w<1?lerp(flightSky(d),atmosphere,sunMode.w):atmosphere;
}
struct Screen {float4 p:SV_POSITION;float2 ndc:TEXCOORD0;};
Screen skyVS(uint id:SV_VertexID){
    float2 xy=id==0?float2(-1,-1):id==1?float2(-1,3):float2(3,-1);
    Screen o;
    o.p=float4(xy,1,1);o.ndc=xy;
    return o;
}
float4 skyPS(Screen i):SV_TARGET{
    float4 p=mul(float4(i.ndc,1,1),inverseVP);
    float3 direction=normalize(p.xyz/p.w-eyeTime.xyz);
    float3 hue=sky(direction,true);
    if(ctl.w>1.5){
        float2 skyUV=float2(atan2(direction.x,direction.z),direction.y);
        float horizon=exp(-abs(direction.y+.09)*8.9);
        float wisps=cloudNoise(skyUV*float2(3.7,15)+float2(8,5));
        hue=lerp(float3(.034,.064,.142),float3(.12,.214,.325),horizon);
        hue+=float3(.128,.094,.182)*smoothstep(.30,.88,wisps)*(.45+horizon*.25);
        float2 cell=skyUV*float2(155,172);
        float id=hash(floor(cell)+33);
        float star=(1-smoothstep(.055,.20,length(frac(cell)-.5)))*step(.951,id);
        hue+=star*lerp(float3(.42,.57,.80),float3(.91,.78,.57),step(.986,id))*(.49+.42*id);
    }else if(sunMode.w>2.5){
        const float sunset=saturate(.5+.48*i.ndc.x);
        const float cloud=cloudNoise(i.ndc*float2(4.0,9.0)+float2(eyeTime.w*.02,1.0));
        hue=lerp(float3(.106,.118,.231),float3(.61,.40,.44),sunset*.72);
        hue+=float3(.13,.13,.21)*smoothstep(.32,.78,cloud);
    }
    if(ctl.w>.5&&ctl.w<1.5&&sunMode.w>.5){
        float2 xy=i.ndc-float2(.065,-.235);
        xy.x+=xy.y*.20;
        float2 ellipse=xy/float2(.46,.68);
        float phi=atan2(ellipse.y,ellipse.x);
        float d=length(ellipse);
        float gap=max(step(.935,frac(phi*6.9+.48)),max(step(1.55,phi)*step(phi,1.76),step(.62,phi)*step(phi,.71)));
        float ring=smoothstep(.955,.964,d)*(1-smoothstep(1.005,1.011,d))*step(.10,phi)*(1-gap);
        hue=lerp(hue,float3(.604,.716,.777),ring*.72);
        float trim=(1-smoothstep(.006,.011,abs(d-.986)))*step(.13,phi)*(1-gap);
        hue=lerp(hue,float3(.98,.952,.784),trim*.80);
    }
    return float4(hue,1);
}
float visibility(float4 depth,float bias){
    if(ctl.x<.5)return 1;
    float3 p=depth.xyz/depth.w;
    float2 uv=p.xy*float2(.5,-.5)+.5;
    if(any(uv<.001)||any(uv>.999)||p.z<0||p.z>1)return 1;
    if(ctl.x>1.5)return sh.SampleCmpLevelZero(shsam,uv,p.z-bias);
    float o=1.25/2048;
    return .25*(sh.SampleCmpLevelZero(shsam,uv+float2(-o,-o),p.z-bias)
        +sh.SampleCmpLevelZero(shsam,uv+float2(o,-o),p.z-bias)
        +sh.SampleCmpLevelZero(shsam,uv+float2(-o,o),p.z-bias)
        +sh.SampleCmpLevelZero(shsam,uv+float2(o,o),p.z-bias));
}
cbuffer ActorContacts : register(b1) {
    float4 contactMarks[24];
    float4 contactStrength[6];
    float4 contactRange;
    float4 contactMeta;
    float4 waterContacts[6];
    // Sole-to-body offset in XZ, standing height, weight. Each contact
    // retains its own foot position even when two feet share a torso.
    float4 actorProjection[24];
    float4 playerCastBase;
    float4 playerCastUV;
    float4 playerCastFit;
    float4 playerCastCoat;
    float4 playerCoatAxes;
    float4 crewBases[8];
    float4 crewCrops[8];
    float4 crewSides[8];
    float4 crewAnchors[8];
    float4 crewDrape[8];
    // xy is the transverse unit direction, z the metric correction and
    // w the short radius. A zero entry preserves the circular footprint.
    float4 soleMetric[24];
    // Local dY/dX,dY/dZ, relative boot elevation, receiver tolerance.
    float4 solePlane[24];
    float4 castPlane[9]; // player then the eight bound crew atlas slots
    float4 contactDeck; // lower world y, rise, ramp aft and fore world z
    float4 contactLane; // world x bounds, slab count, upper slab thickness
    float4 crewSoleTilt[2]; // signed rise per metre across each submitted cel
};
float4 shadeWorldMesh(Pixel i,bool face){
    float3 toward=normalize(eyeTime.xyz-i.world),light=normalize(sunMode.xyz),n=normalize(i.normal);
    float distance=length(i.world-eyeTime.xyz);
    if(i.material==5||i.material==8){
        if(dot(n,toward)>-.03 || (i.material==5&&distance>155))discard;
        return float4(lerp(float3(.138,.113,.200),float3(.65,.707,.779),saturate(distance/175)*.69),1);
    }
    float angle=dot(n,light);
    float shadow=visibility(i.depth,.0012+.0013*(1-saturate(angle)));
    float band=angle<.08?.4:angle<.55?.75:1.0;
    if(i.material==15)band=.54+.43*smoothstep(.10,.96,angle);
    if(i.material==24)band=.67+.31*smoothstep(-.12,.91,angle);
    const float3 silvery=float3(.737,.847,1),sand=float3(.910,.835,.690);
    float3 hemi=lerp(sand,silvery,saturate(n.y*.5+.5));
    float3 coolShadow=float3(.227,.208,.314);
    float3 warm=float3(1,.949,.851);
    float3 lit=i.color*band*lerp(hemi,warm,band*.72)*1.2;
    lit+=i.color*hemi*.6*.16;
    if(band<.5)lit=lerp(lit,i.color*coolShadow+.09,.26);
    lit=lerp(lit,lit*float3(.68,.70,.86),.35*(1-shadow));
    if(i.material==4){
        float rim=pow(saturate(1-abs(dot(n,toward))),4.2);
        lit+=rim*float3(.078,.066,.050);
    }
    if(i.material==6)lit=i.color;
    if(i.material==68){
        const float2 fibreUV=float2(i.uv.x*3.2,i.uv.y*4.3);
        const float fibreBand=1.-smoothstep(.15,.69,length(fwidth(fibreUV)));
        const float channel=cloudNoise(fibreUV+float2(.31*sin(i.uv.y*11.),0.));
        const float ridges=sin(6.28*fibreUV.x+2.6*channel+1.4*sin(fibreUV.y));
        const float warmSide=saturate(.37+.36*angle+.20*n.y+.12*shadow);
        const float3 rootColor=i.color*lerp(float3(.80,.81,.91),float3(1.31,1.20,.99),warmSide);
        lit=rootColor*(.91+.15*channel+.10*fibreBand*ridges);
        lit+=float3(.11,.087,.049)*fibreBand*smoothstep(.62,.96,ridges)*warmSide;
    }
    if(i.material==69){
        const float gloss=pow(saturate(abs(dot(n,normalize(sunMode.xyz+toward)))),17.);
        const float brassEdge=pow(1.-saturate(abs(dot(n,toward))),2.);
        lit=i.color*(.65+.27*abs(angle)+.18*shadow)+float3(.38,.29,.17)*(gloss+.45*brassEdge);
    }
    if(i.material==60||i.material==61){
        // Transmitted sunlight keeps the far side of a folded leaf readable.
        const float leafLight=.62+.22*abs(angle)+.16*shadow;
        const float3 leafTone=lerp(float3(.51,.67,.62),float3(1.15,1.08,.88),sqrt(saturate(i.uv.x)));
        const float3 bloomTint=lerp(float3(.84,.87,.98),float3(1.18,1.12,.96),saturate(.5+.5*angle));
        lit=i.color*(i.material==61?bloomTint:leafTone)*leafLight;
        if(i.material==61)lit+=float3(.089,.063,.018)*pow(1.-saturate(abs(dot(n,toward))),2.);
    }
    if(i.material==7){
        const float3 peach=float3(.851,.659,.565);
        lit=band<.50?peach:band<.8?lerp(i.color,peach,.37):i.color*warm;
    }
    if(i.material==9)lit=i.color;
    if(i.material==10){
        const float2 q=i.world.xz;
        const float start=q.y< -10?-29:q.y< -5?-10:q.y<14?-5:q.y<20?14:20;
        const float row=(q.y-start)/1.37;
        const float column=q.x*.41+fmod(floor(row+128),2)*.46;
        const float2 panel=frac(float2(column,row));
        const float2 edge=min(panel,1-panel);
        // Keep the full seam footprint where adjacent rows are staggered.
        // Only cross-fade to the spatial mean when the continuous grid itself
        // is no longer resolved, regardless of the row offset discontinuity.
        const float2 filter=max(fwidth(float2(column,row)),float2(.002,.002));
        const float2 panelFootprint=fwidth(q*float2(.41,1./1.37));
        const float unresolved=smoothstep(.5,1.,panelFootprint.x);
        const float jointMask=1-smoothstep(.007,.022+filter.x,edge.x);
        const float joint=lerp(jointMask,.029,unresolved);
        const float bevel=lerp((1-smoothstep(.012,.041+filter.x,panel.x))*(1-jointMask),.012,unresolved);
        const float backLip=(1-smoothstep(.018,.057+filter.y,panel.y))*(1-smoothstep(.08,.29,filter.y));
        const float tone=hash(float2(floor(column),floor(row))+start*.19);
        const float cloud=cloudNoise(q*float2(.67,.36));
        const float brushed=cloudNoise(q*float2(5.6,1.4)+4.2);
        const float fine=1-smoothstep(.08,.30,filter.y);
        const float wear=smoothstep(.50,.82,cloud)*(.58+.42*brushed);
        lit*=.86+.21*tone+.13*cloud+.043*fine*(brushed-.45);
        lit=lerp(lit,lit*.50,joint*.39);
        lit+=bevel*float3(.106,.129,.16)+backLip*float3(.046,.080,.098);
        lit=lerp(lit,lit+float3(.078,.065,.061),wear*.50);
        const float2 boltDistance=min(abs(panel-.13),abs(panel-.87));
        const float head=1-smoothstep(.021,.048+max(filter.x,filter.y),length(boltDistance*float2(1,1.55)));
        lit=lerp(lit,lit*.65+float3(.033,.043,.05),head*fine*.65);
        const float mid=1-smoothstep(.41,.89,abs(q.x));
        lit+=mid*float3(.018,.041,.048)*(.24+.76*cloud);
    }
    if(i.material==11){
        float2 q=i.world.xz;
        float paint=.53*cloudNoise(q*.15)+.34*cloudNoise(q*float2(.51,.24))+.13*cloudNoise(q*1.73);
        float grain=cloudNoise(q*float2(2.3,1.35));
        float contour=q.y*.53+.64*cos(q.x*.17)+paint*.74;
        float seam=1-smoothstep(.03,.26,abs(sin(contour*3.14159)));
        const float lowland=1-smoothstep(1.1,2.6,i.world.y);
        lit=i.color*(.78+.30*paint)+float3(.077,.075,.16)*lowland;
        lit+=float3(.24,.13,.26)*smoothstep(.56,.84,paint)*.38;
        lit+=float3(.19,.19,.26)*smoothstep(.65,.91,grain)*.14;
        lit*=1-.067*seam;
    }
    if(i.material==13){
        const float2 q=i.world.xz;
        const float tile=1-smoothstep(.03,.09,abs(frac(q.y*.80)-.09));
        const float worn=cloudNoise(q*.74);
        lit=i.color*(.81+.17*worn)*(1-.20*tile)+float3(.025,.037,.056);
    }
    if(i.material==14){
        const float2 q=i.world.xz;
        const float row=floor(q.y*.45);
        const float2 grid=frac(float2(q.x*.43+row*.5,q.y*.45));
        const float2 edge=min(grid,1-grid);
        const float grout=1-smoothstep(.006,.021,min(edge.x,edge.y));
        const float mottling=cloudNoise(q*float2(.84,.67));
        const float fissure=1-smoothstep(.015,.062,abs(sin(q.x*.48-q.y*.79+mottling*.87)));
        lit=i.color*(.62+.28*mottling)*(1-.27*grout)+float3(.14,.089,.18)*fissure*.25;
        lit+=float3(.27,.17,.07)*(1-smoothstep(.04,.09,abs(abs(q.x)-4.2)))*(.66+.34*sin(q.y-eyeTime.w*1.7));
        const float ring=length(q-float2(0,73));
        if(ring<16)lit+=float3(.33,.19,.076)*(1-smoothstep(.03,.12,abs(ring-12)));
        // An inset carriage plate shares the paving and its exact depth.
        // Match the extent and striped sill of the platform in transit.
        const float2 seat126=q-float2(0,-24);
        const float2 lip126=abs(seat126)-float2(1.79,1.57);
        const float edge126=max(lip126.x,lip126.y);
        const float aa126=clamp(.87*length(fwidth(seat126)),.010,.19);
        [branch] if(edge126<.20){
            const float frame126=1.-smoothstep(.018,.018+aa126,abs(edge126+.086));
            const float splice126=1.-smoothstep(.006,.006+aa126,abs(seat126.x));
            const float stop126=1.-smoothstep(.064,.064+aa126,abs(seat126.y+1.42));
            const float marks126=1.-smoothstep(.18,.18+aa126*1.8,abs(frac((seat126.x-.62*seat126.y)*2.94)-.5));
            float3 floor126=lerp(float3(.155,.212,.267),float3(.262,.319,.359),mottling);
            floor126*=1.-.51*splice126;
            floor126=lerp(floor126,float3(.78,.54,.28),max(frame126,stop126*marks126));
            floor126*=1.-.30*(1.-smoothstep(.005,.04+aa126,abs(edge126)));
            lit=lerp(lit,floor126,1.-smoothstep(0.,aa126,edge126));
        }
        // Spill from the archive windows is fixed to the paving, not the lens.
        // Keep the outer filing lanes tonally quiet beside the ivory mail desk.
        if(q.y>71.0&&q.y<98.0&&abs(q.x)<21.0){
            const float blend118=smoothstep(71.,80.,q.y)*(1.-smoothstep(93.5,98.,q.y))*
                (1.-smoothstep(16.,21.,abs(q.x)));
            const float2 desk118=q-float2(4.75,84.10);
            const float lamp118=exp(-dot(desk118*float2(.33,.47),desk118*float2(.33,.47)));
            const float2 tree118=(q-float2(10.5,84.7))*float2(.39,.72);
            const float shade118=exp(-dot(tree118,tree118));
            const float2 stripe118=float2(q.x+.30*(q.y-94.),q.y-94.);
            const float2 seam118=abs(frac(stripe118*float2(.31847,.36)+.5)-.5);
            const float lights118=smoothstep(.025,.135,seam118.x)*
                smoothstep(.010,.09,seam118.y)*smoothstep(76.,93.,q.y);
            const float2 path118=abs(desk118*float2(.43,.63));
            const float margin118=abs(max(path118.x,path118.y)-1.);
            const float inlay118=1.-smoothstep(.006,.023+fwidth(margin118),margin118);
            const float beam118=exp(-abs(stripe118.x-4.24)*.69)*smoothstep(79.,94.,q.y);
            float3 stone118=i.color*float3(.61,.675,.798)*(.83+.27*mottling)*(1.-.14*grout);
            stone118+=float3(.105,.14,.175)*lights118+float3(.14,.095,.068)*beam118;
            stone118+=float3(.20,.126,.052)*lamp118+float3(.17,.095,.038)*inlay118;
            stone118*=1.-shade118*.33;
            lit=lerp(lit,stone118,blend118);
        }
    }
    if(i.material==15){
        const float2 q=i.world.xz;
        const float patch=cloudNoise(q*.132+float2(19.0,1.4));
        const float tuft=cloudNoise(q*float2(.78,.62)+float2(3.4,-9.7));
        const float footprint=max(fwidth(q.x),fwidth(q.y));
        const float nearDetail=(1-smoothstep(.042,.22,footprint))*(1-smoothstep(28,66,distance));
        const float path=saturate(i.uv.x);
        const float bare=max(path,saturate(i.uv.y)*.87);
        const float slope=smoothstep(.10,.47,1-abs(n.y));
        const float layer=i.world.y*1.38+q.x*.21-q.y*.105+(patch-.51)*1.08+(tuft-.54)*.31;
        const float bed=sin(layer);
        const float joint=sin(q.x*.52+q.y*.16+i.world.y*.097+patch*.46);
        const float brokenRock=(1-smoothstep(.06,.46,abs(bed)))*smoothstep(.16,.64,tuft+.16*patch);
        const float seams=1-smoothstep(.055,.22,abs(joint));
        const float shore=1-smoothstep(1.3,3.55,i.world.y);

        lit*=.84+.19*patch+.10*tuft;
        const float3 meadow=lerp(float3(.68,.86,.75),float3(1.08,1.06,.86),tuft);
        lit=lerp(lit,lit*meadow,smoothstep(.23,.82,patch)*.44*(1-bare));
        const float3 mineral=lit*float3(.92,.97,1.065)+float3(.136,.121,.108);
        lit=lerp(lit,mineral,slope*(.19+.64*brokenRock));
        lit*=1-slope*seams*(.064+.10*tuft);
        lit+=float3(.071,.058,.044)*slope*smoothstep(.66,.97,bed)*(.45+.55*patch);
        const float3 compacted=lit*float3(1.07,.94,.83)+float3(.092,.054,.027)*(.42+.59*tuft);
        lit=lerp(lit,compacted,bare*(.54+.19*patch));
        // Vary meadow colour on a hill scale, then cut sharper, interlocking
        // bands of colour across it. Rock, beach and the footpath stay distinct.
        const float heath=(1-bare)*(1-shore)*(1-.87*slope);
        const float swale=cloudNoise(q*float2(.072,.099)+float2(3.37,11.9)+patch*.54);
        const float headland=smoothstep(.36,.63,swale*.66+patch*.34);
        const float sunPatch=smoothstep(.46,.58,.56*tuft+.27*patch+.17*swale);
        const float3 lea=lerp(float3(.54,.88,.83),float3(.94,1.12,.78),headland);
        lit=lerp(lit,lit*lea+float3(.019,.026,.008)*sunPatch,heath*.91);
        lit+=heath*(sunPatch-.45)*float3(.106,.089,.026);
        const float passing=cloudNoise(q*.048+float2(eyeTime.w*.014,-eyeTime.w*.006)+2.07);
        const float cloudCover=smoothstep(.53,.73,passing)*(.75+.25*patch);
        lit*=lerp(float3(1.035,1.035,1.015),float3(.69,.81,.93),cloudCover*(1-shore));
        // Grass-to-shale transition follows terrace contours and broken facets.
        const float scree=smoothstep(.24,.62,slope+.25*(tuft-.55))*(1-bare);
        const float facet=smoothstep(.24,.53,bed+.24*patch-.12*seams);
        const float3 shale=lerp(float3(.238,.286,.322),float3(.58,.561,.47),saturate(.3+angle*.53+.15*facet));
        lit=lerp(lit,shale*(.77+.23*shadow)*(.81+.24*tuft+.11*facet),scree*.49);
        // An irregular, worn approach from the clock gate to the letter walk.
        const float alongRoad=smoothstep(-27.2,-26.2,q.x)*(1-smoothstep(-22.5,-20.25,q.x));
        const float roadCentre=33.0+.33*sin((q.x+26.4)*.79);
        const float wearDistance=abs(q.y-roadCentre)+.45*(tuft-.5);
        const float wearBand=alongRoad*(1-smoothstep(.40,1.57,wearDistance));
        const float edgeX=smoothstep(-34.5,-33.35,q.x)*(1-smoothstep(-26.44,-25.97,q.x));
        const float bedEdge=edgeX*(1-smoothstep(.01,.54,abs(abs(q.y-33)-1.63)+.18*(tuft-.45)));
        lit=lerp(lit,lit*float3(1.22,.964,.69)+float3(.105,.039,.022),wearBand*.79);
        lit*=1-.27*bedEdge;
        const float laneShift=.24*sin(q.y*.62)+.16*(tuft-.5);
        const float laneWidth=abs(q.x+22.+laneShift)+.32*(patch-.5);
        const float gateApron=smoothstep(12.,17.,q.y)*(1-smoothstep(22.5,23.3,q.y));
        const float gateTrail=(1-smoothstep(.63,2.02,laneWidth))*gateApron;
        const float ruts=smoothstep(.18,.51,laneWidth)*(1-smoothstep(.67,1.24,laneWidth));
        const float3 ochre=lit*float3(1.18,.95,.79)+float3(.126,.054,.027);
        lit=lerp(lit,ochre,gateTrail*(.53+.22*ruts+.16*tuft));
        // Contour-following colour islands connect the rooted fans. Use the
        // existing filtered noise so the ground does not shimmer with distance.
        const float sward=heath*(1-wearBand)*(1-bedEdge)*(1-smoothstep(26.,61.,distance));
        const float streak=.49*tuft+.26*patch+.25*swale;
        const float banks=smoothstep(.43,.53,streak);
        const float fringe=smoothstep(.50,.57,streak)*(1-smoothstep(.57,.66,streak));
        const float3 bankTone=lerp(float3(.80,.93,1.03),float3(1.05,1.025,.85),banks);
        lit=lerp(lit,lit*bankTone+float3(.045,.036,.008)*fringe,sward);
        if(nearDetail>.002){
            const float sediment=cloudNoise(q*float2(5.2,4.35)+14.7);
            const float pebble=smoothstep(.71,.91,sediment)*(.36+.64*slope);
            const float fibre=cloudNoise(q*float2(10.5,6.9)+2.57);
            // Short tapered strokes follow the slope in world space. Fade
            // below pixel size, so distant blades do not turn into speckle.
            const float2 brush=float2(q.x+.34*q.y,q.y-.31*q.x)*float2(5.7,3.4)+float2(tuft,patch)*2.41;
            const float2 cell=floor(brush);
            const float seed=hash(cell);
            const float2 local=frac(brush)-.5+float2(hash(cell+7.1),hash(cell-4.3))*.32-.16;
            const float lean=(hash(cell+21.3)-.5)*1.51;
            const float tip=local.y+.42;
            const float edge=abs(local.x+lean*local.y+(seed-.5)*.22);
            const float feather=clamp(footprint*3.2,.018,.22);
            const float stroke=(1-smoothstep(.027,.084+feather,edge+.081*tip))*
                smoothstep(.01,.18,tip)*(1-smoothstep(.44,.81,tip));
            const float detail=nearDetail*(1-smoothstep(.045,.117,footprint))*
                smoothstep(.26,.81,hash(cell+13.8))*(.33+.51*tuft);
            lit+=detail*stroke*(1-bare)*lerp(float3(-.093,-.079,-.076),float3(.162,.149,.066),seed);
            const float2 chip=local+float2(.12,.08)*(seed-.5);
            const float fleck=1-smoothstep(.07,.165+feather,length(chip*float2(.85,1.43)));
            lit+=detail*bare*fleck*lerp(float3(-.16,-.12,-.08),float3(.24,.24,.19),seed);
            lit*=1+nearDetail*(.18*(fibre-.46)*(1-bare)+.16*(sediment-.51));
            lit+=float3(.182,.165,.132)*pebble*nearDetail*(.46+.46*bare);
            lit-=float3(.022,.031,.021)*nearDetail*smoothstep(.26,.48,.55-sediment)*(1-bare*.48);
        }
        // Coastal turf and broken mica. Masked by world-space wear and pixel footprint.
        const float svTurf=(1.-shore)*(1.-bare)*(1.-.85*slope)*(1.-smoothstep(14.,61.,distance));
        lit=lerp(lit,lit*float3(.76,.943,1.08)+float3(.002,.014,.052),svTurf*.87);
        if(nearDetail>.001){
            const float2 svGrid=float2(q.x+.36*q.y,q.y-.21*q.x)*float2(2.9,4.6)+float2(.62*tuft,.49*patch);
            const float2 svCell=floor(svGrid);
            const float svSeed=hash(svCell+71.1);
            const float2 svP=frac(svGrid)-.5+float2(hash(svCell+1.7),hash(svCell+3.7))*.31-.155;
            const float svWidth=clamp(footprint*2.8,.016,.17);
            const float svRad=max(abs(svP.y)*1.63,max(abs(svP.x+.41*svP.y),abs(svP.x*.62-svP.y)));
            const float svChip=1.-smoothstep(.135,.167+svWidth,svRad);
            const float svLightEdge=smoothstep(.025,.078,svP.y);
            const float svVisible=nearDetail*(1.-smoothstep(.052,.129,footprint));
            const float svDust=svVisible*bare*smoothstep(.35,.66,svSeed);
            lit+=svDust*svChip*lerp(float3(-.122,-.097,-.07),float3(.19,.165,.122),svLightEdge+.2*svSeed);
            const float svBlade=abs(svP.x+.57*svP.y+.33*(svSeed-.5));
            const float svStrip=(1.-smoothstep(.018,.055+svWidth,svBlade+.073*svP.y))*(1.-smoothstep(.12,.43,abs(svP.y)));
            lit+=svTurf*svStrip*svVisible*lerp(float3(-.118,-.094,-.044),float3(.176,.166,.071),svSeed);
        }
        lit=lerp(lit,lit*.72+float3(.151,.179,.155),shore*.56);
        // Weathered coastal outcrops. World-space beds stay fixed as the camera turns.
        const float bankSlope=1.0-saturate(abs(n.y));
        const float massif=cloudNoise(q*.084+float2(2.37,-5.15));
        const float outcrop=smoothstep(.105,.415,bankSlope+.16*(patch-.48)+.13*(massif-.5));
        if(outcrop>.001){
            const float2 wall=float2(q.x*.71+q.y*.59,i.world.y+.096*q.x-.043*q.y);
            const float foldRock=cloudNoise(wall*float2(.20,.14)+5.71);
            const float2 bed=float2(wall.x+.25*i.world.y,wall.y+2.31*foldRock+.51*tuft+1.24*massif);
            const float washRock=cloudNoise(bed*float2(.38,.81)+3.17);
            const float gritRock=cloudNoise(bed*float2(2.3,4.8)+.41*washRock);
            const float levelRock=bed.y*.76+.15*gritRock;
            const float vein=abs(frac(levelRock)-.5);
            const float splitBed=(1-smoothstep(.008,.065,vein))*smoothstep(.27,.58,washRock);
            const float detailRock=1-smoothstep(13.,54.,length(i.world-eyeTime.xyz));
            const float cuts=1-smoothstep(.015,.076,abs(frac(bed.x*.37+floor(levelRock+.5)*.392+.134*washRock)-.5));
            const float3 dry=lerp(float3(.393,.403,.384),float3(.735,.676,.562),
                                  smoothstep(.15,.91,foldRock*.43+massif*.36+washRock*.21));
            float3 rock=dry*(.92+.12*washRock+.17*detailRock*(gritRock-.5));
            rock*=1-detailRock*(.21*splitBed+.12*cuts);
            rock+=float3(.086,.075,.054)*detailRock*(1-smoothstep(.02,.087,abs(vein-.09)))*washRock;
            const float moss=smoothstep(.46,.82,tuft+.27*patch-.28*bankSlope);
            rock=lerp(rock,rock*float3(.77,.89,.58),moss);
            lit=lerp(lit,rock*band*lerp(hemi,warm,band*.72)*1.16,outcrop*.83);
        }
        // Keep a coherent light side on each ridge. Anchor strata to world
        // elevation and eroded gullies, never the moving camera or cloud UVs.
        const float distant=smoothstep(19.,56.,distance)*(1-shore)*(1-bare);
        const float2 ridgeAxis=float2(.82*q.x+.572*q.y,-.572*q.x+.82*q.y);
        // Carve discontinuous faces with two warped drainage axes. Different
        // erosion scales keep colour changes attached to the ground on a pan.
        const float ridgeFold=cloudNoise(ridgeAxis*float2(.091,.051)+float2(1.71,9.84));
        const float ridgeRun=cloudNoise(float2(ridgeAxis.x*.26+ridgeFold*1.82,ridgeAxis.y*.068+i.world.y*.052));
        const float ridgeLedge=i.world.y*.196+ridgeAxis.y*.049-ridgeAxis.x*.032+ridgeFold*.84+massif*.66;
        const float ridgeBreak=cloudNoise(float2(ridgeAxis.x*.31+.82*patch,ridgeLedge*1.76+8.34));
        const float ridgeSlab=cloudNoise(float2(.39*ridgeAxis.x+1.14*ridgeRun,.82*ridgeLedge+.43*tuft));
        const float ridgeGully=(1-smoothstep(.27,.50,ridgeRun+.14*(massif-.5)))*
                               smoothstep(.014,.25,bankSlope+.048*patch);
        const float ridgeFace=smoothstep(.079,.254,bankSlope+.22*(ridgeBreak-.51)+.15*(massif-.5));
        const float ridgeShelf=smoothstep(.37,.56,.44*ridgeBreak+.24*ridgeRun+.32*ridgeSlab);
        const float ridgeAA=clamp(fwidth(ridgeLedge)*.50,.012,.25);
        const float ridgeChisel=.52*ridgeSlab+.32*ridgeBreak+.16*tuft;
        const float ridgeMark=(1-smoothstep(.016,.046+ridgeAA,abs(ridgeChisel-.59)))*
                         smoothstep(.44,.69,ridgeBreak)*(1-smoothstep(.09,.22,ridgeAA));
        const float ridgeTurn=angle+.34*(ridgeFold-.5)+.24*(ridgeRun-.5)+.17*(ridgeSlab-.5);
        const float ridgeRamp=.55*smoothstep(.21,.84,ridgeTurn)+.45*smoothstep(.41,.55,ridgeTurn);
        const float3 ridgeMeadow=lerp(float3(.117,.270,.273),float3(.592,.697,.323),ridgeRamp);
        const float3 ridgeStone=lerp(float3(.199,.271,.351),float3(.677,.612,.484),ridgeRamp);
        const float3 ridgeMeadowLit=ridgeMeadow*(.65+.28*ridgeFold+.18*ridgeRun+.23*ridgeShelf);
        const float3 ridgeStoneLit=ridgeStone*(.63+.33*ridgeShelf+.21*ridgeBreak)+
            float3(.148,.136,.097)*ridgeMark*(.48+.52*ridgeRamp);
        float3 ridgePaint=lerp(ridgeMeadowLit,ridgeStoneLit,ridgeFace*(.58+.42*ridgeShelf));
        ridgePaint=lerp(ridgePaint,ridgePaint*float3(.57,.72,.86)+float3(.011,.029,.054),ridgeGully);
        // A broken brush edge follows the lee side of the hills. Fade it
        // before the stroke spacing drops below a screen pixel.
        const float brushBank=smoothstep(.40,.59,.48*patch+.31*ridgeRun+.21*massif);
        const float brushLeaf=smoothstep(.42,.61,.58*tuft+.42*ridgeBreak);
        const float brushGroup=brushBank*(.35+.65*brushLeaf)*(1-ridgeFace)*(1-smoothstep(.25,.97,footprint));
        ridgePaint=lerp(ridgePaint,ridgePaint*float3(.53,.74,.73)+float3(.021,.043,.028),brushGroup*.79);
        ridgePaint*=.88+.12*shadow;
        const float ridgeMist=1-smoothstep(3.1,13.6,i.world.y);
        ridgePaint=lerp(ridgePaint,float3(.61,.752,.814),.09*ridgeMist);
        // Two scales of broken sunlit terraces and cool channels survive the
        // aerial perspective pass. All masks use the continuous terrain coordinates.
        const float svSpur=.51*ridgeRun+.32*ridgeSlab+.17*ridgeFold;
        const float svAA=clamp(fwidth(svSpur)*.65,.012,.112);
        const float svSpurLight=smoothstep(.455-svAA,.455+svAA,svSpur);
        const float svRockField=smoothstep(.33,.59,ridgeFace*.52+.31*ridgeBreak+.26*ridgeFold);
        const float svWet=(1.-smoothstep(.31,.49,svSpur))*(1.-ridgeRamp*.38);
        const float svHeel=smoothstep(.43,.50,ridgeBreak+.14*(ridgeFold-.5))*(1.-svSpurLight);
        const float3 svSkyFill=float3(.109,.247,.319);
        const float3 svCrest=lerp(float3(.617,.707,.342),float3(.761,.683,.513),svRockField);
        const float svSunPlane=saturate(.66*ridgeRamp+.22*svSpurLight+.12*ridgeShelf);
        const float3 svCut=lerp(svSkyFill,svCrest,svSunPlane)*(.87+.18*ridgeFold+.12*ridgeShelf);
        ridgePaint=lerp(ridgePaint,svCut,.46);
        ridgePaint*=1.-.137*svWet-.112*svHeel;
        ridgePaint+=float3(.105,.092,.052)*svRockField*ridgeMark;
        const float svHigh=smoothstep(7.,24.,i.world.y);
        ridgePaint=lerp(ridgePaint,ridgePaint*float3(.84,.953,1.14)+float3(.019,.028,.046),svHigh*.78);
        lit=lerp(lit,ridgePaint,distant*(.77+.18*ridgeFace));
        // The same cloud crosses both the near ground and the painted ridges.
        const float cloud=cloudNoise((q+eyeTime.w*float2(-.81,.35))*.041);
        lit*=1-.17*smoothstep(.15,.53,cloud);
        // Contact only on the two planted BreakwaterLensArt toes. Darken the
        // actual shore pixels, not a lifted or camera-facing shadow quad.
        const float2 footing153=q-float2(-39.35,78.30);
        [branch] if(distance<28.&&all(abs(footing153)<float2(1.20,1.20))){
            const float2 uv153=float2(dot(footing153,float2(.7433,-.6689)),dot(footing153,float2(.6689,.7433)));
            const float v153=(uv153.y-.52)/.226;
            const float2 side153=(uv153.x-float2(-.21,.55))/.254;
            const float reach153=v153*v153+min(side153.x*side153.x,side153.y*side153.y);
            lit*=1.-.34*(1.-smoothstep(.22,1.,reach153))*(1.-smoothstep(15.,28.,distance));
        }
    }

    if(i.material==34){
        // Elongated fibres along the wall, with wider salt bleaching at knots.
        const float u=abs(n.z)>.54?i.world.x:i.world.z;
        const float2 wood=float2(u,i.world.y);
        const float ringNoise=cloudNoise(wood*float2(.89,2.25));
        const float2 fibres=float2(u*1.43,wood.y*29.+3.71*ringNoise);
        const float fine=1-smoothstep(.018,.081,max(fwidth(wood.x),fwidth(wood.y)));
        const float lightWood=cloudNoise(fibres);
        lit*=.91+.18*ringNoise+.25*fine*(lightWood-.5);
        lit+=float3(.067,.053,.032)*fine*smoothstep(.69,.92,lightWood);
    }
    if(i.material==35){
        const float2 slateUV=i.world.xz;
        const float fleck=cloudNoise(slateUV*8.64);
        const float verdigris=cloudNoise(slateUV*1.12+7.9);
        lit*=.94+.12*fleck;
        lit=lerp(lit,lit*float3(.71,1.18,1.04)+float3(.016,.054,.035),smoothstep(.34,.81,verdigris));
    }
    if(i.material==38&&i.uv.y<.5){
        const float standing=i.color.x<.5?vaultSignal.x:vaultSignal.y;
        const float progress=smoothstep(i.color.y-.03,i.color.y+.042,vaultSignal.z);
        const float3 contact=standing>1.5?float3(.31,.74,.99):float3(.71,.53,.93);
        const float3 idle=lerp(float3(.105,.178,.193),contact,saturate(standing)*.84);
        const float3 linked=lerp(float3(.32,1.02,.86),float3(1.07,.762,.314),vaultSignal.w);
        lit=lerp(idle,linked,max(progress,vaultSignal.w));
    }
    if(i.material==39||i.material==40)lit=i.color*1.17;
    if((i.material==36||i.material==37)&&i.uv.y<.5){
        const float active=i.material==36?vaultSignal.x:vaultSignal.y;
        const float glyph=step(.75,i.color.r);
        const float beat=.5+.5*sin(eyeTime.w*2.65);
        const float3 violet=lerp(float3(.39,.29,.72),float3(.61,.46,.94),beat);
        const float3 contact=active>1.5?float3(.31,.82,1.03):float3(.94,.77,1.04);
        lit=lerp(lerp(violet,contact,saturate(active)),
                 lerp(float3(.89,.84,.99),float3(1.08,.91,.58),saturate(active)),glyph);
    }
    if(i.material==31||i.material==32||i.material==33){
        const float level=i.material==31?beaconService.x:(i.material==32?beaconService.y:beaconService.z);
        const float3 tint=beaconService.w<1.5?float3(1.0,.76,.39):float3(.44,.86,1.0);
        const float speed=beaconService.w<1.5?1.5+.43*(i.material-31):3.1;
        const float wave=.91+.09*sin(eyeTime.w*speed);
        lit=lerp(lit*.65+float3(.084,.118,.11),tint*(1.18+.14*wave)+float3(.12,.12,.07),level*wave);
    }
    if(i.material==29){
        // A rotating fluted lens, shared by the gallery and slit windows.
        const float sweep=.5+.5*cos(eyeTime.w*1.26+atan2(n.z,n.x)*2.0);
        const float fresnel=.5+.5*cos(i.world.y*46.0);
        lit=i.color*(.83+.29*sweep+.10*fresnel)+float3(.28,.24,.21)*pow(sweep,5.0);
    }
    if(i.material==30){
        const float patina=cloudNoise(i.world.xz*6.7+float2(7.2,1.4));
        lit=lerp(lit,lit*float3(.74,1.35,1.21)+float3(.009,.061,.046),smoothstep(.35,.82,patina));
    }
    if(i.material==63||i.material==65){
        const float2 lumber=float2(i.world.z+i.world.x*.74,i.world.y);
        const float upright=(abs(abs(i.world.z-33.)-2.25)<.219&&abs(i.world.x+36.89)<.266)?1.:0.;
        const float2 grainUV=lerp(lumber,lumber.yx,upright);
        const float rings=cloudNoise(grainUV*float2(1.8,3.4));
        const float hair=cloudNoise(grainUV*float2(3.2,43.0)+rings*2.19);
        const float fade=1-smoothstep(.019,.092,max(fwidth(grainUV.x),fwidth(grainUV.y)));
        const float metalTone=smoothstep(.63,.86,i.color.r)*smoothstep(.29,.62,i.color.g);
        // Skylight keeps the wood readable under deep eaves.
        lit=lerp(lit,i.color*float3(.94,.89,.87),.31);
        lit*=.93+.16*rings+.24*fade*(hair-.47)*(1-metalTone);
        lit+=float3(.073,.046,.017)*metalTone*(.35+.65*shadow);
        if(i.material==65){
            const float glaze=cloudNoise(i.world.xz*float2(2.46,6.25));
            lit=lit*float3(.95,1.13,1.18)+i.color*glaze*.18;
            const float2 ceramicUV=float2((i.world.z-33.)*3.93443,(i.world.x+36.6)*3.42857);
            const float tileWave=sin(6.283*ceramicUV.x+.19*glaze);
            const float glint=pow(saturate(abs(dot(n,normalize(toward+sunMode.xyz)))),8.);
            const float enamel=smoothstep(.52,.90,tileWave)*(1.-smoothstep(.21,.71,fwidth(ceramicUV.x)));
            lit+=float3(.051,.119,.122)*enamel*(.45+.55*shadow)+float3(.13,.18,.17)*glint;
            lit*=.91+.09*smoothstep(.01,.19,frac(abs(ceramicUV.y)));
        }
        const float2 timber=i.world.zy-float2(33.,letterSignal.z);
        const float lampDist=length(float3(abs(timber.x)-1.95,timber.y,i.world.x+35.14));
        const float activeSide=(timber.x<0?1.:2.);
        const float activeLamp=letterSignal.x==activeSide?1.:0.;
        const float pendingLamp=letterSignal.x==0?letterSignal.y:0.;
        const float spillLight=1-smoothstep(.22,2.24,lampDist);
        lit+=spillLight*spillLight*(.52+i.color)*(.41*float3(1.,.54,.16)*activeLamp+.155*float3(.24,.92,.82)*pendingLamp);
    }
    if(i.material==64){
        const float2 cloth=i.uv;
        const float across=abs(cloth.x-.5);
        const float border=smoothstep(.397,.44,across)*(1-smoothstep(.46,.495,across));
        const float diamond=abs(across*1.42+abs(cloth.y-.39)*2.51-.39);
        const float stitch=1-smoothstep(.026,.069,diamond);
        const float ring=length(float2(cloth.x-.5,(cloth.y-.39)*3.16));
        const float seal=1-smoothstep(.108,.151,ring);
        const float wave=1-smoothstep(.008,.023,abs(cloth.y-.77-.031*sin(cloth.x*7.3)));
        const float edge=1-smoothstep(.009,.021,abs(cloth.y-.91));
        const float embroidery=saturate(border+stitch+seal+wave+edge);
        const float weave=.86+.14*sin(6.283*cloth.x+cloth.y*2.2);
        lit=lerp(i.color*float3(1.,1.22,1.18),float3(1.08,.85,.44),embroidery)*weave;
    }
    if(i.material==58||i.material==59){
        const float route=i.material==58?1.0:2.0;
        const float active=letterSignal.x==route?1.0:0.0;
        const float pulse=.5+.5*sin(eyeTime.w*2.65+route*2.9);
        const float waiting=letterSignal.y*(letterSignal.x==0?1.0:0.0);
        const float3 wick=lerp(float3(.39,.31,.19),float3(.42,1.03,.93),waiting*(.73+.22*pulse));
        lit=lerp(wick,float3(1.54,1.03,.37),active);
        const float localY=i.world.y-letterSignal.z;
        const float edgeDim=smoothstep(.19,.394,abs(localY));
        const float silk=cloudNoise(i.world.zy*float2(29.,6.7));
        const float flare=exp(-16.*localY*localY);
        lit*=.90+.16*silk-.26*edgeDim+.19*flare;
        lit+=float3(.12,.06,.012)*flare*active;
    }
    if(i.material==87){
        // Shore bluff sandstone. World-locked fracture faces vary in strike, width,
        // length and exposure. The weathering stops at isolated joints.
        const float2 svWall=float2(dot(i.world.xz,float2(.79,.61)),i.world.y+.14*i.world.x-.09*i.world.z);
        const float svMass=cloudNoise(i.world.xz*.32+svWall.y*.14+2.71);
        const float svFold=cloudNoise(svWall*float2(.72,.54)+svMass*1.28);
        const float2 svBasin=float2(svWall.x+.34*svFold-.22*svWall.y,
            svWall.y+.52*svMass+.42*svFold+.116*sin(svWall.x*2.61));
        const float svWash=cloudNoise(svBasin*float2(1.12,2.16)+7.13);
        const float svGrain=cloudNoise(svBasin*float2(5.13,8.43)+.62*svWash);
        const float svFade=1.-smoothstep(.032,.14,max(fwidth(svWall.x),fwidth(svWall.y)));
        const float svBreak=.47*svWash+.31*svFold+.22*svMass;
        const float svShelf=smoothstep(.44,.51,svBreak);
        const float svLip=smoothstep(.492,.526,svBreak)*(1.-smoothstep(.528,.578,svBreak));
        const float svJoint=cloudNoise(float2(svBasin.x*1.37-.28*svWash,svBasin.y*.58)+4.5);
        const float svSplit=(1.-smoothstep(.004,.032,abs(svJoint-.47)))*smoothstep(.38,.72,svFold);
        const float svCrease=(1.-smoothstep(.012,.052,abs(svBreak-.454)))*smoothstep(.31,.66,svJoint);
        const float svSun=smoothstep(-.28,.81,angle+.26*(svWash-.5)+.14*(svFold-.5));
        const float svFace=.69*svSun+.31*smoothstep(.43,.53,svSun+.16*(svJoint-.48));
        const float3 svCold=float3(.198,.267,.358);
        const float3 svLight=float3(.733,.669,.547);
        float3 svStone=lerp(svCold,svLight,svFace)*(.78+.22*shadow);
        svStone*=.78+.16*svMass+.11*svShelf+.16*svWash+.13*(svGrain-.5)*svFade;
        svStone*=1.-svFade*(.19*svCrease+.25*svSplit);
        svStone+=float3(.123,.115,.095)*svLip*svFade*(.34+.66*svSun);
        const float svCap=smoothstep(.37,.68,.54*max(0.,n.y)+.24*svMass+.38*svWash+.17*(svGrain-.5));
        const float3 svLichen=lerp(float3(.135,.266,.239),float3(.589,.656,.305),svFace);
        svStone=lerp(svStone,svLichen*(.86+.28*svGrain),svCap*.82);
        const float svFoot=1.-smoothstep(.08,.63,i.uv.x+.17*(svWash-.5));
        svStone*=lerp(float3(1.,1.,1.),float3(.62,.71,.76),svFoot);
        lit=lerp(lit,svStone,.91);
    }
    if(i.material==88){
        lit=i.color*(.78+.22*shadow)*(.92+.11*saturate(angle));
    }
    if(i.material==62){
        // Layer height is welded at the mesh rims. World-space fractures run
        // through adjacent triangles without repeating a texture on every face.
        const float level=saturate(i.uv.x);
        const float2 slateUV=float2(dot(i.world.xz,float2(.83,.59)),
                                    i.world.y+.43*i.world.x-.61*i.world.z);
        const float wash=cloudNoise(slateUV*float2(1.82,2.87)+i.uv.y*6.6);
        const float grit=cloudNoise(slateUV*float2(8.54,13.21)+.5*wash);
        const float lineWidth=max(fwidth(slateUV.y),fwidth(slateUV.x));
        const float nearStone=1-smoothstep(.032,.105,lineWidth);
        const float grainBand=slateUV.y*4.55+.42*wash+.085*grit;
        const float seam=abs(frac(grainBand)-.5);
        const float joints=(1-smoothstep(.017,.113,seam))*nearStone*smoothstep(.27,.69,wash);
        const float rimLight=smoothstep(.68,.75,level)*(1-smoothstep(.75,.86,level));
        const float split=(1-smoothstep(.013,.074,abs(level-.39)));
        const float moss=smoothstep(.59,.80,.66*wash+.18*grit+.154*level)*smoothstep(.47,.88,level);
        const float3 cool=float3(.64,.78,1.03);
        const float3 sunTint=float3(1.14,1.045,.89);
        const float exposure=smoothstep(-.23,.81,angle);
        float3 rock=i.color*lerp(cool,sunTint,exposure)*(.76+.28*exposure)*(.79+.21*shadow);
        rock*=.95+.16*wash+.15*nearStone*(grit-.5)-.31*split-.27*joints;
        rock+=float3(.118,.096,.061)*rimLight*(.36+.64*wash);
        rock=lerp(rock,rock*float3(.73,.94,.48)+float3(.076,.105,.028),moss*.86);
        lit=rock*lerp(.63,1.,smoothstep(.0,.26,level));
    }
    if(i.material==26){
        const float2 stoneUV=float2(i.world.z+i.world.x*.87,i.world.y-i.world.x*.36);
        const float wash=cloudNoise(stoneUV*float2(1.78,2.4)+7.6);
        const float grain=cloudNoise(stoneUV*float2(11.7,16.3)+.44*wash);
        const float fine=1-smoothstep(.025,.12,max(fwidth(stoneUV.x),fwidth(stoneUV.y)));
        const float stain=smoothstep(.52,.86,wash+.14*(grain-.5));
        lit*=.90+.16*wash+fine*(grain-.46)*.19;
        lit=lerp(lit,lit*float3(.67,.78,.74),stain*.51);
        lit+=float3(.082,.071,.049)*smoothstep(.72,.91,grain)*fine;
    }
    if(i.material==27){
        const float pulse=.5+.5*sin(eyeTime.w*(coastWeather.w>1.5?6.2:2.25));
        const float3 cyan=float3(.31,1.04,.91)*(.79+.45*pulse);
        lit=coastWeather.w==1?float3(1.17,.81,.28):cyan;
    }
    [branch] if(i.material>=116&&i.material<=118){
        if(i.material==116){
            // One metric path through the aft turn, tread recesses and rail.
            const float phase=frac(eyeTime.w*.82-i.uv.x*watchDeck.z*.215);
            const float lead=1.-smoothstep(.02,.52,phase);
            const float nearStep=1.-smoothstep(.24,1.55,abs(i.uv.x-watchDeck.w));
            const float gain=.36+.16*saturate(shipServices.x)+watchDeck.y*(.11+.52*lead)+.19*nearStep;
            lit=i.color*gain+.05*lit;
        }else if(i.material==117){
            lit=i.color*(.88+.20*watchDeck.y)+.06*lit;
        }
        // Keep the slab and the floor under the boots opaque. Only the
        // near portions of the rail and frame can cut across the actor.
        if(watchDeck.x>.5&&(i.material!=116||abs(n.y)<.5)){
            const float3 sightLine=wardSight.xyz-eyeTime.xyz;
            // A point at belt level cleared the waist but not the fringe.
            // For the upper observation shell use the perspective projection
            // of the whole standing silhouette, only on the lens side of it.
            if(watchDeck.x>1.5&&i.material==118){
                const float3 ray119=i.world-eyeTime.xyz;
                const float extent119=dot(sightLine.xz,sightLine.xz);
                const float t119=dot(ray119.xz,sightLine.xz)/max(.001,extent119);
                if(extent119>.20&&t119>.001&&t119<.996){
                    const float3 local119=(ray119-t119*sightLine)/max(.12,t119);
                    const float top119=local119.y-clamp(local119.y,-.77,1.76);
                    const float edge119=length(float3(local119.x,top119,local119.z));
                    const float show119=smoothstep(.70,1.11,edge119);
                    clip(show119-(.015+.97*frac(dot(floor(i.screen.xy),float2(.754878,.56984)))));
                }
            }
            const float t=dot(i.world-eyeTime.xyz,sightLine)/max(.01,dot(sightLine,sightLine));
            if(t<1.){
                const float3 delta=(i.world-eyeTime.xyz-t*sightLine)*float3(1.17,.71,1.17);
                const float reveal=smoothstep(.5,1.09,length(delta)/max(.34,t));
                const float coverage=min(reveal,smoothstep(.18,.76,distance));
                clip(coverage-(.012+.976*frac(dot(floor(i.screen.xy),float2(.754878,.56984)))));
            }
        }
    }
    [branch] if(i.material>=111&&i.material<=115){
        const float west=archiveMastService.x,east=archiveMastService.y;
        const float phase=archiveMastService.z,remaining=archiveMastService.w;
        const bool play=remaining>=0.;
        const float channel=i.uv.y;
        const float circuit=channel>.5?east:west;
        const float3 gold=float3(1.,.75,.32),replayed=float3(.51,.97,.79);
        const float pulse=.76+.22*sin(eyeTime.w*4.7);
        const float chase=1.-smoothstep(.04,.49,frac(eyeTime.w*1.37-i.uv.x*2.));
        if(i.material==111){
            float3 lamp=.32*lit;
            if(play&&west>=0.){
                if(west>2.5)lamp=i.color*.44;
                else if(channel>2.5)lamp=west>1.5?gold*(.44+.67*chase):lamp;
                else if(channel>1.5)lamp=i.color*(west>1.5?.42:.27+.81*chase);
                else if(west>channel+.5)lamp=replayed;
                else lamp=i.color*(abs(west-channel)<.5?pulse:.4);
            }
            lit=lamp+.09*lit;
        }else if(i.material==112){
            float3 lamp=.32*lit;
            if(play&&east>=0.){
                if(east>2.5)lamp=i.color*.45;
                else if(channel>2.5)lamp=east>1.5?gold*(.44+.67*chase):lamp;
                else if(channel>1.5){
                    const float delta=abs(i.uv.x-phase);
                    const float needle=1.-smoothstep(.007,.018,min(delta,1.-delta));
                    lamp=lerp(lit*.57,east>.5?gold:float3(.86,.95,1.),needle);
                }else if(east>1.5)lamp=gold*(.19+.85*step(i.uv.x,remaining));
                else if(channel>.5)lamp=gold*(east>.5?1.15:.85);
                else lamp=i.color*.34;
            }
            lit=lamp+.09*lit;
        }else if(i.material==113){
            if(circuit>2.5)lit=i.color*1.04+lit*.11;
            else if(circuit>1.5)lit=gold*pulse+.14*lit;
            else lit*=circuit>=0.?.81:.45;
        }else if(i.material==114){
            // The film compositor draws only as far as the current wave.
            // A cold metal channel remains under it, never a second full line.
            const float train=1.-smoothstep(.03,.53,frac(eyeTime.w*.85-i.uv.x*8.));
            lit=play&&circuit>2.5?i.color*(.65+.47*train)+lit*.09:lit*.24;
        }
        if(play&&(i.material==115||i.material==113)){
            const float3 ray=wardSight.xyz-eyeTime.xyz;
            const float depth=dot(i.world-eyeTime.xyz,ray)/max(.01,dot(ray,ray));
            if(depth<1.02){
                const float3 relative=(i.world-eyeTime.xyz-depth*ray)*float3(1.,.64,1.);
                const float keep=smoothstep(.48,1.13,length(relative)/max(.35,depth));
                clip(min(keep,smoothstep(.27,1.13,distance))-frac(dot(floor(i.screen.xy),float2(.754878,.56984))));
            }
        }
    }
    if(i.material==101){
        const float charge=dawnPumpService.x;
        const float runner=frac(eyeTime.w*1.42-i.uv.x*3.);
        const float spark=1.-smoothstep(.04,.47,runner);
        const float gauge=step(i.uv.x,charge);
        const float3 heat=charge<.26?float3(1.,.47,.12):i.color;
        const float amp=i.uv.y>.5?(.16+.96*gauge):(.43+.76*spark);
        if(charge>1.5)lit=i.color*.91+.09*lit;
        else if(charge>0.)lit=heat*amp+.08*lit;
        else lit=.28*lit;
    }
    if(i.material==102||i.material==103){
        const float hold=dawnPumpService.y;
        const float contact=i.material==102?dawnPumpService.z:dawnPumpService.w;
        const float3 occupant=contact>2.5?float3(1.,.77,.80):
                              (contact>1.5?float3(.37,.89,1.):float3(1.,.74,.37));
        const float3 resolved=hold>2.5?float3(.37,.89,.72):float3(.88,.76,1.);
        if(hold>1.5)lit=resolved*(i.uv.y>.5?.76:.46)+.10*lit;
        else if(hold<0.)lit*=.32;
        else if(i.uv.y<.5)lit=contact>.5?occupant:.23*lit;
        else lit=i.color*(.57+.13*sin(eyeTime.w*2.8))+.10*lit+
                 float3(.62,.53,.43)*step(i.uv.x,hold);
    }
    if(i.material==104){
        // The centre handwheel waits for a separate manual release.
        const float valve=dawnPumpService.y;
        const float pulse=.83+.18*sin(eyeTime.w*4.8);
        if(valve>2.5)lit=float3(.32,.89,.68)+.07*lit;
        else if(valve>1.5)lit=float3(1.,.68,.24)*pulse+.08*lit;
        else lit*=.32;
    }
    // The lens code and the inlaid path use the same three-beat phrase.
    // Kept dim and unsequenced before the epilogue; it never suggests that
    // a locked ferry is boardable. No new lamp pass or screen-space bloom.
    [branch] if(i.material>=124&&i.material<=129){
        const bool pane=i.material<=126;
        const float fromPier=i.material-(pane?124.:127.);
        const float march=frac(eyeTime.w*.39+.155*fromPier);
        const float wake=smoothstep(.025,.128,march)*(1.-smoothstep(.128,.405,march));
        const float3 glass=float3(.11,.265,.31);
        const float3 litLens=lerp(float3(.81,.38,.135),float3(1.,.88,.56),wake);
        const float3 litStud=lerp(float3(.26,.48,.47),float3(.96,.74,.40),wake);
        lit=archiveKeySpace.w>.5?.075*lit+(pane?litLens:litStud):.45*lit+glass*(pane?.68:.31);
    }
    [branch] if(i.material>=130&&i.material<=132){
        const float rim=1.-saturate(abs(dot(n,toward)));
        const float sunCatch=saturate(dot(reflect(-toward,n),light));
        lit+=rim*rim*float3(.052,.086,.084)+shadow*pow(sunCatch,18.)*float3(.24,.19,.106);
        if(i.material==130&&distance<12.){
            // Clear only the mast between the lens and the actor. The rear
            // truss remains visible through the open frame at the far side.
            const float3 viewLine=wardSight.xyz-eyeTime.xyz;
            const float t=dot(i.world-eyeTime.xyz,viewLine)/max(.01,dot(viewLine,viewLine));
            if(t>0.&&t<1.025){
                const float3 delta=(i.world-eyeTime.xyz-viewLine*t)*float3(1.25,.61,1.25);
                const float aperture=smoothstep(.49,1.03,length(delta)/max(.32,t));
                clip(aperture-.97*frac(dot(floor(i.screen.xy),float2(.754878,.56984)))-.01);
            }
        }
        if(i.uv.x>.5){
            const float beat=.5+.5*sin(eyeTime.w*2.9);
            float gain=.27;
            float3 tone=i.color;
            if(i.material==130){
                const float link=i.uv.x<1.5?arrivalService.x:arrivalService.y;
                gain=link<.5?.28:link<1.5?.56+.25*beat:.96;
                if(link>1.5)tone=float3(.51,.99,.81);
                if(link>2.5)tone=float3(.99,.85,.57);
            }else if(i.material==131){
                const bool badge=i.uv.x>7.5;
                const float done=fmod(floor(arrivalService.z/max(1.,i.uv.x)+.001),2.);
                if(badge)gain=arrivalService.w>.5?1.:.72+.14*beat;
                else if(done>.5){tone=float3(.52,.98,.81);gain=.93;}
                else if(arrivalService.w>.5){tone=float3(1.,.69,.33);gain=.67;}
            }else{
                gain=coastWeather.w>1.5?.64+.35*beat:coastWeather.w>.5?.91:.43;
                tone=coastWeather.w>.5?float3(.53,.97,.80):float3(1.,.73,.42);
            }
            lit=.16*lit+gain*tone;
        }
    }
    [branch] if((i.material>=95&&i.material<=100)||(i.material>=105&&i.material<=109)||
                (i.material>=120&&i.material<=123)){
        // Only perforate the near side where an overhead bay, support or pod
        // actually crosses the eye-to-player corridor. Keep the far shell.
        const float3 wardRay=wardSight.xyz-eyeTime.xyz;
        const float wardDepth=dot(i.world-eyeTime.xyz,wardRay)/max(.01,dot(wardRay,wardRay));
        if(wardDepth<1.025){
            const float3 offset=i.world-eyeTime.xyz-wardRay*wardDepth;
            const float3 normalizedOffset=offset*float3(1.18,.70,1.18);
            const float aperture=smoothstep(.50,1.14,length(normalizedOffset)/max(.35,wardDepth));
            const float screenDoor=frac(dot(floor(i.screen.xy),float2(.754878,.56984)));
            clip(min(aperture,smoothstep(.32,1.1,distance))-(.02+.96*screenDoor));
        }
        if(i.material>=120){
            if(i.material==121){
                const float cells=i.uv.x<.5?recallSignal.x:(i.uv.x<1.5?recallSignal.y:recallSignal.z);
                const float live=step(i.uv.y-.25,cells);
                const float gain=recallSignal.w<.5?.38:.91;
                lit=.085*lit+lerp(float3(.038,.09,.106),i.color*gain,live);
            }else if(i.material==122){
                const float phase=.5+.5*sin(eyeTime.w*3.05);
                const float3 seek=i.color*(.62+.34*phase);
                const float3 aligned=float3(.64,.99,.78)*(.85+.12*phase);
                lit=.085*lit+(recallSignal.w<.5?float3(.28,.115,.074):
                    recallSignal.w<1.5?seek:recallSignal.w<2.5?aligned:float3(.98,.77,.43));
            }else if(i.material==123){
                // Chase the admitted direction along the physical rail.
                const float lead=frac(eyeTime.w*.78+i.world.z*wardSight.w*.188);
                const float flash=1.-smoothstep(.04,.45,lead);
                lit=.10*lit+i.color*(shipServices.z<.5?.09:.58+.38*flash);
            }
        }else if(i.material>=105){
            if(i.material==109){
                lit=i.color*(.85+.105*sin(eyeTime.w*2.8))+.08*lit;
            }else if(i.material!=105){
                const bool junction=i.material==108;
                const bool horn=junction&&i.world.z>archiveKeySpace.z;
                const bool signedOff=archiveOriginals.z>0.;
                const bool fight=archiveOriginals.z<0.;
                const bool furnace=archiveOriginals.w==1.;
                const bool sharedKey=archiveOriginals.w==2.;
                const float2 d=i.world.xz-archiveKeySpace.xy;
                const float a=atan2(d.x,-d.y);
                const float phase=.5+.5*sin(eyeTime.w*2.6-6.*a);
                const float3 ember=float3(1.,.824,.525);
                const float3 relay=float3(.545,.910,.969);
                const float active=junction?min(archiveOriginals.x,archiveOriginals.y):
                    i.material==106?archiveOriginals.x:archiveOriginals.y;
                float3 hue=junction?ember:i.color;
                float gain=active*(fight?.21:.57+.17*phase);
                if(signedOff){gain=.66+.23*phase;hue=ember;}
                // A discharged collector retains a warm socket. Shared
                // custody keeps all 46 individual contacts breathing in six waves.
                if(furnace){hue=ember;gain=junction?(dot(d,d)<1.3?.72:.32):.075;}
                if(sharedKey){hue=relay;gain=.63+.29*phase;}
                if(horn)gain=archiveKeySpace.w>.5?.78:.63+.26*sin(eyeTime.w*2.2);
                lit=lit*.17+hue*gain;
            }
        }else if(i.material==99){
            const float warning=i.color.y<.5?(.79+.21*sin(eyeTime.w*6.2)):1.;
            lit=i.color*warning;
        }else if(i.material!=98){
            const bool priority=hospitalService.z==1.;
            const bool rationed=hospitalService.z==2.;
            const bool emergency=hospitalService.x>.5;
            const bool feed=i.material==97;
            const bool arrival=feed&&hospitalService.w>.5&&i.world.z>wardSight.w;
            const bool reserve=i.material==95&&emergency;
            float power=priority?1.:rationed?(i.material==96?0.:.45):
                (hospitalService.y>.5&&i.material!=96?.62:reserve?.73:0.);
            if(feed){
                power=arrival?.96:(priority||rationed)?power:emergency?.72:power;
                if(!arrival)power*=.87+.13*sin(eyeTime.w*3.6-i.world.z*2.2+i.world.x*1.7);
            }
            const float3 current=priority||arrival?float3(1.,.79,.43):
                rationed?float3(.49,.86,1.):hospitalService.y>.5?float3(.41,.81,1.):float3(.52,1.,.78);
            const float edge=1.-saturate(abs(dot(n,toward)));
            const float3 pane=lit*.18+float3(.023,.068,.137)+float3(.065,.10,.12)*edge*edge;
            lit=pane*(1.-.73*power)+current*power;
        }
    }
    if(i.material==110)lit=i.color*(.90+.10*abs(n.y))+.12*lit;
    if(i.material==93||i.material==94){
        const bool glassWell=i.material==93;
        const float nearField=glassWell?shoreRecorders.x:shoreRecorders.y;
        const float stored=glassWell?shoreRecorders.z:shoreRecorders.w;
        // A slow breath at the well, a travelling beat on the aerial.
        // Recording settles both into a steady, warm return indication.
        const float phase=glassWell?eyeTime.w*2.19:eyeTime.w*4.81-i.world.z*3.35;
        const float pulse=.5+.5*sin(phase);
        const float gain=.42+.32*nearField+(.18+.12*nearField)*pulse;
        const float3 enamel=lerp(i.color*gain,float3(.91,.665,.327),stored);
        lit=enamel*(.88+.12*abs(n.y))+.058*lit;
    }
    if(i.material==89||i.material==90){
        const float guideState=i.material==89?materialResponse.y:materialResponse.z;
        const float guidePulse=.74+.23*sin(eyeTime.w*4.+(i.material-89.));
        const float3 guideWait=float3(1.,.52,.17)*guidePulse*lerp(1.,.19,i.color.y);
        const float3 guideOn=float3(.28,.88,.79);
        const float3 guideGlass=guideState<.5?float3(.064,.145,.18):
                                (guideState<1.5?guideWait:guideOn);
        lit=guideGlass*i.color.x*(.74+.26*abs(n.z))+.055*saturate(dot(lit,float3(.3,.5,.2)));
    }
    if(i.material==20||i.material==21){
        const float active=i.material==20?shipServices.y:shipServices.z;
        const float wave=.72+.25*sin(eyeTime.w*2.44+i.world.x*.55);
        lit=lerp(float3(.49,.23,.099)*wave,float3(.26,.76,.70)*(.91+.14*wave),active);
    }
    if(i.material==19){
        const float energized=saturate(shipServices.x);
        const float travel=abs(i.world.x)*.27+i.world.y*.11+i.world.z*.18-eyeTime.w*.84;
        const float flow=smoothstep(.63,.98,1-abs(frac(travel)*2-1));
        const float3 idle=float3(.71,.31,.113)*(.45+.18*(.5+.5*sin(eyeTime.w*2.1)));
        const float3 supplied=i.color*(.94+.43*flow)+float3(.025,.066,.057);
        lit=lerp(idle,supplied,energized);
    }
    if(i.material==18||i.material==22){
        const float across=abs(n.x)>.6?i.world.z:i.world.x;
        const float upright=abs(n.y)>.6?i.world.z:i.world.y;
        const float2 q=float2(across,upright);
        const float2 scale=float2(.62,1.32);
        const float2 tile=frac(q*scale);
        const float2 foot=max(fwidth(q*scale),float2(.001,.001));
        const float fold=1-smoothstep(.012,.035+foot.y,min(tile.y,1-tile.y));
        const float welt=(1-smoothstep(.012,.063+foot.x,tile.x))*(1-fold);
        const float brushed=cloudNoise(q*float2(1.4,7.2)+float2(28.4,1.3));
        const float useful=1-smoothstep(.055,.26,max(foot.x,foot.y));
        const float splash=exp(-abs(q.y)*.16);
        lit=i.color*lerp(float3(.57,.73,.90),float3(.85,.99,1.11),.48+.28*brushed);
        lit+=float3(.018,.028,.044)*splash;
        lit*=1-fold*.17*useful;
        lit+=float3(.047,.066,.077)*welt*.50*useful;
        lit*=.88+.12*shadow;
    }
    if(i.material==17){
        const float filtered=max(length(ddx(i.world)),length(ddy(i.world)));
        const float grainVisible=(1-smoothstep(.055,.26,filtered))*(1-smoothstep(28,78,distance));
        const float2 q=float2(i.world.x*.72-i.world.z*.49,i.world.y*.61+i.world.z*.22);
        const float swath=cloudNoise(q*.52+3.6);
        const float cracks=cloudNoise(q*float2(1.8,.42)+9.1);
        const float bed=i.world.y*2.05+i.world.x*.32+i.world.z*.18+(swath-.5)*1.7;
        const float fault=cloudNoise(q*float2(1.17,.74)+float2(12.3,4.7));
        const float lamina=sin(bed*1.84+.58*sin(bed*.72)+fault*2.72);
        const float groove=(1-smoothstep(.01,.20+min(.25,filtered),abs(lamina+.42)))*smoothstep(.30,.65,cracks);
        const float flake=smoothstep(.55,.92,lamina)*(.29+.71*swath);
        const float ledge=smoothstep(.25,.88,n.y)*smoothstep(.31,.68,fault+.21*swath);
        const float moss=max(ledge,(1-smoothstep(.09,1.34,i.uv.x))*smoothstep(.28,.68,swath+.23*cracks));
        const float lightWrap=.53+.46*smoothstep(-.24,.79,angle);
        lit=i.color*(lightWrap*(.86+.25*swath))*lerp(float3(.76,.80,.94),float3(1.07,1.01,.88),lightWrap);
        lit+=float3(.072,.063,.054)*flake;
        const float split=abs(frac(q.x*.74+q.y*.14+fault*.54)-.5);
        const float splitMask=(1-smoothstep(.007,.026+filtered*.30,split))*smoothstep(.26,.57,cracks);
        lit*=1-.17*splitMask;
        lit+=float3(.12,.115,.095)*smoothstep(.57,.85,fault)*saturate(n.y+.45);
        lit*=1-groove*(.11+.18*grainVisible);
        lit=lerp(lit,lerp(float3(.16,.25,.17),float3(.38,.41,.22),swath),moss*.66);
        if(grainVisible>.01){
            const float pitting=cloudNoise(q*float2(6.2,7.5)+i.world.z*.64);
            const float splinter=abs(frac(q.x*.49+cracks*.41)-.51);
            lit*=1+grainVisible*(.21*(pitting-.51)-.13*(1-smoothstep(.026,.075,splinter)));
        }
        lit*=.72+.28*shadow;
    }
    if(i.material==12){
        float2 q=i.world.xz;
        float wave=sin(q.y*2.8+q.x*.21+eyeTime.w*.95+.22*sin(q.x*.65));
        float shine=smoothstep(.88,.993,wave);
        float ochre=exp(-abs(q.x-18.f)*.105f);
        lit=lerp(float3(.074,.147,.265),float3(.31,.204,.325),ochre*.57);
        lit+=shine*float3(.081,.21,.38)*(.41+.40*sin(q.x*.33+eyeTime.w*.23));
    }
    // One wind field across all four archive shores. The other districts
    // still own material 12. Keep the short glints off the distant horizon.
    [branch] if(i.material==134){
        const float2 q=i.world.xz;
        const float swell=sin(q.y*.73+q.x*.42+eyeTime.w*.68+
            .74*sin(q.x*.22-q.y*.13-eyeTime.w*.24));
        const float fillet=sin(q.x*.73-q.y*.31+eyeTime.w*.41);
        const float sheen=smoothstep(.52,.91,swell)*(.27+.73*smoothstep(-.65,.79,fillet));
        const float grazing=1.-saturate(abs(toward.y));
        const float low=1.-smoothstep(.06,1.32,i.uv.x);
        const float3 face=lerp(float3(.098,.166,.239),float3(.227,.198,.320),grazing*grazing);
        float3 wash=lerp(face,float3(.160,.223,.246),low*.58);
        wash+=sheen*float3(.075,.087,.101)*(.47+.53*grazing);
        wash+=low*(.29+.71*smoothstep(.02,.80,fillet))*float3(.025,.041,.046);
        const float reach127=smoothstep(45.,219.,distance);
        wash=lerp(wash,float3(.315,.285,.374),reach127*.78);
        const float reach130=1.-smoothstep(28.,112.,distance);
        const float flake130=smoothstep(.69,.98,fillet*.48+swell*.52);
        lit=wash+float3(.043,.035,.022)*(flake130*reach130);
    }
    if(i.material==1||i.material==16){
        float wave=sin(i.world.x*.79+i.world.z*.54+eyeTime.w*1.6)+.7*cos(i.world.z*1.24-i.world.x*.33+eyeTime.w*1.34);
        float ripple=sin(i.world.z*3.44+i.world.x*.45+wave*.62+eyeTime.w*.92);
        float3 waterNormal=normalize(float3(.054*wave,1,.058*sin(i.world.z*.86+eyeTime.w)));
        float3 reflected=reflect(-toward,waterNormal);
        float reflectivity=.16+pow(1-saturate(abs(toward.y)),3.4)*.66;
        lit=lerp(float3(.21,.48,.45)+wave*.021,sky(reflected,false)*.84,reflectivity);
        lit+=float3(.55,.79,.67)*smoothstep(.935,.989,ripple)*(.042+.16*pow(saturate(dot(reflected,light)),6));
        const float glint=pow(saturate(dot(reflected,light)),14);
        const float crossCurrent=sin(i.world.x*2.29+i.world.z*1.91+wave*.27-eyeTime.w*.76);
        lit+=float3(.27,.39,.33)*smoothstep(.91,1.,ripple*.72+crossCurrent*.28)*(.25+glint*.75);
        if(i.material==16){
            const float depth=i.uv.x;
            const float2 q=i.world.xz;
            const float edgeNoise=cloudNoise(q*float2(.85,1.28));
            const float sandNoise=cloudNoise(q*float2(1.88,2.16)+1.97);
            const float shallows=(1-smoothstep(.17,1.60,depth))*smoothstep(-.02,.10,depth);
            const float3 bed=lerp(float3(.265,.393,.329),float3(.410,.525,.426),sandNoise);
            lit=lerp(lit,bed,shallows*(.52-.20*reflectivity));
            const float swell=.097+.062*sin(eyeTime.w*1.72+q.x*.39-q.y*.26);
            const float width=max(.026,min(.12,fwidth(depth)*1.08));
            const float bubble=1-smoothstep(width*.4,width,abs(depth-swell-(edgeNoise-.5)*.063));
            const float gaps=smoothstep(.26,.63,edgeNoise+.075*sin(eyeTime.w+q.y*.8));
            lit=lerp(lit,float3(.74,.86,.77),bubble*gaps*.69);
        }
        float crest=0.f;
        [loop] for(int footprint=0;footprint<(int)contactMeta.y;footprint++){
            const float3 contact=waterContacts[footprint].xyz;
            const float2 offset=i.world.xz-contact.xy;
            if(any(abs(offset)>1.3))continue;
            const float dist=length(offset);
            const float age=contact.z;
            const float ring=.13+age*1.29;
            const float falloff=1-smoothstep(.075,.73,age);
            const float outer=1-smoothstep(.017,.067,abs(dist-ring));
            const float inner=1-smoothstep(.012,.043,abs(dist-max(.045,ring*.69-.08)));
            const float splash=(1-smoothstep(.02,.23,dist))*(1-smoothstep(.045,.19,age));
            crest=max(crest,falloff*(outer*.56+inner*.21)+.38*splash);
        }
        lit=lerp(lit,float3(.71,.90,.84),saturate(crest)*.69);
    }
    // Deck strip lights, raised service-panel edges and brushed metal share
    // world coordinates. Keep the original emissive and service indicators.
    if(sunMode.w<1.&&(i.material==0||i.material==6||i.material==7||i.material==9||
                        i.material==10||i.material==11||i.material==18||i.material==22||i.material==118)){
        const float lampMix=1.-saturate(sunMode.w);
        const float3 deckN=abs(n);
        const float2 hullPlane=deckN.y>.71?i.world.xz:float2(deckN.x>.7?i.world.z:i.world.x,i.world.y);
        const float hullPixel=max(fwidth(hullPlane.x),fwidth(hullPlane.y));
        const float hullFine=1.-smoothstep(.038,.21,hullPixel);
        const float2 hullGrid=frac(hullPlane*float2(.495,.742)+float2(.50,.23));
        const float2 hullEnds=min(hullGrid,1.-hullGrid);
        const float hullCorner=min(min(hullEnds.x,hullEnds.y),.707*(hullEnds.x+hullEnds.y-.080));
        const float hullLip=1.-smoothstep(.003,.012+.35*hullPixel,abs(hullCorner-.055));
        const float hullBevel=1.-smoothstep(.003,.013+.35*hullPixel,abs(hullCorner-.070));
        const float hullFastener=1.-smoothstep(.011,.019+.24*hullPixel,length((hullEnds-float2(.105,.127))*float2(1.42,1.)));
        // Brushing and light diffusion have different footprints. Keep the
        // authored grain on resolved metal; the material already rolls off via
        // hullFine. Suppress subpixel noise only in the far light spill.
        const float hullGrain=cloudNoise(hullPlane*float2(3.1,42.5));
        const float2 deckRails=hullRails(i.world.z);
        const float hullShine=hullLightSpace.w>.5?
            exp(-1.7*abs(abs(i.world.x)-1.28))*(.54+.46*smoothstep(-.56,.66,cos(1.63*i.world.z+.34))):
            exp(-1.7*railDistance(i.world,deckRails.x))*(.54+.46*deckRails.y);
        const float hullFacing=pow(1.-saturate(abs(dot(n,toward))),3.);
        const float hullFloor=deckN.y>.71?1.:0.;
        float3 hullShade=lit*(.94+.12*hullGrain*hullFine);
        hullShade*=1.-hullFine*(.28*hullLip+.46*hullFastener);
        hullShade+=float3(.071,.108,.118)*hullBevel*hullFine;
        hullShade+=float3(.039,.130,.151)*hullShine*(.16+.84*hullFacing)*hullFloor;
        const float hullRail=exp(-1.4*abs(i.world.y-3.4))*(1.-hullFloor);
        hullShade+=float3(.016,.046,.065)*hullRail+float3(.039,.047,.048)*hullFacing;
        hullShade+=float3(.053,.032,.012)*saturate(shipServices.x)*smoothstep(2.8,6.3,abs(i.world.x))*(1.-hullFloor);
        if(abs(deckEmitter.w)>.001&&hullFloor>.5){
            const float3 offsetLamp=i.world-deckEmitter.xyz;
            const float dLamp=abs(length(offsetLamp.xz)-1.244);
            const float sameDeck=1.-smoothstep(.036,.18,abs(offsetLamp.y));
            const float energy=abs(deckEmitter.w)*sameDeck;
            // No second low-pass on the surface: hullFine already fades the
            // brush detail. Filter the light spill separately on distant panels.
            const float emitterGrain=lerp(.5,hullGrain,hullFine);
            const float spread=exp(-3.04*dLamp)*(.83+.17*emitterGrain);
            const float softCore=exp(-12.4*dLamp);
            hullShade+=deckTint()*energy*(spread*.228+softCore*.29)*(1.-.34*hullLip*hullFine);
        }
        lit=lerp(lit,hullShade,lampMix);
    }
    if(i.material!=2 && i.material!=23 && sunMode.w>.001)
        lit+=saltLanternBounce(i.world,n,lit,0.)*saturate(sunMode.w);
    if(i.material==2||i.material==23)lit=lerp(i.color,float3(1,.98,.85),.15)*1.26;
    if(sunMode.w>1.5){
        lit=lerp(lit,float3(.186,.175,.29),saturate(1-exp(-distance*.0037))*.45);
    }else if(sunMode.w>0){
        float haze=1-exp(-distance*.00539);
        haze+=exp(-abs(i.world.y-2)*.075)*(1-exp(-distance*.0063))*.126;
        float3 flightFog=lerp(lit,float3(.135,.178,.270),1-exp(-distance*.008));
        const float svSkyMask=i.material==15?smoothstep(30.,109.,distance):0.;
        const float3 svAir=lerp(float3(.910,.941,.973),float3(.665,.814,.901),svSkyMask*.75);
        float3 shoreFog=lerp(lit,svAir,saturate(haze*(.89-.12*svSkyMask)));
        lit=lerp(flightFog,shoreFog,saturate(sunMode.w));
    }else lit=lerp(lit,float3(.135,.178,.270),1-exp(-distance*.008));
    return float4(min(lit,1.75),1);
}

// Filter inside a single source cell. Off-sheet samples are transparent,
// including the negative U span used by a reflected pose.
float playerInkAt(float2 st){
    const float2 atlasUV=playerCastUV.xy+saturate(st)*playerCastUV.zw;
    const float coverage=playerOccluder.SampleLevel(linearSampler,atlasUV,0).a;
    return (all(st>=0.)&&all(st<=1.))?coverage:0.;
}
// Invert the projection of the actual upright drawing on the receiver.
// On a grazing light angle blend to the contact proxy instead of dividing
// by a vanishing transverse image width.
// A tangent extrapolated down the entire ramp can intersect the lower
// corridor or the underside of a slab. Match the actual tread tessellation.
float2 actorDeckErrors(float3 pointAt){
    if(contactMeta.w<.5)return float2(0.,0.);
    const float lowerGap=pointAt.y-contactDeck.x;
    if(pointAt.z>contactDeck.z && pointAt.z<contactDeck.w &&
       (pointAt.x<contactLane.x||pointAt.x>contactLane.y))return float2(abs(lowerGap),1.);
    const float section=saturate((pointAt.z-contactDeck.z)/(contactDeck.w-contactDeck.z))*contactLane.z;
    const float lo=floor(section);
    const float2 knots=float2(lo,lo+1.)/contactLane.z;
    const float2 rise=knots*knots*(3.-2.*knots);
    return float2(abs(lowerGap),abs(lowerGap-lerp(rise.x,rise.y,section-lo)*contactDeck.y));
}
float actorSurfaceError(float2 deckErrors,float3 delta,float4 plane){
    if(plane.w>=0.)return abs(delta.y+plane.z-dot(delta.xz,plane.xy));
    return plane.w<-.12?deckErrors.y:deckErrors.x;
}
float actorReceiver(float2 deckErrors,float3 delta,float4 plane){
    // Extrapolate the local bearing surface, not a world-Y slab through
    // the actor. Allow gradual curvature away from the footprint.
    const float residual=actorSurfaceError(deckErrors,delta,plane);
    const float band=plane.w<0.?min(-plane.w,contactLane.w*.7):plane.w+.075*min(2.,dot(delta.xz,delta.xz));
    return 1.-smoothstep(band*.38,band,residual);
}
// Invert the lower-row deformation used by appendWorldCel. The bottom
// band is linear. Keep the blend below the knee; never displace the head.
float crewUnseatY(float rawY,float sideMetres,float tilt,float stature){
    if(rawY>=.30||abs(tilt)<.00001)return rawY;
    const float shift=clamp(sideMetres*tilt,-.22,.22)/stature;
    if(rawY-shift<=.04)return rawY-shift;
    const float guess=rawY-shift*(1.-smoothstep(.04,.30,rawY));
    return rawY-shift*(1.-smoothstep(.04,.30,guess));
}
float castCrewInk(Texture2D celMask,float4 basePos,float4 rectUV,float4 sideData,float4 registration,float4 drape,float4 supportPlane,
                  float3 receiverPos,float2 alongRay,float2 acrossRay,float raySize,float2 deckErrors,float soleTilt){
    const float3 relative=receiverPos-basePos.xyz;
    if(basePos.w<.1||any(abs(relative.xz)>basePos.w*1.92))return 0.;
    const float surfaceWeight=actorReceiver(deckErrors,relative,supportPlane);
    if(surfaceWeight<=0.)return 0.;
    const float across=dot(sideData.xy,acrossRay);
    if(abs(across)<.095)return 0.;
    // Project the same attachment bands as the colour pass, including the
    // raised receiver plane and the short free end visible in the rear pose.
    if(dot(drape,drape)>.00000001){
        const float uDress=dot(relative.xz,acrossRay)/across;
        const float2 alongDress=relative.xz-uDress*sideData.xy;
        const float yDress=crewUnseatY((dot(alongDress,alongRay)/raySize+relative.y-registration.y)/basePos.w,
                                          uDress,soleTilt,basePos.w);
        const float xDress=uDress/basePos.w;
        // Match the standing cel's hair and hem constraints in the deck projection.
        const float loose=smoothstep(.088,.195,abs(xDress));
        const float skirt=registration.w>.5?smoothstep(.038,.086,abs(xDress)):loose;
        const bool profileLock=registration.w>1.5&&registration.w<3.5;
        const float trail=registration.w<2.5?-xDress:xDress;
        const float tailMask=profileLock?
            smoothstep(.073,.109,trail)*smoothstep(.505,.56,yDress)*(1.-smoothstep(.595,.771,yDress)):
            (registration.w>.5&&registration.w<1.5)?
            (1.-smoothstep(.048,.079,abs(xDress)))*smoothstep(.493,.545,yDress)*(1.-smoothstep(.555,.751,yDress)):
            loose*smoothstep(.595,.687,yDress)*(1.-smoothstep(.71,.905,yDress));
        const float hemFree=skirt*smoothstep(.128,.224,yDress)*(1.-smoothstep(.25,.438,yDress));
        receiverPos.xz-=basePos.w*(tailMask*drape.xy+hemFree*drape.zw);
    }
    const float3 rel=receiverPos-basePos.xyz;
    const float sideMetres=dot(rel.xz,acrossRay)/across;
    const float travel=dot(rel.xz-sideData.xy*sideMetres,alongRay)/raySize;
    const float riseT=crewUnseatY((travel+rel.y-registration.y)/basePos.w,sideMetres,soleTilt,basePos.w);
    const float u=registration.x+sideMetres*sideData.z;
    if(travel<-.084||riseT<-.035||riseT>1.055||u<-.04||u>1.04)return 0.;
    const float2 at=float2(u,1.-riseT);
    const float blur=.004+.017*saturate(travel/basePos.w);
    const float2 du=float2(blur*sideData.z*basePos.w,0.);
    const float2 dv=float2(0.,blur);
    const float2 uvBase=rectUV.xy;
    const float2 uvSpan=rectUV.zw;
    const float mid=celMask.SampleLevel(linearSampler,uvBase+saturate(at)*uvSpan,0).a;
    const float sides=celMask.SampleLevel(linearSampler,uvBase+saturate(at+du)*uvSpan,0).a+
                      celMask.SampleLevel(linearSampler,uvBase+saturate(at-du)*uvSpan,0).a;
    const float ends=celMask.SampleLevel(linearSampler,uvBase+saturate(at+dv)*uvSpan,0).a+
                     celMask.SampleLevel(linearSampler,uvBase+saturate(at-dv)*uvSpan,0).a;
    const float reach=smoothstep(-.03,.012,riseT)*(1-smoothstep(.985,1.035,riseT));
    return (.36*mid+.16*(sides+ends))*sideData.w*reach*registration.z*
           surfaceWeight;
}
float playerCastOnGround(float3 receiverPoint,float2 alongRay,float2 acrossRay,float raySize,float2 deckErrors){
    if(playerCastBase.w<.1)return 0.;
    const float3 offsetToSole=receiverPoint-playerCastBase.xyz;
    if(any(abs(offsetToSole.xz)>playerCastBase.w*1.92))return 0.;
    const float across=dot(playerCoatAxes.xy,acrossRay);
    if(abs(across)<.095)return 0.;
    const float confidence=smoothstep(.095,.33,abs(across));
    const float surfaceWeight=actorReceiver(deckErrors,offsetToSole,castPlane[0]);
    if(surfaceWeight<=0.)return 0.;
    // Project through the actual camera-facing sheet. A horizontal atlas
    // unit is not generally a unit perpendicular to the direction of light.
    float lateral=dot(offsetToSole.xz,acrossRay)/across;
    float dropToGround=dot(offsetToSole.xz-lateral*playerCoatAxes.xy,alongRay)/raySize;
    float sheetY=(dropToGround+offsetToSole.y)/playerCastBase.w;
    float sheetX=playerCastFit.x+lateral*playerCastFit.y;
    if(dot(playerCastCoat,playerCastCoat)>.00000001){
        const float2 bend=coatAt((sheetX-playerCastFit.w)/playerCastFit.z,sheetY,playerCastCoat);
        const float2 travel=playerCoatAxes.xy*bend.x+playerCoatAxes.zw*bend.y;
        const float shift=dot(travel,acrossRay)/across;
        sheetX-=shift*playerCastFit.z;
        sheetY-=dot(travel-shift*playerCoatAxes.xy,alongRay)/raySize;
    }
    if(dropToGround<-.10||sheetY<-.045||sheetY>1.06||sheetX<-.13||sheetX>1.13)return 0.;
    const float2 uvCell=float2(sheetX,1.-sheetY);
    // Spread grows with the distance between the blocker and receiver.
    const float softness=.005+.019*saturate(dropToGround/playerCastBase.w);
    const float2 da=float2(softness*playerCastFit.z,0.);
    const float2 db=float2(0.,softness);
    const float2 dc=(da+db)*.68;
    const float2 dd=(da-db)*.68;
    const float inner=playerInkAt(uvCell);
    const float outer=playerInkAt(uvCell+da)+playerInkAt(uvCell-da)+playerInkAt(uvCell+db)+playerInkAt(uvCell-db);
    const float diagonalInk=playerInkAt(uvCell+dc)+playerInkAt(uvCell-dc)+playerInkAt(uvCell+dd)+playerInkAt(uvCell-dd);
    const float opacity=.24*inner+.085*outer+.105*diagonalInk;
    return .91*opacity*surfaceWeight*confidence;
}
float contactDifference(float3 a,float3 b){
    const float3 change=abs(a-b);
    return max(change.x,max(change.y,change.z));
}
// Optional lower-deck observer. All normal shaders pass a constant zero mask.
struct SoleProof92 {float3 disk92;float3 local92;float3 scene92;};
float3 counterfactual92(float3 start92,float mix92,float receiver92,float shadow92,float sole92,out float patch92){
    const float s92=shadow92*receiver92;
    const float3 body92=start92*lerp(float3(1,1,1),float3(.50,.59,.75),mix92*(1.-.62*s92));
    float3 end92=body92*lerp(float3(1,1,1),float3(.35,.395,.474),s92);
    end92*=1.-float3(.48,.42,.31)*sole92*receiver92;
    patch92=contactDifference(body92,end92);
    return end92;
}
float4 meshContactSurface(Pixel i,bool face,out float3 shadowDelta,int focus89,out float3 proof89,
                          uint mask92,out SoleProof92 record92){
    record92.disk92=0.;record92.local92=0.;record92.scene92=0.;
    proof89=float3(0.,0.,0.);
    shadowDelta=float3(0.,0.,0.);
    float4 surface=shadeWorldMesh(i,face);
    const int markCount=(int)contactMeta.x;
    if((markCount==0&&contactMeta.z<.5)||abs(i.normal.y)<.38||i.material==2||i.material==5||i.material==8||
       any(i.world.xz<contactRange.xy)||any(i.world.xz>contactRange.zw))
        return surface;
    float shadow=0;
    float soleOcclusion=0;
    float castShade=0;
    const float2 rayPlan=-sunMode.xz/max(.24,sunMode.y);
    const float rayNorm=max(.12,dot(rayPlan,rayPlan));
    const float2 rayAcross=float2(-rayPlan.y,rayPlan.x)*rsqrt(rayNorm);
    const float2 deckErrors=actorDeckErrors(i.world);
    castShade=playerCastOnGround(i.world,rayPlan,rayAcross,rayNorm,deckErrors);
    float crewShade=0.,selected89=0.,others89=0.;
    if(contactMeta.z>0.5){
        const float ink89=castCrewInk(crewMask0,crewBases[0],crewCrops[0],crewSides[0],crewAnchors[0],crewDrape[0],castPlane[1],i.world,rayPlan,rayAcross,rayNorm,deckErrors,crewSoleTilt[0].x);
        crewShade=max(crewShade,ink89);
        if(focus89==0)selected89=ink89;else others89=max(others89,ink89);
    }
    if(contactMeta.z>1.5){
        const float ink89=castCrewInk(crewMask1,crewBases[1],crewCrops[1],crewSides[1],crewAnchors[1],crewDrape[1],castPlane[2],i.world,rayPlan,rayAcross,rayNorm,deckErrors,crewSoleTilt[0].y);
        crewShade=max(crewShade,ink89);
        if(focus89==1)selected89=ink89;else others89=max(others89,ink89);
    }
    if(contactMeta.z>2.5){
        const float ink89=castCrewInk(crewMask2,crewBases[2],crewCrops[2],crewSides[2],crewAnchors[2],crewDrape[2],castPlane[3],i.world,rayPlan,rayAcross,rayNorm,deckErrors,crewSoleTilt[0].z);
        crewShade=max(crewShade,ink89);
        if(focus89==2)selected89=ink89;else others89=max(others89,ink89);
    }
    if(contactMeta.z>3.5){
        const float ink89=castCrewInk(crewMask3,crewBases[3],crewCrops[3],crewSides[3],crewAnchors[3],crewDrape[3],castPlane[4],i.world,rayPlan,rayAcross,rayNorm,deckErrors,crewSoleTilt[0].w);
        crewShade=max(crewShade,ink89);
        if(focus89==3)selected89=ink89;else others89=max(others89,ink89);
    }
    if(contactMeta.z>4.5){
        const float ink89=castCrewInk(crewMask4,crewBases[4],crewCrops[4],crewSides[4],crewAnchors[4],crewDrape[4],castPlane[5],i.world,rayPlan,rayAcross,rayNorm,deckErrors,crewSoleTilt[1].x);
        crewShade=max(crewShade,ink89);
        if(focus89==4)selected89=ink89;else others89=max(others89,ink89);
    }
    if(contactMeta.z>5.5){
        const float ink89=castCrewInk(crewMask5,crewBases[5],crewCrops[5],crewSides[5],crewAnchors[5],crewDrape[5],castPlane[6],i.world,rayPlan,rayAcross,rayNorm,deckErrors,crewSoleTilt[1].y);
        crewShade=max(crewShade,ink89);
        if(focus89==5)selected89=ink89;else others89=max(others89,ink89);
    }
    if(contactMeta.z>6.5){
        const float ink89=castCrewInk(crewMask6,crewBases[6],crewCrops[6],crewSides[6],crewAnchors[6],crewDrape[6],castPlane[7],i.world,rayPlan,rayAcross,rayNorm,deckErrors,crewSoleTilt[1].z);
        crewShade=max(crewShade,ink89);
        if(focus89==6)selected89=ink89;else others89=max(others89,ink89);
    }
    if(contactMeta.z>7.5){
        const float ink89=castCrewInk(crewMask7,crewBases[7],crewCrops[7],crewSides[7],crewAnchors[7],crewDrape[7],castPlane[8],i.world,rayPlan,rayAcross,rayNorm,deckErrors,crewSoleTilt[1].w);
        crewShade=max(crewShade,ink89);
        if(focus89==7)selected89=ink89;else others89=max(others89,ink89);
    }
    const float receiver=smoothstep(.38,.73,abs(i.normal.y));
    float otherShadow92=0.,otherCore92=0.,roundShadow92=0.,roundCore92=0.;
    [loop] for(int actor=0;actor<markCount;actor++){
        const float4 mark=contactMarks[actor];
        const float3 delta=i.world-mark.xyz;
        const float4 footing=solePlane[actor];
        const float4 groundPlane=float4(footing.xy,0.,footing.w);
        const float rise=actorSurfaceError(deckErrors,delta,groundPlane);
        if(rise<.38&&all(abs(delta.xz)<=mark.w)){
            const float4 metric=soleMetric[actor];
            const float crossSole=dot(delta.xz,metric.xy);
            const float r2=(dot(delta,delta)+crossSole*crossSole*metric.z)/(mark.w*mark.w);
            const float breadth=1-smoothstep(.12,1.0,r2);
            const float contact=1-smoothstep(.025,min(.24,abs(footing.w)),rise);
            const float pressure=contact*contactStrength[actor/4][actor%4];
            // Broad support is diffuse. Planted boots receive a tighter dark core.
            // The alpha projection above already knows which foot is airborne.
            const float sharpness=1.-smoothstep(.39,.83,metric.w>0.?metric.w:mark.w);
            const float pad=exp(-3.85*r2)*(1.-smoothstep(.64,1.,r2));
            soleOcclusion=max(soleOcclusion,pad*pressure*sharpness);
            shadow=max(shadow,lerp(breadth,exp(-2.75*r2)*(1.-smoothstep(.62,1.,r2)),.67)*pressure);
            if(mask92!=0u){
                if((mask92&(1u<<(uint)actor))!=0u){
                    // Same anchor, receiver, pressure, clipping and body cast.
                    // Only the V90 round footprint lacks the V91 metric.
                    const float rr92=dot(delta,delta)/(mark.w*mark.w);
                    const float broad92=1.-smoothstep(.12,1.,rr92);
                    const float pad92=exp(-3.85*rr92)*(1.-smoothstep(.64,1.,rr92));
                    roundCore92=max(roundCore92,pad92*pressure*(1.-smoothstep(.39,.83,mark.w)));
                    roundShadow92=max(roundShadow92,lerp(broad92,exp(-2.75*rr92)*(1.-smoothstep(.62,1.,rr92)),.67)*pressure);
                    if(pressure>0.&&receiver>0.)
                        record92.disk92=max(record92.disk92,float3(rr92<1.?1.:0.,r2<1.?1.:0.,r2<.25?1.:0.));
                }else{
                    otherCore92=max(otherCore92,pad*pressure*sharpness);
                    otherShadow92=max(otherShadow92,lerp(breadth,exp(-2.75*r2)*(1.-smoothstep(.62,1.,r2)),.67)*pressure);
                }
            }
        }
        const float4 bodyFit=actorProjection[actor];
        if(bodyFit.z<.1||any(abs(delta.xz)>bodyFit.z*1.92))continue;
        const float slopeFade=actorReceiver(deckErrors,delta,groundPlane);
        if(slopeFade<=0.)continue;
        // Invert a sun ray at the real receiver position. A rising bank
        // shortens the projection while a falling bank stretches it.
        const float rawHeight=(dot(delta.xz,rayPlan)/rayNorm+delta.y)/bodyFit.z;
        const float2 relative=delta.xz-bodyFit.xy*smoothstep(.045,.54,rawHeight);
        const float rayDrop=dot(relative,rayPlan)/rayNorm;
        const float castT=(rayDrop+delta.y)/bodyFit.z;
        if(castT<-.085||castT>1.09||rayDrop<-.12)continue;
        const float lateral=abs(dot(relative,rayAcross))/bodyFit.z;
        const float penumbra=.016+.049*saturate(rayDrop/bodyFit.z);
        const float hemBand=smoothstep(.094,.205,castT)*(1-smoothstep(.24,.59,castT));
        const float shoulderBand=smoothstep(.56,.74,castT)*(1-smoothstep(.77,.855,castT));
        const float hairBand=smoothstep(.819,.891,castT)*(1-smoothstep(.938,1.022,castT));
        const float castWidth=.041+.045*smoothstep(.14,.34,castT)+.075*hemBand+
                              .043*shoulderBand-.051*smoothstep(.76,.844,castT)+.043*hairBand;
        const float crossFade=1-smoothstep(max(0.,castWidth-penumbra),castWidth+penumbra,lateral);
        const float endFade=smoothstep(-.064,.026,castT)*(1-smoothstep(.957,1.046,castT));
        castShade=max(castShade,crossFade*endFade*slopeFade*bodyFit.w);
    }
    // Fade broad contact with the same slope mask as the sole and cast shadow.
    shadow*=receiver;
    const float3 beforeShadow=surface.rgb;
    float mix92=0.;
    float3 without89=beforeShadow;
    if(max(castShade,crewShade)>.001){
        const float direct=visibility(i.depth,.0018);
        const float skylight=saturate(sunMode.w);
        const float projected=max(castShade*(.28+.72*skylight),crewShade*(.64+.32*skylight));
        const float castMix=receiver*projected*(.28+.72*direct);
        mix92=castMix;
        surface.rgb*=lerp(float3(1,1,1),float3(.50,.59,.75),castMix*(1-.62*shadow));
        // Diagnostic MRT only. Exclude exactly the chosen atlas slot from
        // the winning cast, preserving all other body and sole terms.
        if(focus89>=0&&selected89>0.&&max(castShade,others89)>.001){
            const float altProjected89=max(castShade*(.28+.72*skylight),others89*(.64+.32*skylight));
            const float altMix89=receiver*altProjected89*(.28+.72*direct);
            without89*=lerp(float3(1,1,1),float3(.50,.59,.75),altMix89*(1-.62*shadow));
        }
    }
    const float3 afterCast=surface.rgb;
    surface.rgb*=lerp(float3(1,1,1),float3(.35,.395,.474),shadow);
    surface.rgb*=1.-float3(.48,.42,.31)*soleOcclusion*receiver;
    if(focus89>=0&&selected89>.001&&receiver>0.){
        without89*=lerp(float3(1,1,1),float3(.35,.395,.474),shadow);
        without89*=1.-float3(.48,.42,.31)*soleOcclusion*receiver;
        const float diff89=contactDifference(without89,surface.rgb);
        proof89=float3(1.,diff89>.000001?1.:0.,saturate(diff89));
    }
    shadowDelta=float3(contactDifference(beforeShadow,surface.rgb),
        contactDifference(beforeShadow,afterCast),contactDifference(afterCast,surface.rgb));
    if(mask92!=0u){
        float roundPatch92=0.,basePatch92=0.;
        const float3 base92=counterfactual92(beforeShadow,mix92,receiver,otherShadow92,otherCore92,basePatch92);
        const float3 round92=counterfactual92(beforeShadow,mix92,receiver,max(roundShadow92,otherShadow92),
                                              max(roundCore92,otherCore92),roundPatch92);
        const float newDiff92=contactDifference(surface.rgb,base92);
        const float oldDiff92=contactDifference(round92,base92);
        record92.local92=float3(oldDiff92,newDiff92,newDiff92>.000001?1.:0.);
        record92.scene92=float3(roundPatch92,shadowDelta.z,basePatch92);
    }
    return surface;
}
float4 meshPS(Pixel i,bool face:SV_IsFrontFace):SV_TARGET {
    float3 unusedDelta,unusedProof89;SoleProof92 unused92;
    return meshContactSurface(i,face,unusedDelta,-1,unusedProof89,0u,unused92);
}
// Extra targets are compiled and bound only on a requested readback frame.
// Use the exact scene depth, alpha-to-coverage and translucent cel passes.
struct ContactOutputs {float4 sceneColor:SV_Target0;float4 difference:SV_Target1;};
ContactOutputs contactMeshPS(Pixel i,bool face:SV_IsFrontFace){
    ContactOutputs o;
    float3 change,unusedProof89;SoleProof92 unused92;
    o.sceneColor=meshContactSurface(i,face,change,-1,unusedProof89,0u,unused92);
    o.difference=float4(change,1.);
    return o;
}
ContactOutputs contactCelPS(Pixel i){
    ContactOutputs o;
    o.sceneColor=characterCelPS(i);
    o.difference=float4(0.,0.,0.,o.sceneColor.a);
    return o;
}

// Diagnostic-only. Two shoe candidates are recorded before the CPU clip.
cbuffer NearDeck87 : register(b3) {
    float4 nearPad87[2];
    float4 nearTail87[2];
    float4 focusCast89;
};
struct NearOutputs87 {
    float4 sceneColor:SV_Target0;
    float4 difference:SV_Target1;
    float4 members87:SV_Target2;
    float4 other87:SV_Target3;
    float4 deck87:SV_Target4;
    float4 area92:SV_Target5;
    float4 marginal92:SV_Target6;
    float4 patch92:SV_Target7;
};
NearOutputs87 nearMeshPS87(Pixel i,bool face:SV_IsFrontFace){
    NearOutputs87 o;
    float3 change,proof89;
    const int focus89=focusCast89.x>.5?(int)focusCast89.y:-1;
    SoleProof92 record92;
    o.sceneColor=meshContactSurface(i,face,change,focus89,proof89,(uint)focusCast89.z,record92);
    o.area92=float4(record92.disk92,1.);
    o.marginal92=float4(record92.local92,1.);
    o.patch92=float4(record92.scene92,1.);
    o.difference=float4(change,1.);
    o.members87=float4(0.,0.,0.,1.);
    o.other87=o.members87;
    if(focusCast89.x>.5){o.deck87=float4(proof89,1.);return o;}
    // Record visible support candidates on the lower deck independently of
    // mark submission. These channels are not per-actor shadow contributions.
    float3 support87=float3(0.,0.,0.);
    [unroll] for(int k87=0;k87<2;++k87){
        const float4 foot87=nearPad87[k87];
        const float4 tail87=nearTail87[k87];
        if(foot87.w<=0.||abs(i.world.y-foot87.y)>.10||abs(i.normal.y)<.38||
           i.material==2||i.material==5||i.material==8)continue;
        float2 q87=i.world.xz-foot87.xz;
        float2 arm87=tail87.xz-foot87.xz;

        if(dot(q87,q87)<=foot87.w*foot87.w)support87.r=1.;
        // Intersect each visible lower-deck pixel with the swept square,
        // including both ends. The two extents are independent.
        const float2 safeArm87=float2(abs(arm87.x)<.000001?.000001:arm87.x,
                                      abs(arm87.y)<.000001?.000001:arm87.y);
        const float2 t087=(q87-tail87.w)/safeArm87;
        const float2 t187=(q87+tail87.w)/safeArm87;
        const float2 entry87=min(t087,t187),exit87=max(t087,t187);
        if(tail87.w>0.&&max(0.,max(entry87.x,entry87.y))<=min(1.,min(exit87.x,exit87.y)))support87.g=1.;
        support87.b=1.;
    }
    o.deck87=float4(support87,1.);
    return o;
}
NearOutputs87 nearCelPS87(Pixel i){
    NearOutputs87 o;
    const float id87=i.material;
    Pixel original87=i;
    if(id87>=920.&&id87<=924.)original87.material=92.;
    o.sceneColor=characterCelPS(original87);
    const float a87=o.sceneColor.a;
    const float lin87=id87==920.0 ? 1.:0.;
    o.members87=float4(lin87,lin87*(i.color.z<=.04?1.:0.),id87==924.0 ? 1.:0.,a87);
    o.other87=float4(id87==921.0 ? 1.:0.,id87==922.0 ? 1.:0.,id87==923.0 ? 1.:0.,a87);
    o.deck87=float4(0.,0.,0.,a87);
    o.area92=o.deck87;o.marginal92=o.deck87;o.patch92=o.deck87;
    o.difference=float4(0.,0.,0.,o.sceneColor.a);
    return o;
}

float3 spill(float3 c){
    float top=max(c.r,max(c.g,c.b));
    return c*(max(0,top-.85)/max(.001,top));
}
float4 finishPS(Screen i):SV_TARGET{
    float2 uv=i.p.xy/ctl.yz,px=1/ctl.yz;
    float3 base=sceneColor.Sample(linearSampler,uv).rgb;
    float3 bloom=0;
    const float2 taps[8]={float2(4,0),float2(-4,0),float2(0,4),float2(0,-4),
       float2(7,7),float2(-7,7),float2(7,-7),float2(-7,-7)};
    const bool compactBloom=ctl.x>1.5;
    const float axisWeight=compactBloom?.25:.15;
    [unroll]for(int j=0;j<4;j++)
        bloom+=spill(sceneColor.SampleLevel(linearSampler,uv+taps[j]*px,0).rgb)*axisWeight;
    [branch]if(!compactBloom){
        [unroll]for(int k=4;k<8;k++)
            bloom+=spill(sceneColor.SampleLevel(linearSampler,uv+taps[k]*px,0).rgb)*.10;
    }
    float3 c=base+bloom*.40;
    float luma=dot(c,float3(.2126,.7152,.0722));
    c=lerp(luma.xxx,c,1.15);
    c+=float3(-.007,-.003,.012)*(1-smoothstep(.11,.52,luma));
    c+=float3(.012,.007,-.005)*smoothstep(.57,.88,luma);
    c=lerp(c,c*float3(.72,.80,.94)+float3(.023,.035,.061),coastWeather.x);
    c=lerp(c,c*float3(1.10,1.035,.946)+float3(.033,.018,.009),coastWeather.y);
    c=lerp(c,c*float3(.68,.86,1.05)+float3(.026,.037,.061),coastWeather.z);
    const float3 dark=1-saturate(c);
    c=c*gradeGain.rgb+gradeLift.rgb*dark*dark;
    return float4(saturate(c),1);
}
)SHADER";

class Renderer {
    struct MeshTile{
        V low,high;
        UINT start=0,count=0;
        bool hasArchiveMast=false;
    };
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain> swap;
    struct GpuTimestampPair{ComPtr<ID3D11Query> begin,end;};
    ComPtr<ID3D11Query> gpuTimingRange;
    std::vector<GpuTimestampPair> gpuTimingPairs;
    unsigned gpuTimingPresents=0;
    double lastPresentBlockMs=0.,voyageArtPreparationMs=0.;
    struct ArtPreparationCounts{
        unsigned atlasDecodes=0,worldTextures=0,gradedBitmaps=0;
        unsigned lastAtlasResource=0,lastGradedResource=0;
    };
    ArtPreparationCounts artPrepared;
    ComPtr<ID3D11Texture2D> back,scene,msaa,depth,shadow;
    ComPtr<ID3D11RenderTargetView> output,finalOutput;
    ComPtr<ID3D11DepthStencilView> depthView,shadowView;
    ComPtr<ID3D11ShaderResourceView> shadowRead,sceneRead;
    ComPtr<ID3D11SamplerState> shadowSampler,postSampler;
    ComPtr<ID3D11VertexShader> meshVS,skyVS,shadowVS;
    ComPtr<ID3D11PixelShader> meshPS,skyPS,finishPS,characterCelPS;
    ComPtr<ID3D11PixelShader> diagnosticMeshPS,diagnosticCelPS;
    ComPtr<ID3D11Texture2D> diagnosticMask,diagnosticResolved,diagnosticRead;
    ComPtr<ID3D11RenderTargetView> diagnosticTarget;
    struct ShadowPixelCounts{unsigned width=0,height=0,changed=0,cast=0,patch=0;};
    ShadowPixelCounts shadowPixelCounts{};
    std::array<ComPtr<ID3D11Texture2D>,3> nearMask87;
    std::array<ComPtr<ID3D11RenderTargetView>,3> nearTarget87;
    ComPtr<ID3D11PixelShader> observedMesh87,observedCel87;
    ComPtr<ID3D11Buffer> nearConstant87;
    std::array<unsigned,9> nearCount87{};
    unsigned nearFeet87=0;
    struct SoleAudit92{
        unsigned slots=0,stages=0;
        std::array<std::array<unsigned,9>,4> count{};
        std::array<std::array<unsigned,5>,2> overlap{};
    };
    SoleAudit92 soleAudit92{};
    std::array<ComPtr<ID3D11Texture2D>,3> soleMask92;
    std::array<ComPtr<ID3D11RenderTargetView>,3> soleTarget92;
    std::vector<BYTE> deckFoot92;
    void captureSoles92(unsigned stage92){
        if(!inspectActorShadowPixels||!inspectNear87||probeMember92<0)return;
        if(stage92!=soleAudit92.stages||stage92>=4u)throw std::runtime_error("Unexpected sole probe stage");
        context->OMSetRenderTargets(0,nullptr,nullptr);
        D3D11_TEXTURE2D_DESC desc92{};
        diagnosticRead->GetDesc(&desc92);
        if(stage92==0u)deckFoot92.assign(size_t(desc92.Width)*desc92.Height,0);
        for(size_t k92=0;k92<soleMask92.size();++k92){
            if(samples>1)context->ResolveSubresource(diagnosticResolved.Get(),0,soleMask92[k92].Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM);
            context->CopyResource(diagnosticRead.Get(),samples>1?diagnosticResolved.Get():soleMask92[k92].Get());
            D3D11_MAPPED_SUBRESOURCE bits92{};
            must(context->Map(diagnosticRead.Get(),0,D3D11_MAP_READ,0,&bits92),"Read isolated sole channels");
            for(UINT y92=0;y92<desc92.Height;++y92){
                const auto* px92=static_cast<const BYTE*>(bits92.pData)+size_t(y92)*bits92.RowPitch;
                for(UINT x92=0;x92<desc92.Width;++x92,px92+=4){
                    for(size_t c92=0;c92<3;++c92)
                        soleAudit92.count[stage92][3*k92+c92]+=unsigned(px92[c92]!=0);
                    if(stage92==0u&&k92==0u)
                        deckFoot92[size_t(y92)*desc92.Width+x92]=BYTE((px92[0]?1u:0u)|(px92[1]?2u:0u));
                }
            }
            context->Unmap(diagnosticRead.Get(),0);
        }
        ++soleAudit92.stages;
        if(stage92<3u){
            ID3D11RenderTargetView* resume92[]={output.Get(),diagnosticTarget.Get(),nearTarget87[0].Get(),nearTarget87[1].Get(),
                nearTarget87[2].Get(),soleTarget92[0].Get(),soleTarget92[1].Get(),soleTarget92[2].Get()};
            context->OMSetRenderTargets(8,resume92,depthView.Get());
        }
    }
    void beginShadowObservation(V origin87){
        if(!diagnosticMeshPS){
            const auto meshCode=compile("contactMeshPS","ps_5_0");
            const auto celCode=compile("contactCelPS","ps_5_0");
            must(device->CreatePixelShader(meshCode->GetBufferPointer(),meshCode->GetBufferSize(),nullptr,&diagnosticMeshPS),"Shadow observation mesh shader");
            must(device->CreatePixelShader(celCode->GetBufferPointer(),celCode->GetBufferSize(),nullptr,&diagnosticCelPS),"Shadow observation cel shader");
        }
        D3D11_TEXTURE2D_DESC current{},wanted{};
        if(diagnosticMask)diagnosticMask->GetDesc(&current);
        scene->GetDesc(&wanted);
        if(current.Width!=wanted.Width||current.Height!=wanted.Height||current.SampleDesc.Count!=samples){
            nearMask87={};nearTarget87={};
            soleMask92={};soleTarget92={};
            diagnosticTarget.Reset();diagnosticMask.Reset();diagnosticResolved.Reset();diagnosticRead.Reset();
            wanted.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
            wanted.SampleDesc.Count=samples;wanted.BindFlags=D3D11_BIND_RENDER_TARGET;
            must(device->CreateTexture2D(&wanted,nullptr,&diagnosticMask),"Shadow observation buffer");
            must(device->CreateRenderTargetView(diagnosticMask.Get(),nullptr,&diagnosticTarget),"Shadow observation target");
            wanted.SampleDesc.Count=1;
            if(samples>1)must(device->CreateTexture2D(&wanted,nullptr,&diagnosticResolved),"Resolve shadow observation");
            wanted.Usage=D3D11_USAGE_STAGING;wanted.BindFlags=0;wanted.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            must(device->CreateTexture2D(&wanted,nullptr,&diagnosticRead),"Read shadow observation");
        }
        const float clearDelta[4]={};
        context->ClearRenderTargetView(diagnosticTarget.Get(),clearDelta);
        ID3D11RenderTargetView* targets[]={output.Get(),diagnosticTarget.Get(),nullptr,nullptr,nullptr,nullptr,nullptr,nullptr};
        if(!inspectNear87){
            context->OMSetRenderTargets(2,targets,depthView.Get());
            return;
        }
        if(!observedMesh87){
            const auto mesh87=compile("nearMeshPS87","ps_5_0");
            const auto cel87=compile("nearCelPS87","ps_5_0");
            must(device->CreatePixelShader(mesh87->GetBufferPointer(),mesh87->GetBufferSize(),nullptr,&observedMesh87),"Near deck mesh shader");
            must(device->CreatePixelShader(cel87->GetBufferPointer(),cel87->GetBufferSize(),nullptr,&observedCel87),"Near deck cel shader");
        }
        std::array<XMFLOAT4,5> nearData87{};
        nearData87[4]={inspectCheng89?1.f:0.f,static_cast<float>(actorFeet[4].castSlot),0.f,0.f};
        if(probeMember92>=0){
            if(probeMember92>=4||inspectCheng89)throw std::runtime_error("Invalid actor mask selection");
            soleAudit92={};
            // Only a live registered walking sheet changed between V90 and V91.
            // Preserve all non-shoe contacts and all other actors.
            const int view92=actorFeet[probeMember92+1].sector;
            const bool stride92=(crewInkStrideMask&(1u<<probeMember92))!=0u&&
                view92>=2&&view92<static_cast<int>(CrewWalkViewCount);
            unsigned slot92=0;
            for(const auto& mark92:contactMarks){
                if(!mark92.submitted)continue;
                if(slot92>=24u)throw std::runtime_error("Sole probe cannot encode all contacts");
                const std::string_view label92=mark92.kind;
                if(stride92&&mark92.actor==probeMember92&&(label92=="single"||label92=="first"||label92=="second"))
                    soleAudit92.slots|=1u<<slot92;
                ++slot92;
            }
            nearData87[4].z=static_cast<float>(soleAudit92.slots); // All 24 bits exact.
            diagnosticMask->GetDesc(&wanted);
            for(size_t k92=0;k92<soleMask92.size();++k92){
                if(!soleTarget92[k92]){
                    must(device->CreateTexture2D(&wanted,nullptr,&soleMask92[k92]),"Isolated sole texture");
                    must(device->CreateRenderTargetView(soleMask92[k92].Get(),nullptr,&soleTarget92[k92]),"Isolated sole target");
                }
                targets[5+k92]=soleTarget92[k92].Get();
                context->ClearRenderTargetView(targets[5+k92],clearDelta);
            }
        }
        nearFeet87=0;
        nearCount87={};
        linInkSum93=0;
        xuInkSum94=0;
        {
            diagnosticMask->GetDesc(&wanted);
            for(size_t k87=0;k87<nearMask87.size();++k87){
                if(!nearTarget87[k87]){
                    must(device->CreateTexture2D(&wanted,nullptr,&nearMask87[k87]),"Near deck target texture");
                    must(device->CreateRenderTargetView(nearMask87[k87].Get(),nullptr,&nearTarget87[k87]),"Near deck target");
                }
                targets[2+k87]=nearTarget87[k87].Get();
                context->ClearRenderTargetView(targets[2+k87],clearDelta);
            }
            for(const auto& m87:contactMarks){
                const std::string_view kind87=m87.kind;
                if(m87.actor!=0||(kind87!="first"&&kind87!="second"&&kind87!="single"))continue;
                if(nearFeet87>=2)throw std::runtime_error("Unexpected additional Lin shoe candidate");
                const V pad87=origin87+m87.center;
                const V end87=origin87+m87.castEnd;
                nearData87[nearFeet87]={pad87.x,pad87.y,pad87.z,m87.radius};
                nearData87[nearFeet87+2]={end87.x,end87.y,end87.z,m87.castWidth};
                ++nearFeet87;
            }
        }
        if(!nearConstant87){
            D3D11_BUFFER_DESC cb87{};
            cb87.ByteWidth=static_cast<UINT>(sizeof(nearData87));
            cb87.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
            must(device->CreateBuffer(&cb87,nullptr,&nearConstant87),"Near deck constants");
        }
        context->UpdateSubresource(nearConstant87.Get(),0,nullptr,nearData87.data(),0,0);
        context->PSSetConstantBuffers(3,1,nearConstant87.GetAddressOf());
        context->OMSetRenderTargets(probeMember92>=0?8u:5u,targets,depthView.Get());
    }
    void endShadowObservation(){
        if(samples>1)context->ResolveSubresource(diagnosticResolved.Get(),0,diagnosticMask.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM);
        context->CopyResource(diagnosticRead.Get(),samples>1?diagnosticResolved.Get():diagnosticMask.Get());
        D3D11_TEXTURE2D_DESC desc{};
        diagnosticRead->GetDesc(&desc);
        D3D11_MAPPED_SUBRESOURCE bits{};
        must(context->Map(diagnosticRead.Get(),0,D3D11_MAP_READ,0,&bits),"Map shadow observation");
        shadowPixelCounts.width=desc.Width;shadowPixelCounts.height=desc.Height;
        for(UINT row=0;row<desc.Height;++row){
            const auto* px=static_cast<const BYTE*>(bits.pData)+size_t(row)*bits.RowPitch;
            for(UINT column=0;column<desc.Width;++column,px+=4){
                shadowPixelCounts.changed+=unsigned(px[0]!=0);
                shadowPixelCounts.cast+=unsigned(px[1]!=0);
                shadowPixelCounts.patch+=unsigned(px[2]!=0);
            }
        }
        context->Unmap(diagnosticRead.Get(),0);
        if(!inspectNear87)return;
        for(size_t k87=0;k87<nearMask87.size();++k87){
            if(samples>1)context->ResolveSubresource(diagnosticResolved.Get(),0,nearMask87[k87].Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM);
            context->CopyResource(diagnosticRead.Get(),samples>1?diagnosticResolved.Get():nearMask87[k87].Get());
            must(context->Map(diagnosticRead.Get(),0,D3D11_MAP_READ,0,&bits),"Read near masks");
            for(UINT y87=0;y87<desc.Height;++y87){
                const auto* bytes87=static_cast<const BYTE*>(bits.pData)+size_t(y87)*bits.RowPitch;
                for(UINT x87=0;x87<desc.Width;++x87,bytes87+=4){
                    for(size_t c87=0;c87<3;++c87)nearCount87[3*k87+c87]+=unsigned(bytes87[c87]!=0);
                    if(k87==0u)linInkSum93+=bytes87[0];
                    else if(k87==1u)xuInkSum94+=bytes87[0];
                    if(probeMember92>=0&&soleAudit92.stages==4u&&k87<2u){
                        const BYTE footprint92=deckFoot92[size_t(y87)*desc.Width+x87];
                        if(!footprint92)continue;
                        for(size_t shape92=0;shape92<2;++shape92){
                            if(!(footprint92&(1u<<shape92)))continue;
                            auto& overlap92=soleAudit92.overlap[shape92];
                            if(k87==0u){
                                overlap92[0]+=unsigned(bytes87[2]!=0); // hero
                                overlap92[1]+=unsigned(bytes87[0]!=0); // Lin
                            }else for(size_t ch92=0;ch92<3;++ch92)overlap92[ch92+2]+=unsigned(bytes87[ch92]!=0);
                        }
                    }
                }
            }
            context->Unmap(diagnosticRead.Get(),0);
        }
        ID3D11Buffer* clear87=nullptr;
        context->PSSetConstantBuffers(3,1,&clear87);
    }
    ComPtr<ID3D11BlendState> celCoverage,celTransparency;
    ComPtr<ID3D11Buffer> celQuad;
    // Stream complete clusters in a larger dynamic batch, still bounded on dense slopes.
    static constexpr UINT WorldCelCapacity=6u*2048u;
    static constexpr size_t CrewWalkViewCount=8;
    static constexpr size_t CrewWalkMemberCount=4;
    std::array<std::array<unsigned,CrewWalkMemberCount>,CrewWalkViewCount> crewPoseSelections{},crewGroundedSelections{};
    std::array<unsigned,CrewWalkMemberCount> crewStandingSelections{};
    struct CrewFramingSample{
        float relativeSize=0.f,opacity=0.f;
        bool inFrame=false;
    };
    bool traceCrewFraming=false;
    ComPtr<ID3D11Buffer> crewSightConstants;
    int sightReviewMode=0;
    unsigned bootContactCount=0;
    V heroInkSupport{},heroShadowSupport{};
    struct ActorFooting{
        bool submitted=false,occluded=false;
        float opacity=0.f;
        V foot{};
        float support=0.f;
        float rise87=0.f,depth87=0.f,relativeSize87=0.f;
        bool nearSight87=false;
        // Frame-local values from the submitted follower cel and bound shadow buffer.
        int aspect=-1,sector=-1,sheet=-1,cell=-1,castSlot=-1;
        float gradeX=0.f,gradeZ=0.f,castTilt=0.f,sideX=0.f,sideZ=0.f;
    };
    std::array<ActorFooting,5> actorFeet{};
    int heroStrideCell=-1;
    bool heroShadeBound=false;
    std::array<CrewFramingSample,4> crewFraming{};
    bool playerCelDrawn=false,crewCelsDrawn=false,shoreCelsDrawn=false;
    V archiveReader131{};bool archiveDepth131=false;
    ComPtr<ID3D11RasterizerState> raster,shadowRaster;
    ComPtr<ID3D11DepthStencilState> depthOn,depthOff,depthRead;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11Buffer> uniform,ship,shore,dawn,archive,grass,contactUniform;
    struct ContactShadowData{
        std::array<XMFLOAT4,24> marks{};
        std::array<std::array<float,4>,6> strength{};
        XMFLOAT4 range{},meta{};
        std::array<XMFLOAT4,Game::WaterStepCapacity> water{};
        std::array<XMFLOAT4,24> projection{};
        XMFLOAT4 playerCastBase{},playerCastUV{},playerCastFit{};
        XMFLOAT4 playerCastCoat{},playerCoatAxes{};
        std::array<XMFLOAT4,8> crewBases{},crewCrops{},crewSides{},crewAnchors{};
        std::array<XMFLOAT4,8> crewDrape{};
        std::array<XMFLOAT4,24> soleMetric{};
        std::array<XMFLOAT4,24> solePlane{};
        std::array<XMFLOAT4,9> castPlane{};
        XMFLOAT4 contactDeck{},contactLane{};
        std::array<std::array<float,4>,2> crewSoleTilt{};
    };
    UINT shipSize=0,shoreSize=0,dawnSize=0,archiveSize=0,grassSize=0,samples=1;
    ComPtr<ID3D11Buffer> shipRamp,shipLookout,shipGangway,shipExterior,dawnFerryTerrain;
    ComPtr<ID3D11Buffer> bridgeMeridian;
    UINT bridgeMeridianCount=0;
    ComPtr<ID3D11Buffer> bridgeGuides;
    UINT bridgeGuideCount=0;
    bool bridgeGuidesDrawn=false;
    bool captureBareDeckhead=false;
    bool captureBaseInk=false;
    bool captureUnlitTrail=false;
    int pearlReviewMode=0; // Transit capture only. 1 fixed rails, 2 Lin at rest.
    ComPtr<ID3D11Buffer> courseArch;
    UINT courseArchSize=0;
    UINT shipRampSize=0,shipLookoutSize=0,shipGangwaySize=0,shipExteriorSize=0,dawnFerryTerrainSize=0;
    bool shipExteriorDrawn=false;
    std::array<ComPtr<ID3D11Buffer>,4> bulkheads;
    std::array<UINT,4> bulkheadSizes{};
    bool shipGatesDrawn=false,shipStationsDrawn=false,shoreLandmarksDrawn=false,tidePostDrawn=false;
    ComPtr<ID3D11Buffer> tidePost;
    UINT tidePostSize=0;
    ComPtr<ID3D11Buffer> vaultInlays;
    UINT vaultInlayCount=0;
    ComPtr<ID3D11Buffer> clockGate;
    UINT clockGateCount=0;
    bool inlaysDrawn=false;
    ComPtr<ID3D11Buffer> shipForeShutter;
    UINT shipForeShutterSize=0;
    bool foreHatchSampled=false,foreHatchWasOpen=false;
    float foreHatchChangedAt=0.f,foreHatchProgress=0.f;
    std::array<ComPtr<ID3D11Buffer>,4> shoreRadioBodies;
    std::array<UINT,4> shoreRadioSizes{};
    bool shoreRadiosDrawn=false;
    struct ArrivalDraw{
        bool submitted=false,fallback=false,projected=false,blocked=false;
        UINT vertices=0,detailVertices=0,state=0;
        int material=0;
        V anchor{};
        float distance=0.f,screenX=0.f,screenY=0.f;
    };
    std::array<ArrivalDraw,3> arrivals{};
    std::array<UINT,3> arrivalDetails{};
    void recordArrival(int id,UINT count,V anchor,float range,unsigned state){
        auto& entry=arrivals[id];
        entry.submitted=count!=0;
        entry.vertices=count;
        entry.detailVertices=arrivalDetails[id];
        entry.material=130+id;
        entry.anchor=anchor;
        entry.distance=range;
        entry.state=state;
    }
    ComPtr<ID3D11Buffer> liftShaft, liftPlatform, archiveLiftTerrain;
    UINT liftShaftSize=0,archiveLiftTerrainSize=0;
    Mesh liftPlatformLocal;
    static constexpr unsigned flowerSteps138=24;
    std::array<ComPtr<ID3D11Buffer>,flowerSteps138+3> dawnGardenState138;
    std::array<UINT,flowerSteps138+3> dawnGardenSize138{};
    std::vector<MeshTile> shoreTiles,dawnTiles,archiveTiles,grassTiles;
    int shadowChapter=0;
    float grassFraction=1.f;
    double frameSum=0;
    int frameCount=0;
    bool hardware=false;
    ComPtr<ID2D1Factory> d2d;
    ComPtr<IDWriteFactory> textFactory;
    std::wstring bodyTypeface=L"Microsoft YaHei UI",headingTypeface=L"Microsoft YaHei UI";
    void chooseUiTypefaces(){
        ComPtr<IDWriteFontCollection> collection;
        if(FAILED(textFactory->GetSystemFontCollection(collection.GetAddressOf())))return;
        const auto supports=[&](const wchar_t* name){
            UINT32 index=0;
            BOOL found=FALSE;
            return SUCCEEDED(collection->FindFamilyName(name,&index,&found))&&found;
        };
        if(supports(L"Noto Sans SC"))bodyTypeface=L"Noto Sans SC";
        else if(supports(L"Source Han Sans SC"))bodyTypeface=L"Source Han Sans SC";
        else if(supports(L"Microsoft YaHei UI"))bodyTypeface=L"Microsoft YaHei UI";
        else if(supports(L"DengXian"))bodyTypeface=L"DengXian";
        if(supports(L"Noto Serif SC"))headingTypeface=L"Noto Serif SC";
        else if(supports(L"Source Han Serif SC"))headingTypeface=L"Source Han Serif SC";
        else if(supports(L"SimSun"))headingTypeface=L"SimSun";
        else headingTypeface=bodyTypeface;
    }
    ComPtr<ID2D1RenderTarget> overlay;
    ComPtr<ID2D1SolidColorBrush> brush;
    ComPtr<ID2D1BitmapBrush> bridgePaneBrush145;
    struct FadeSlot {
        std::array<float,5> stops{};
        ComPtr<ID2D1LinearGradientBrush> stroke;
    };
    std::array<FadeSlot,24> fades{};
    size_t fadeCursor=0;
    struct CachedTextLayout {
        std::wstring text;
        float width=0,height=0,size=0;
        bool bold=false,center=false;
        ComPtr<IDWriteTextLayout> layout;
        bool heading=false;
    };
    unsigned long long crownUses100=0,crownBuilds100=0;
    // Six route rows alone need up to eighteen independent clips.
    // Give the map, legends and settings room without an unbounded cache.
    std::array<CachedTextLayout,64> cachedTextLayouts;
    size_t nextTextLayout=0;
    std::array<ComPtr<ID2D1Bitmap>,2> saltRelief;
    // Two scale-independent contour pens for each geographic extent.
    // The ship link extends the chart south, not merely its marker bounds.
    std::array<std::array<ComPtr<ID2D1PathGeometry>,2>,2> contours106{};
    std::array<bool,2> deferContours106{};
    ComPtr<ID2D1Bitmap> nearby98;
    std::array<BYTE,36*36*4> nearbyPixels98{};
    bool reliefDeferred98=false;
    unsigned nearbyDraws98=0,nearbyUploads98=0,nearbyFallbacks98=0;
    bool reliefPrepared98=false;
    // Keep CPU rows independent from D2D targets. A resize invalidates
    // saltRelief above, but neither map has to be sampled again.
    struct SaltRaster91 {
        static constexpr UINT columns=264,rows=236;
        UINT complete=0;
        std::vector<BYTE> pixels;
        void advance(bool harbor,UINT limit){
            const UINT end=std::min(rows,complete+limit);
            if(complete>=end)return;
            if(pixels.empty())pixels.resize(size_t(columns)*rows*4);
            for(;complete<end;++complete){
                const UINT row=complete;
                for(UINT col=0;col<columns;col++){
                    const float px=mix(harbor?HarborWestLimit:-106.f,harbor?HarborChartEast:106.f,(col+.5f)/columns);
                    const float pz=mix(harbor?HarborNorth:135.f,harbor?HarborSouth:-56.f,(row+.5f)/rows);
                    const float altitude=terrain(px,pz);
                    const V water=mix(rgb(43,86,116),rgb(94,146,153),smooth((altitude+4)/5.f));
                    const V soil=mix(mix(rgb(141,170,140),rgb(195,191,146),smooth(altitude/23)),
                        rgb(228,214,181),smooth((altitude-20)/31));
                    const V color=mix(mix(water,soil,smooth((altitude-WATER+.20f)*2.5f)),
                        rgb(209,165,106),shoreTrail(px,pz)*.65f);
                    const size_t i=(size_t(row)*columns+col)*4;
                    pixels[i]=BYTE(sat(color.z)*255.f);pixels[i+1]=BYTE(sat(color.y)*255.f);
                    pixels[i+2]=BYTE(sat(color.x)*255.f);pixels[i+3]=255;
                }
            }
        }
    };
    std::array<SaltRaster91,2> saltRaster91{};
    std::vector<std::pair<int,ComPtr<IDWriteTextFormat>>> fonts;
    std::unordered_map<const char*,ComPtr<ID2D1PathGeometry>> curves;
    std::unordered_map<Picture,Atlas> pictures;
    MovieDecoder coastMovie;
    std::shared_ptr<const MovieFrame> coastUploaded;
    ComPtr<ID2D1Bitmap> coastBitmap;
    std::shared_ptr<const MovieFrame> presentationUploaded;
    ComPtr<ID2D1Bitmap> presentationBitmap;
    XMMATRIX viewProj=XMMatrixIdentity();
    V cameraEye{};
    int cameraChapter=0;
    int worldArtChapter=0;
    bool scenicView=false,playLayerDepth=false;
    HWND window=nullptr;
    D3D11_VIEWPORT viewport{},sceneViewport{};
    static ComPtr<ID3DBlob> compile(const char* name,const char* profile){
        ComPtr<ID3DBlob> code,errors;
        HRESULT hr=D3DCompile(shading,strlen(shading),nullptr,nullptr,nullptr,name,profile,D3DCOMPILE_ENABLE_STRICTNESS|D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);
        if(FAILED(hr)&&errors)throw std::runtime_error(static_cast<char*>(errors->GetBufferPointer()));
        must(hr,name);return code;
    }
    ComPtr<ID3D11Buffer> staticBuffer(const Mesh& m,UINT& size){
        ComPtr<ID3D11Buffer> buf;
        size=static_cast<UINT>(m.vertices.size());
        D3D11_BUFFER_DESC desc{};desc.ByteWidth=size*sizeof(Vertex);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=m.vertices.data();
        must(device->CreateBuffer(&desc,&data,&buf),"Static geometry");return buf;
    }
    static Mesh tileMesh(const Mesh& source,std::vector<MeshTile>& tiles){
        constexpr int columns=18,rows=18;
        std::array<Mesh,columns*rows> groups;
        for(size_t i=0;i<source.vertices.size();i+=3){
            const V at=(source.vertices[i].pos+source.vertices[i+1].pos+source.vertices[i+2].pos)*(1.f/3);
            const int x=std::clamp(int((at.x+160.f)/20.f),0,columns-1);
            const int z=std::clamp(int((at.z+100.f)/20.f),0,rows-1);
            auto& vertices=groups[z*columns+x].vertices;
            vertices.insert(vertices.end(),source.vertices.begin()+i,source.vertices.begin()+i+3);
        }
        Mesh mesh;
        mesh.vertices.reserve(source.vertices.size());
        for(const auto& group:groups){
            if(group.vertices.empty())continue;
            V low=group.vertices.front().pos,high=low;
            bool hasArchiveMast=false;
            for(const Vertex& v:group.vertices){
                if(v.material>=111&&v.material<=115)hasArchiveMast=true;
                low={std::min(low.x,v.pos.x),std::min(low.y,v.pos.y),std::min(low.z,v.pos.z)};
                high={std::max(high.x,v.pos.x),std::max(high.y,v.pos.y),std::max(high.z,v.pos.z)};
            }
            const V pad{.4f,.1f,.4f};
            tiles.push_back({low-pad,high+pad,static_cast<UINT>(mesh.vertices.size()),static_cast<UINT>(group.vertices.size()),hasArchiveMast});
            mesh.vertices.insert(mesh.vertices.end(),group.vertices.begin(),group.vertices.end());
        }
        return mesh;
    }
    void bindDraw(ID3D11Buffer* buf,UINT count){
        if(!count)return;
        UINT stride=sizeof(Vertex),offset=0;
        context->IASetVertexBuffers(0,1,&buf,&stride,&offset);context->Draw(count,0);
    }
    void drawVisibleTiles(ID3D11Buffer* buffer,const std::vector<MeshTile>& tiles,float fraction=1.f,bool* mastDraw=nullptr){
        UINT stride=sizeof(Vertex),offset=0;
        context->IASetVertexBuffers(0,1,&buffer,&stride,&offset);
        const XMMATRIX columns=XMMatrixTranspose(viewProj);
        const XMVECTOR planes[]={
            XMVectorAdd(columns.r[3],columns.r[0]),XMVectorSubtract(columns.r[3],columns.r[0]),
            XMVectorAdd(columns.r[3],columns.r[1]),XMVectorSubtract(columns.r[3],columns.r[1]),
            columns.r[2],XMVectorSubtract(columns.r[3],columns.r[2])
        };
        XMVECTOR normalMagnitudes[6]{};
        for(int i=0;i<6;i++)normalMagnitudes[i]=XMVectorAbs(planes[i]);
        UINT first=0,pending=0;
        bool mastVisible=false;
        for(const MeshTile& tile:tiles){
            const XMVECTOR center=xm((tile.low+tile.high)*.5f,1.f);
            const XMVECTOR extents=xm((tile.high-tile.low)*.5f);
            bool visible=true;
            for(int i=0;i<6;i++){
                const float distance=XMVectorGetX(XMVector4Dot(planes[i],center));
                const float reach=XMVectorGetX(XMVector3Dot(normalMagnitudes[i],extents));
                if(distance+reach<-.0001f){visible=false;break;}
            }
            if(!visible)continue;
            const UINT count=static_cast<UINT>(tile.count*fraction)/3*3;
            if(!count)continue;
            if(mastDraw&&tile.hasArchiveMast)mastVisible=true;
            if(pending&&first+pending==tile.start)pending+=count;
            else{
                if(pending)context->Draw(pending,first);
                first=tile.start;pending=count;
            }
        }
        if(pending)context->Draw(pending,first);
        if(mastDraw)*mastDraw=mastVisible;
    }
    ID3D11ShaderResourceView* prepareWorldTexture(Atlas& atlas){
        if(atlas.worldTexture)return atlas.worldTexture.Get();
        const auto textureStart92=boat92::stamp();
        D3D11_TEXTURE2D_DESC td{};
        td.Width=atlas.width;td.Height=atlas.height;td.MipLevels=td.ArraySize=1;
        td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.SampleDesc.Count=1;
        td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA pixels{};pixels.pSysMem=atlas.pixels.data();pixels.SysMemPitch=atlas.width*4;
        ComPtr<ID3D11Texture2D> image;
        must(device->CreateTexture2D(&td,&pixels,&image),"World cel texture");
        must(device->CreateShaderResourceView(image.Get(),nullptr,&atlas.worldTexture),"World cel sampling");
        boat92::cost("worldTexture",textureStart92,atlas.resourceId);
        ++artPrepared.worldTextures;
        return atlas.worldTexture.Get();
    }
    // World-space displacement per unit of stature. Only the outboard
    // silhouette of the registered standing drawings is free to swing.
    static XMFLOAT4 crewDrapeMotion(int member,int sector,const CrewStrideMotion* gait,bool walkingCel){
        if(!gait||member<0||member>=4||sector<0)return {};
        const float ca=std::cos(gait->heading),sa=std::sin(gait->heading);
        const V lateral{ca,0,-sa},forward{sa,0,ca};
        const auto sweep=[&](float angle,float radius){
            return lateral*(radius*std::sin(angle))+forward*(radius*(1.f-std::cos(angle)));
        };
        // The straight rear locks swing closer to the spine than the profile tips.
        // Keep the frontal portrait completely pinned. The stride atlas already
        // contains a drawn swing, so taper the residual before that cut.
        const float rest=walkingCel?0.f:1.f-smooth((gait->weight-.12f)/.32f);
        const float hairAngle=.38f*gait->pony.angle+.62f*gait->tip.angle;
        const V hair=member==0&&sector!=3?
            sweep(hairAngle,(sector==2?.087f:.153f)*rest):V{};
        constexpr float coatRadius[]{.156f,.134f,.126f,.162f};
        const V hem=sweep(gait->mantle.angle,coatRadius[member]*rest);
        V lockResidual{},skirtResidual{};
        if(member==0){
            // The rear and two profiles have isolated locks. Keep facial
            // and three-quarter portrait regions anchored on all other cels.
            const auto residual=[&](float sx,float back,float cap){
                const float scale=cap/std::max(cap,std::sqrt(sx*sx+back*back));
                return (lateral*sx-forward*back)*scale;
            };
            if(sector>=0&&sector<=2)
                lockResidual=residual(gait->lockSide.angle,gait->lockBack.angle,.0061f);
            skirtResidual=residual(gait->skirtSide.angle,gait->skirtBack.angle,.0135f);
        }
        const V tipFlow=hair+lockResidual,hemFlow=hem+skirtResidual;
        return {tipFlow.x,tipFlow.z,hemFlow.x,hemFlow.z};
    }
    // Fit the lowest rows to the tangent at the registered boot. The reference
    // is the boot, not the centre of the crop. Do not transfer this to the torso.
    static V bootPlane(const Game& game,int member,V root,V boot){
        if(game.s.chapter==3&&game.grounded){
            const float seat=std::max(DawnTread95::influence(root),DawnTread95::influence(boot));
            if(seat>0.f){
                constexpr float half=.11f;
                const float x=seat*(game.movementFloor(boot.x+half,boot.z)-
                    game.movementFloor(boot.x-half,boot.z))/(2.f*half);
                const float z=seat*(game.movementFloor(boot.x,boot.z+half)-
                    game.movementFloor(boot.x,boot.z-half))/(2.f*half);
                return {x,(root.x-boot.x)*x+(root.z-boot.z)*z,z};
            }
        }
        const bool ramp=game.s.chapter==1&&(member<0?game.s.shipDeck:game.followerDeck[member])!=ShipDeck::Lower&&
                        ShipRamp.contains(boot.x,boot.z,-.18f);
        if(!ramp&&!game.contactGangwaySlab(boot))return {};
        constexpr float delta=.11f;
        const auto y=[&](V p){
            if(ramp)return game.contactDeckHeight(p,member);
            return game.contactGangwaySlab(p).value_or(boot.y);
        };
        const V dx{delta,0,0},dz{0,0,delta};
        const float x=ramp?0.f:(y(boot+dx)-y(boot-dx))/(2.f*delta);
        const float z=(y(boot+dz)-y(boot-dz))/(2.f*delta);
        return {x,(root.x-boot.x)*x+(root.z-boot.z)*z,z};
    }
    void appendWorldCel(std::vector<Vertex>& vertices,const Atlas& sheet,int cell,V foot,V camera,
                        float rise,bool mirror,float sway=0.f,float footPivot=.5f,float opacity=1.f,
                        const CrewStrideMotion* walk=nullptr,XMFLOAT4 drape=XMFLOAT4{},int dressView=0,
                        XMFLOAT4 tailsMotion=XMFLOAT4{},V grade={},V listenHead141={},V listenShoulder141={}) const{
        const V toward=unit(V{camera.x-foot.x,0,camera.z-foot.z});
        if(length(toward)<.5f)return;
        const auto crop=sheet.cells.at(cell);
        const float celWidth=rise*(crop.right-crop.left)/(crop.bottom-crop.top);
        const float left=celWidth*footPivot,right=celWidth-left;
        const V side{-toward.z,0,toward.x};
        const V top=foot+V{0,rise,0}+side*sway;
        float u0=(crop.left+.5f)/sheet.width,u1=(crop.right-.5f)/sheet.width;
        if(mirror)std::swap(u0,u1);
        const float v0=(crop.top+.5f)/sheet.height,v1=(crop.bottom-.5f)/sheet.height;
        const auto point=[&](V at,float u,float v){
            const float actorY=(v1-v)/(v1-v0);
            const float lateralMetres=dot(at-foot,side)-sway*actorY;
            if(actorY<.30f){
                const float offset=grade.y+(at.x-foot.x)*grade.x+(at.z-foot.z)*grade.z;
                at.y+=std::clamp(offset,-.22f,.22f)*(1.f-smooth((actorY-.04f)/.26f));
            }
            return Vertex{at,toward,{opacity,lateralMetres/rise,actorY},92,0,u,v};
        };

        if(std::abs(listenHead141.x)+std::abs(listenHead141.z)+std::abs(listenShoulder141.x)+std::abs(listenShoulder141.z)>.0001f){
            // The same cel and sole registration, only six horizontal pose bands.
            constexpr float bands141[]{0.f,.50f,.64f,.75f,.83f,.92f,1.f};
            const auto lean141=[&](float u141,float y141){
                const float head141=smooth((y141-.71f)/.17f);
                const float collar141=smooth((y141-.45f)/.19f)*(1.f-smooth((y141-.75f)/.18f));
                const V leanAt141=foot+side*(celWidth*u141-left+sway*y141)+V{0,rise*y141,0}+
                                  listenHead141*head141+listenShoulder141*collar141;
                return point(leanAt141,mix(u0,u1,u141),mix(v1,v0,y141));
            };
            for(size_t j141=0;j141+1<std::size(bands141);++j141){
                const auto a141=lean141(0.f,bands141[j141]),b141=lean141(0.f,bands141[j141+1]);
                const auto c141=lean141(1.f,bands141[j141+1]),d141=lean141(1.f,bands141[j141]);
                vertices.insert(vertices.end(),{a141,b141,c141,a141,c141,d141});
            }
            return;
        }
        if(std::abs(tailsMotion.x)+std::abs(tailsMotion.y)+std::abs(tailsMotion.z)+std::abs(tailsMotion.w)>.0001f){
            // The two coat panels move in depth as well as across the stride.
            // Exact pinned rows avoid stretching the wrists or the lower legs.
            constexpr float rings[]{0.f,.145f,.18f,.218f,.258f,.302f,.349f,.379f,1.f};
            constexpr int segments=22;
            std::array<Vertex,segments+1> prev{},next{};
            for(float y:rings){
                const float freedom=smooth((y-.145f)/.073f)*(1.f-smooth((y-.258f)/.121f));
                for(int j=0;j<=segments;++j){
                    const float u=float(j)/float(segments);
                    const float x=celWidth*u-left;
                    const float weight=freedom*smooth((std::abs(x)/rise-.073f)/.098f);
                    const float shift=x<0.f?tailsMotion.x:tailsMotion.z;
                    const float panelDepth=x<0.f?tailsMotion.y:tailsMotion.w;
                    const V pos=foot+side*(x+shift*weight*rise)+toward*(panelDepth*weight*rise)+V{0,rise*y,0};
                    next[j]=point(pos,mix(u0,u1,u),mix(v1,v0,y));
                    if(y>0.f&&j>0)vertices.insert(vertices.end(),{prev[j-1],next[j-1],next[j],prev[j-1],next[j],prev[j]});
                }
                prev.swap(next);
            }
            return;
        }
        if(std::abs(drape.x)+std::abs(drape.y)+std::abs(drape.z)+std::abs(drape.w)>.00012f){
            // Tessellate only free bands. The original UVs, hand, face, waist,
            // hair roots and both shoe contacts remain registered.
            constexpr float levels[]{0.f,.128f,.17f,.21f,.244f,.30f,.35f,.40f,.438f,
                                     .493f,.515f,.545f,.56f,.595f,.644f,.687f,.71f,.751f,.771f,.823f,.872f,.905f,1.f};
            constexpr int divisions=16;
            std::array<Vertex,divisions+1> previous{},current{};
            for(float y:levels){
                // From the rear Lin's straight hair falls to the waist.
                // Keep the crown fixed and let the centre tips settle first.
                const bool profile=dressView==2||dressView==3;
                const float tips=dressView==1?smooth((y-.493f)/.052f)*(1.f-smooth((y-.555f)/.196f)):
                    profile?smooth((y-.505f)/.055f)*(1.f-smooth((y-.595f)/.176f)):
                    smooth((y-.595f)/.092f)*(1.f-smooth((y-.71f)/.195f));
                const float tails=smooth((y-.128f)/.096f)*(1.f-smooth((y-.25f)/.188f));
                for(int x=0;x<=divisions;++x){
                    const float u=static_cast<float>(x)/static_cast<float>(divisions);
                    const float distance=celWidth*u-left;
                    const float sx=distance/rise;
                    const float loose=dressView!=0?smooth((std::abs(sx)-.038f)/.048f):
                        smooth((std::abs(sx)-.088f)/.107f);
                    const float tailFree=dressView==1?1.f-smooth((std::abs(sx)-.048f)/.031f):
                        profile?smooth(((dressView==2?-sx:sx)-.073f)/.036f):
                        smooth((std::abs(sx)-.088f)/.107f);
                    const V delta=V{drape.x,0,drape.y}*(tailFree*tips)+V{drape.z,0,drape.w}*(loose*tails);
                    const V position=foot+side*(distance+sway*y)+V{0,rise*y,0}+delta*rise;
                    current[x]=point(position,mix(u0,u1,u),mix(v1,v0,y));
                    if(y>0.f&&x>0){
                        vertices.insert(vertices.end(),{previous[x-1],current[x-1],current[x],
                                                       previous[x-1],current[x],previous[x]});
                    }
                }
                previous.swap(current);
            }
            return;
        }
        if(walk&&walk->weight>.015f){
            constexpr std::array<float,7> columns{0.f,.20f,.38f,.50f,.62f,.80f,1.f};
            constexpr std::array<float,7> rows{0.f,.07f,.18f,.35f,.53f,.73f,1.f};
            const V motion{std::sin(walk->heading),0,std::cos(walk->heading)};
            const float swing=std::sin(walk->phase),lift=std::abs(swing);
            const auto lace=[&](float u,float y){
                const float calves=1.f-smooth((y-.05f)/.42f);
                const float bootSide=smooth((u-.34f)/.31f)*2.f-1.f;
                const float offset=swing*bootSide;
                const float step=walk->weight*calves;
                const float raised=.12f*step*std::max(0.f,offset);
                const float bob=walk->weight*.051f*lift*smooth(y/.42f);
                const float lean=walk->weight*smooth(y/.72f)*.086f;
                const V world=foot+side*(celWidth*u-left+sway*y)+V{0,rise*y+raised+bob,0}
                             +motion*(.190f*step*offset+lean);
                return point(world,mix(u0,u1,u),mix(v1,v0,y));
            };
            for(size_t y=0;y+1<rows.size();++y)for(size_t x=0;x+1<columns.size();++x){
                const Vertex a=lace(columns[x],rows[y]),b=lace(columns[x],rows[y+1]);
                const Vertex c=lace(columns[x+1],rows[y+1]),d=lace(columns[x+1],rows[y]);
                vertices.insert(vertices.end(),{a,b,c,a,c,d});
            }
            return;
        }
        if(std::abs(grade.x)+std::abs(grade.z)>.0001f){
            constexpr float rows[]{0.f,.04f,.15f,.30f,1.f};
            const auto edgePoint=[&](int column,float row){
                const float u=float(column)/12.f;
                return point(mix(foot,top,row)+side*(celWidth*u-left),mix(u0,u1,u),mix(v1,v0,row));
            };
            for(int j=0;j<4;++j)for(int k=0;k<12;++k){
                const Vertex a=edgePoint(k,rows[j]),b=edgePoint(k,rows[j+1]);
                const Vertex c=edgePoint(k+1,rows[j+1]),d=edgePoint(k+1,rows[j]);
                vertices.insert(vertices.end(),{a,b,c,a,c,d});
            }
            return;
        }
        const Vertex lowLeft=point(foot-side*left,u0,v1),highLeft=point(top-side*left,u0,v0);
        const Vertex highRight=point(top+side*right,u1,v0),lowRight=point(foot+side*right,u1,v1);
        vertices.insert(vertices.end(),{lowLeft,highLeft,highRight,lowLeft,highRight,lowRight});
    }
    void uploadWorldVertices(const std::vector<Vertex>& vertices){
        if(vertices.size()>WorldCelCapacity)throw std::runtime_error("World detail vertex capacity exceeded");
        D3D11_MAPPED_SUBRESOURCE mapped{};
        must(context->Map(celQuad.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"Map world detail vertices");
        std::copy(vertices.begin(),vertices.end(),static_cast<Vertex*>(mapped.pData));
        context->Unmap(celQuad.Get(),0);
    }
    bool sendWorldCels(Atlas& sheet,const std::vector<Vertex>& vertices,bool translucent=false){
        if(vertices.empty())return false;
        // Preserve the painter's order for overlapping translucent crowns.
        // Each upload ends on a complete triangle, even for a large grove.
        if(vertices.size()>WorldCelCapacity){
            static_assert(WorldCelCapacity%3==0);
            std::vector<Vertex> batch;
            batch.reserve(WorldCelCapacity);
            for(size_t offset=0;offset<vertices.size();offset+=WorldCelCapacity){
                const size_t end=std::min(vertices.size(),offset+WorldCelCapacity);
                batch.assign(vertices.begin()+offset,vertices.begin()+end);
                sendWorldCels(sheet,batch,translucent);
            }
            return true;
        }
        auto* texture=prepareWorldTexture(sheet);
        uploadWorldVertices(vertices);
        context->PSSetShader(inspectActorShadowPixels?(inspectNear87?observedCel87.Get():diagnosticCelPS.Get()):characterCelPS.Get(),nullptr,0);
        context->PSSetShaderResources(2,1,&texture);
        context->PSSetSamplers(1,1,postSampler.GetAddressOf());
        if(translucent)context->OMSetDepthStencilState(depthRead.Get(),0);
        context->OMSetBlendState(translucent?celTransparency.Get():celCoverage.Get(),nullptr,0xffffffffu);
        bindDraw(celQuad.Get(),static_cast<UINT>(vertices.size()));
        context->OMSetBlendState(nullptr,nullptr,0xffffffffu);
        if(translucent)context->OMSetDepthStencilState(depthOn.Get(),0);
        ID3D11ShaderResourceView* empty=nullptr;
        context->PSSetShaderResources(2,1,&empty);
        return true;
    }
    static constexpr float CrewWalkCellWidth=448.f,CrewWalkCropHeight=586.f;
    struct CrewViewAngle{float forward,lateral;int aspect;};
    // Presentation state only. A move, save or camera cut never changes a crew heading.
    // The tide-post attendant shares Lin's art, not her bearing history.
    std::array<int,5> crewRestSector{{-1,-1,-1,-1,-1}};
    std::array<int,4> crewVisibleSector{{-1,-1,-1,-1}};
    // Only the offscreen paired capture pass omits a station cel.
    int captureExcludedStation=-1;
    std::array<bool,4> crewReflected{};
    std::array<int,4> crewVisibleSheet{{-1,-1,-1,-1}};
    std::array<int,4> crewVisibleCell{{-1,-1,-1,-1}};
    // A pivot is registered on a real boot from a directional standing cel.
    // Keep its per-draw registration separate from walking atlas coordinates.
    struct TurnPlant{
        V base{},support{};
        int foot=-1;
        bool seated=false,cast=false;
        V pressure{},soleCentre{};
        float load=0.f,footprintRadius=0.f;
    };
    std::array<TurnPlant,4> turnPlants{};
    std::array<XMFLOAT4,4> submittedDrape{};
    XMFLOAT4 boundPearlDrape{};
    bool pearlStrideBound=false;
    struct CrewWalkView{int direction=-1,cell=0;};
    // Five drawings per native view: settled, contact, pass, opposite contact, pass.
    // Horizontal marks measured from the original two-to-one illustration sheets.
    static constexpr int pearlCuts[8][6]={
        {0,292,705,1025,1490,1774},
        {0,274,702,1008,1453,1774},
        {0,348,712,1061,1425,1774},
        {0,360,710,1054,1400,1774},
        {0,343,725,1054,1450,1774},
        {0,350,722,1080,1460,1774},
        {0,308,713,1025,1439,1774},
        {0,313,736,1060,1457,1774}
    };
    static constexpr int pearlAxis[8][5]={
        {177,514,881,1255,1660},
        {163,495,837,1243,1608},
        {185,537,881,1243,1591},
        {200,531,882,1234,1575},
        {195,554,907,1260,1616},
        {195,533,888,1245,1596},
        {168,532,908,1277,1628},
        {180,532,865,1218,1564}
    };
    static constexpr Picture pearlFacing[8]={Picture::PearlRight,Picture::PearlLeft,Picture::PearlBack,Picture::PearlFront,Picture::PearlFrontRight,Picture::PearlFrontLeft,Picture::PearlBackRight,Picture::PearlBackLeft};
    static int pearlDirection(Picture key){
        return key>=Picture::PearlRight&&key<=Picture::PearlBackLeft?
            static_cast<int>(key)-static_cast<int>(Picture::PearlRight):-1;
    }
    struct CrewGroundPose{float baseline;std::array<float,2> soles;float bodyAnchor=224.f;};
    CrewViewAngle crewViewAngle(int index,V at,V eye,const CrewStrideMotion* motion,bool attendant){
        const int bearingSlot86=attendant?4:index;
        const V offset{eye.x-at.x,0,eye.z-at.z};
        if(dot(offset,offset)<1.e-6f){
            // A directly overhead eye has no bearing. Keep the previous octant.
            const int last=crewRestSector[bearingSlot86];
            return {0.f,0.f,last>=0?last:3};
        }
        const V view=unit(offset);
        static constexpr V idleFacings[]{LinIdleFacing,XuIdleFacing,{-1.f,0,0},{.66f,0,-.75127f}};
        V heading=idleFacings[index];
        // A follower at rest keeps the last direction of travel. Only a crew
        // member at their station uses the authored initial facing.
        if(motion&&motion->headingKnown)
            heading={std::sin(motion->heading),0,std::cos(motion->heading)};
        const float axial=dot(view,heading);
        const float across=view.x*heading.z-view.z*heading.x;
        // Every member has four axes and four independently drawn diagonals.
        constexpr float diag=.70710678f;
        const float scores[]{across,-across,-axial,axial,
            (axial+across)*diag,(axial-across)*diag,
            (across-axial)*diag,(-across-axial)*diag};
        int best=0;
        for(int k=1;k<8;++k)if(scores[k]>scores[best])best=k;
        // Narrower angular spacing needs a smaller score margin to keep
        // approximately three degrees of camera sway on both transitions.
        int& held=crewRestSector[bearingSlot86];
        const float margin=(best>=4||held>=4)?.038f:.078f;
        if(held<0||scores[best]-scores[held]>margin)held=best;
        return {axial,across,held};
    }
    static int cardinalCrewView(CrewViewAngle view){return view.aspect;}
    static CrewWalkView authoredCrewWalk(CrewViewAngle view,const CrewStrideMotion* motion){
        // A turn in place keeps the short stance, even with residual stride weight.
        if(motion&&motion->pivotCell>=0)return {};
        if(!motion||!motion->headingKnown||motion->weight<=.44f)return {};
        int direction;
        if(view.forward<-.91f)direction=2;
        else if(view.forward<-.50f)direction=view.lateral>0.f?6:7;
        else if(view.forward>.93f)direction=3;
        else if(view.forward>.59f)direction=view.lateral>0.f?4:5;
        else if(std::abs(view.lateral)>.63f)direction=view.lateral>0.f?0:1;
        else return {};
        const float phase=motion->phase<0.f?motion->phase+2.f*PI:motion->phase;
        const int cell=static_cast<int>(std::floor(phase*(2.f/PI)+.5f))%4;
        return {direction,cell};
    }
    static const CrewGroundPose& crewGroundPose(int index,CrewWalkView walk){
        // Opaque sole positions in the original 448px atlas cells. A second
        // contact is present only where both boots touch in the drawing.
        static constexpr CrewGroundPose contacts[CrewWalkViewCount][2][4]{
            {
                {{613,{112,325}},{613,{189,-1}},{614,{332,-1}},{613,{186,-1}}},
                {{613,{126,329}},{613,{222,-1}},{614,{118,330}},{614,{198,-1}}}
            },
            {
                {{612,{112,282}},{612,{206,-1}},{612,{324,-1}},{612,{225,-1}}},
                {{612,{134,329}},{613,{194,-1}},{612,{111,319}},{613,{202,-1}}}
            },
            {
                {{613,{237,-1}},{612,{214,-1}},{606,{238,-1}},{612,{229,-1}}},
                {{613,{208,-1}},{612,{203,-1}},{612,{214,-1}},{613,{216,-1}}}
            },
            {
                {{612,{235,-1}},{612,{231,-1}},{613,{204,-1}},{612,{214,-1}}},
                {{612,{221,-1}},{613,{211,-1}},{612,{240,-1}},{612,{233,-1}}}
            },
            {
                {{612,{319,-1}},{612,{180,-1}},{612,{331,-1}},{612,{197,-1}}},
                {{612,{310,-1}},{612,{207,-1}},{613,{316,-1}},{613,{259,-1}}}
            },
            {
                {{613,{129,-1}},{612,{172,-1}},{612,{122,-1}},{612,{207,-1}}},
                {{613,{105,-1},213},{613,{201,-1},224},{612,{90,324},219},{613,{216,-1},207}}
            },
            {
                {{612,{171,-1},224},{612,{195,-1},224},{611,{143,-1},224},{612,{190,-1},224}},
                {{612,{150,-1},224},{612,{184,-1},224},{612,{119,-1},224},{612,{196,-1},224}}
            },
            {
                {{612,{327,-1},209},{612,{158,-1},192},{612,{338,-1},195},{612,{218,-1},192}},
                {{612,{113,310},224},{612,{176,-1},224},{612,{298,-1},224},{612,{204,-1},224}}
            }
        };
        return contacts[walk.direction][index][walk.cell];
    }
    struct RegisteredCrewCel{
        Picture picture=Picture::Cast;
        int cell=0,direction=-1;
        const CrewGroundPose* ground=nullptr;
    };
    static RegisteredCrewCel registeredCrewCel(int index,CrewViewAngle angle,const CrewStrideMotion* motion){
        static constexpr Picture primaryWalk[][2]{
            {Picture::LinWalk,Picture::XuWalk},
            {Picture::LinWalkLeft,Picture::XuWalkLeft},
            {Picture::LinWalkRear,Picture::XuWalkRear},
            {Picture::LinWalkFront,Picture::XuWalkFront},
            {Picture::LinWalkRight3Q,Picture::XuWalkRight3Q},
            {Picture::LinWalkLeft3Q,Picture::XuWalkLeft3Q},
            {Picture::LinWalkRearRight,Picture::XuWalkRearRight},
            {Picture::LinWalkRearLeft,Picture::XuWalkRearLeft}
        };
        static constexpr Picture otherWalk[][2]{
            {Picture::ShenWalkRight,Picture::ChengWalkRight},
            {Picture::ShenWalkLeft,Picture::ChengWalkLeft},
            {Picture::ShenWalkRear,Picture::ChengWalkRear},
            {Picture::ShenWalkFront,Picture::ChengWalkFront},
            {Picture::ShenWalkFrontRight,Picture::ChengWalkFrontRight},
            {Picture::ShenWalkFrontLeft,Picture::ChengWalkFrontLeft},
            {Picture::ShenWalkRearRight,Picture::ChengWalkRearRight},
            {Picture::ShenWalkRearLeft,Picture::ChengWalkRearLeft}
        };
        static constexpr CrewGroundPose otherWalkGround[CrewWalkViewCount][2][4]{
            {
                {{612,{138,329},224},{612,{193,-1},224},{612,{120,338},224},{611,{183,-1},224}},
                {{612,{165,-1},224},{612,{208,-1},224},{612,{123,336},224},{612,{218,-1},224}}
            },
            {
                {{612,{121,324},224},{612,{225,-1},224},{612,{112,344},224},{612,{258,-1},224}},
                {{612,{76,272},224},{612,{166,-1},224},{612,{279,-1},195},{612,{132,-1},224}}
            },
            {
                {{612,{241,-1},224},{612,{204,-1},224},{611,{244,-1},224},{612,{244,-1},224}},
                {{613,{232,-1},224},{613,{214,-1},224},{612,{208,-1},224},{612,{232,-1},224}}
            },
            {
                {{612,{229,-1},224},{613,{210,-1},224},{612,{208,-1},224},{612,{232,-1},224}},
                {{612,{233,-1},224},{612,{213,-1},224},{612,{238,-1},224},{612,{249,-1},224}}
            },
            {
                {{612,{294,-1},224},{613,{161,-1},224},{612,{315,-1},235},{612,{152,-1},224}},
                {{612,{321,-1},224},{612,{197,-1},224},{612,{319,-1},236},{612,{190,-1},224}}
            },
            {
                {{612,{151,-1},224},{612,{253,-1},224},{612,{156,-1},224},{612,{250,-1},224}},
                {{612,{93,-1},224},{612,{227,-1},224},{613,{112,-1},213},{612,{199,-1},224}}
            },
            {
                {{612,{125,-1},224},{612,{148,-1},224},{612,{107,-1},224},{612,{122,-1},224}},
                {{612,{142,-1},224},{612,{148,-1},224},{612,{133,-1},224},{613,{140,-1},224}}
            },
            {
                {{612,{302,-1},224},{612,{255,-1},224},{612,{312,-1},224},{612,{251,-1},224}},
                {{612,{248,-1},205},{612,{230,-1},189},{612,{244,-1},193},{612,{242,-1},216}}
            }
        };
        static constexpr CrewGroundPose standGround[2][4]{
                {{612,{164,277},224},{612,{235,-1},224},{612,{177,286},224},{612,{220,-1},224}},
                {{612,{230,-1},224},{612,{219,-1},224},{613,{231,-1},224},{613,{215,-1},224}}
        };
        auto walk=authoredCrewWalk(angle,motion);
        if(index==0){
            if(walk.direction<0)return {};
            // Keep the authored phase and foot registration, using the same
            // eight-way bearing history through the walk-to-rest transition.
            walk.direction=angle.aspect;
            // Contact coordinates use the common 585-unit rig, not texture pixels.
            static constexpr CrewGroundPose pearlPads[8][4]={
                {{616.f,{137.17f,318.92f},224.f},{616.f,{216.64f,-1.f},224.f},{616.f,{175.43f,342.47f},224.f},{616.f,{232.09f,-1.f},224.f}},
                {{616.f,{119.54f,314.78f},224.f},{616.f,{193.02f,-1.f},224.f},{616.f,{99.36f,317.66f},224.f},{616.f,{221.84f,-1.f},224.f}},
                {{616.f,{209.27f,-1.f},224.f},{616.f,{219.09f,-1.f},224.f},{616.f,{224.00f,-1.f},224.f},{616.f,{225.40f,-1.f},224.f}},
                {{616.f,{226.78f,-1.f},224.f},{616.f,{224.69f,-1.f},224.f},{616.f,{221.92f,-1.f},224.f},{616.f,{223.31f,-1.f},224.f}},
                {{616.f,{159.31f,299.23f},224.f},{616.f,{245.09f,-1.f},224.f},{616.f,{157.20f,297.13f},224.f},{616.f,{224.00f,-1.f},224.f}},
                {{616.f,{167.82f,278.08f},224.f},{616.f,{214.17f,-1.f},224.f},{616.f,{152.37f,-1.f},224.f},{616.f,{194.50f,-1.f},224.f}},
                {{616.f,{188.24f,298.38f},224.f},{616.f,{236.87f,-1.f},224.f},{616.f,{163.21f,286.93f},224.f},{616.f,{223.28f,-1.f},224.f}},
                {{616.f,{122.01f,289.87f},224.f},{616.f,{203.46f,-1.f},224.f},{616.f,{156.01f,-1.f},224.f},{616.f,{208.42f,-1.f},224.f}}
            };
            return {pearlFacing[walk.direction],walk.cell,walk.direction,&pearlPads[walk.direction][walk.cell]};
        }
        if(index==1){
            if(walk.direction<0)return {};
            return {primaryWalk[walk.direction][index],walk.cell,walk.direction,&crewGroundPose(index,walk)};
        }
        const int member=index-2;
        if(walk.direction>=0){
            return {otherWalk[walk.direction][member],walk.cell,walk.direction,
                &otherWalkGround[walk.direction][member][walk.cell]};
        }
        // Atlas packing order is front, right, rear, left.
        if(angle.aspect>=4)return {}; // Diagonals use the native atlas and two sole pivots.
        static constexpr int standCell[]{1,3,2,0};
        const int cell=standCell[cardinalCrewView(angle)];
        return {index==2?Picture::ShenStand:Picture::ChengStand,cell,-1,&standGround[member][cell]};
    }
    float firstWatchForeground=0.f;
    unsigned firstWatchCutaways=0;
    static constexpr float lensStart96=1.77f,lensBand96=.195f;
    // V97: a short C1 toe and shoulder around a uniform middle. With a
    // shrinking on-screen silhouette, a second S-curve in the middle used
    // to multiply the loss of coverage during a fast foreground crossing.
    static float crossingWeight97(float distance97){
        constexpr float edge97=.08f;
        const float x97=sat(distance97);
        const float side97=std::min(x97,1.f-x97);
        const float numerator97=side97<edge97?side97*side97/(2.f*edge97):side97-.5f*edge97;
        const float tail97=numerator97/(1.f-edge97);
        return x97<.5f?tail97:1.f-tail97;
    }
    static float crewLensClearance(float relativeSize){
        return 1.f-smooth((relativeSize-lensStart96)/lensBand96);
    }
    V shoreContactPoint(V at) const{
        // The simulation samples the continuous terrain. Anchor the cel and its
        // shadow to the triangulated visible ground, except on raised surfaces.
        if(at.y>WATER+.02f&&std::abs(at.y-terrain(at.x,at.z))<.014f){
            const float localHeight=shoreOutcropFloor(at.x,at.z,shoreSurfaceGrid().height(at.x,at.z));
            at.y+=std::clamp(localHeight-at.y,-.19f,.19f);
            if(LetterWalk::stone(at.x,at.z))at.y=localHeight+(std::abs(at.z-LetterWalk::centre)>1.35f?.073f:.044f);
            if(ReplyShelter::paved(at.x,at.z))at.y=ReplyShelter::level()+.044f;
            if(clockPaving(at.x,at.z)){
                const float distX=std::abs(at.x-ClockGate::x);
                const float socket=std::hypot(distX-2.7f,at.z-25.f);
                // The socket's ceramic disc sits just above the bedding stone.
                at.y+=.024f+.023f*(1.f-smooth((socket-1.23f)/.29f));
            }
        }
        return at;
    }
    struct PlayerFooting {
        Picture picture;
        int cell;
        bool mirror;
        float height,pivot;
        V foot,contact;
        XMFLOAT4 coat{};
        V grade{};
    };
    struct CrewInkDraw{
        XMFLOAT4 base{},uv{},side{},anchor{};
        XMFLOAT4 drape{};
        ID3D11ShaderResourceView* texture=nullptr;
        int member=-1,view=-1,cell=-1;
    };
    // Measured on the registered four-view idle cels, in units of visible
    // stature from the body pivot. The two profile pads describe heel and
    // forefoot of the overlapping silhouette, not two separated legs.
    struct RestPads{
        V a{},b{};
        float radius=0.f;
        V across{};
        float reach=0.f;
    };
    static RestPads stationaryPads(int member,int aspect,V at,V toward,float stature){
        struct Layout{float firstX,firstDepth,secondX,secondDepth,radius;};
        static constexpr Layout poses[2][4]{
            {{-.038f,0.f,.031f,0.f,.062f},{.038f,0.f,-.031f,0.f,.062f},
             // Pearl shoes on a 410 px standing figure. Keep the heel shadows
             // separate even when the knees and ankles are drawn together.
             {-.0232f,0.f,.0232f,0.f,.0205f},{-.0250f,0.f,.0250f,-.00237f,.0210f}},
            {{-.043f,0.f,.028f,0.f,.059f},{.043f,0.f,-.028f,0.f,.059f},
             {-.039f,0.f,.025f,-.014f,.062f},{-.0334f,0.f,.0334f,0.f,.046f}}
        };
        // Front right, front left, rear right, rear left in the same
        // order as the four oblique direction scores. Offsets from sole centre.
        static constexpr Layout xuDiagonal[4]{
            {-.048f,-.041f,.048f,0.f,.053f},{-.0396f,0.f,.0396f,-.027f,.050f},
            {-.049f,-.036f,.043f,0.f,.053f},{-.043f,0.f,.049f,-.036f,.053f}
        };
        // Horizontal centres are measured between sole edges. The rear
        // boot is set back by the illustrated difference in sole height.
        static constexpr Layout linDiagonal[]{
            {-0.07533f,0.00000f,0.07533f,-0.08718f,.063f},{-0.10534f,-0.02971f,0.10534f,0.00000f,.063f},
            {-0.08544f,-0.01492f,0.08544f,0.00000f,.063f},{-0.08681f,0.00000f,0.08681f,-0.01192f,.063f}
        };
        // The two 448-wide axial sheets retain their original image origin.
        // Profiles use a heel and toe on one boot. Other poses have two soles.
        static constexpr Layout watchPads[2][8]{
            {{-.027f,0.f,.067f,0.f,.057f},{.038f,0.f,-.052f,0.f,.057f},
             {-.080f,0.f,.106f,0.f,.065f},{-.102f,0.f,.091f,0.f,.065f},
             {-0.06599f,0.00000f,0.06599f,-0.02355f,.064f},{-0.06657f,-0.02649f,0.06657f,0.00000f,.064f},{-0.06781f,-0.02063f,0.06781f,0.00000f,.064f},{-0.06802f,0.00000f,0.06802f,-0.02355f,.064f}},
            {{-.050f,0.f,.035f,0.f,.052f},{.028f,0.f,-.059f,0.f,.052f},
             {-.026f,0.f,.045f,0.f,.047f},{-.028f,0.f,.049f,0.f,.047f},
             {-0.04631f,0.00000f,0.04631f,-0.00594f,.054f},{-0.04537f,-0.00593f,0.04537f,0.00000f,.054f},{-0.04835f,-0.01791f,0.04835f,0.00000f,.054f},{-0.04723f,0.00000f,0.04723f,-0.01793f,.054f}}
        };
        const auto& pose=member>=2?watchPads[member-2][aspect]:
                         (aspect<4?poses[member][aspect]:
                          (member==0?linDiagonal[aspect-4]:xuDiagonal[aspect-4]));
        const V right{-toward.z,0,toward.x};
        // On a profile the two marks already span heel to toe. From the
        // front or rear they belong to separate boots. Extend each footprint
        // in the same depth plane as the illustrated sole, not across the gap.
        const bool splitBoots=aspect>=2;
        const float reach=splitBoots?(member==0?.135f:.108f):pose.radius;
        return {at+(right*pose.firstX+toward*pose.firstDepth)*stature,
                at+(right*pose.secondX+toward*pose.secondDepth)*stature,
                pose.radius*stature,right,reach*stature};
    }
    std::array<RestPads,CrewWalkMemberCount> submittedRestPads{};
    struct CrewDrawList{
        // The tide-post attendant shares Lin's sheet, never her shadow slot.
        std::array<RestPads,9> resting{};
        std::array<float,9> actorVisibility{},submittedHeight{};
        std::array<bool,9> submitted{};
        std::array<V,9> submittedAt{},submittedGrade{};
        std::array<int,9> submittedAspect{};
        std::array<RegisteredCrewCel,9> submittedArt{};
        std::array<float,9> halfSheet{};
        std::array<const CrewStrideMotion*,9> submittedMotion{};
        struct ForegroundCel{Picture picture;float depth;std::vector<Vertex> vertices;};
        std::map<Picture,std::vector<Vertex>> batches;
        std::vector<ForegroundCel> foreground;
        ID3D11ShaderResourceView* sightTexture=nullptr;
        std::array<CrewInkDraw,9> casts{};
        size_t used=0;
    };
    unsigned crewInkMask=0,crewInkStrideMask=0;
    struct ActorContactSample{
        bool drawn=false,submitted=false,visible=false;
        V foot{},center{},normal{0,1,0};
        float strength=0,radius=0,lift=0;
        int chapter=0;
    };
    std::array<ActorContactSample,9> contactSamples{};
    struct ActorContactMark{
        int actor=-1;
        V foot{},center{},normal{},castEnd{};
        float lift=0,radius=0,sx=0,sy=0,w=0,z=0,rawStrength=0,strength=0,castWidth=0;
        XMFLOAT4 boundMetric91{}; // GPU soleMetric only, zero for a rejected candidate or circular mark.
        bool xy=false,depth=false,onScreen=false,margin=false,submitted=false,castInView=false,patchInView=false;
        const char* reason="outside";
        const char* kind="single";
    };
    std::vector<ActorContactMark> contactMarks;
    V contactForward{};
    float contactFov=0;
    bool airContactManaged=false;
    std::array<unsigned,4> crewInkCells{};
    void bindActorContacts(const Game& game,V eye,V origin,V sunlight,bool drawCrew,bool drawPlayer,const PlayerFooting& support,const CrewDrawList& crewDraws){
        ContactShadowData data;
        data.contactDeck={FlightWorldOrigin.y,ShipLookoutHeight,FlightWorldOrigin.z+ShipRamp.aft,FlightWorldOrigin.z+ShipRamp.fore};
        data.contactLane={FlightWorldOrigin.x+ShipRamp.west,FlightWorldOrigin.x+ShipRamp.east,
                          float(WatchDeckInlays::sections),ShipLookoutSlab};
        contactMarks.clear();
        size_t count=0;
        contactSamples={};
        airContactManaged=false;
        int contactSlot=0,deckActor=-1;
        std::array<int,24> markOwner{};
        std::array<bool,4> stanceSupport89{};
        // Evaluate the actual triangulated support under each foot. During
        // the ship-to-shore handoff positions stay in the current chapter.
        const auto floorY=[&](V anchor){
            if(game.s.chapter==1)return game.contactDeckHeight(anchor,deckActor);
            if(game.s.chapter==2){
                if(const auto slab=game.contactGangwaySlab(anchor))return *slab;
                if(anchor.z<GangwayHatchZ&&anchor.y>FlightWorldOrigin.y-.75f)
                    return game.contactDeckHeight(anchor,deckActor);
                if(tidePorch().inside(anchor.x,anchor.z))return tidePorch().support(anchor.x,anchor.z);
                anchor.y=terrain(anchor.x,anchor.z);
                if(shoreStoneUnderfoot(anchor.x,anchor.z))
                    return shoreOutcropFloor(anchor.x,anchor.z,anchor.y);
                return shoreContactPoint(anchor).y;
            }
            return game.movementFloor(anchor.x,anchor.z);
        };
        const auto receiverY=[&](V anchor,bool postalInk){
            const float physical=floorY(anchor);
            if(!postalInk)return physical;
            const float raster=shoreSurfaceGrid().height(anchor.x,anchor.z);
            // In this narrow dry work lane, use the same visible triangulated
            // bank as the rack feet. Do not seat a contact in open water.
            return raster>WATER+.04f&&std::abs(raster-physical)<.31f?raster:physical;
        };
        const auto surfaceAt=[&](V anchor,float y0,bool postalInk=false){
            constexpr float dx=.135f;
            const auto grade=[&](V step){
                const float a=receiverY(anchor+step,postalInk)-y0,b=y0-receiverY(anchor-step,postalInk);
                if(std::abs(a)>.28f||std::abs(b)>.28f){
                    const float smallGrade=std::abs(a)<std::abs(b)?a:b;
                    return std::abs(smallGrade)>.28f?0.f:smallGrade/dx;
                }
                return (a+b)/(.27f);
            };
            const bool steel=game.s.chapter==1||(game.s.chapter==2&&anchor.z<GangwayShoreZ);
            float receiverBand=steel?.18f:.34f;
            if(game.s.chapter==1&&!game.contactGangwaySlab(anchor)){
                // Negative bands identify the real ship support, including
                // the ramp segment where the lower deck is directly below.
                const bool upper=deckActor==-1?game.s.shipDeck!=ShipDeck::Lower:
                    deckActor>=0&&deckActor<int(game.followerDeck.size())?
                        game.followerDeck[deckActor]!=ShipDeck::Lower:y0>.025f;
                receiverBand=upper?-.14f:-.1f;
            }
            return XMFLOAT4{grade({dx,0,0}),grade({0,0,dx}),anchor.y-y0,receiverBand};
        };
        const auto inView=[&](V at){
            float u=0,v=0;
            return project(at,u,v)&&u>=0&&v>=0&&u<width&&v<height;
        };
        bootContactCount=0;
        submittedRestPads={};
        crewGroundedSelections={};
        // Clip a swept box to all six planes in chapter-local space. This
        // test describes potential coverage, never a count of lit pixels.
        const XMMATRIX clipColumns=XMMatrixTranspose(viewProj);
        const XMVECTOR clipPlanes[]={
            XMVectorAdd(clipColumns.r[3],clipColumns.r[0]),XMVectorSubtract(clipColumns.r[3],clipColumns.r[0]),
            XMVectorAdd(clipColumns.r[3],clipColumns.r[1]),XMVectorSubtract(clipColumns.r[3],clipColumns.r[1]),
            clipColumns.r[2],XMVectorSubtract(clipColumns.r[3],clipColumns.r[2])
        };
        const auto intersectsView=[&](V start,V finish,V halfSize){
            const XMVECTOR a=xm(start,1.f),b=xm(finish,1.f),pad=xm(halfSize);
            float enter=0.f,leave=1.f;
            for(const auto& clipPlane:clipPlanes){
                const float extent=XMVectorGetX(XMVector3Dot(XMVectorAbs(clipPlane),pad));
                const float from=XMVectorGetX(XMVector4Dot(clipPlane,a))+extent;
                const float to=XMVectorGetX(XMVector4Dot(clipPlane,b))+extent;
                if(from<0.f&&to<0.f)return false;
                if(from<0.f)enter=std::max(enter,from/(from-to));
                if(to<0.f)leave=std::min(leave,from/(from-to));
                if(enter>leave)return false;
            }
            return true;
        };
        const V rayStep=V{-sunlight.x,0,-sunlight.z}*(1.f/std::max(.24f,sunlight.y));
        float heroWidth=0.f;
        if(drawPlayer){
            const auto& sheet=loadPicture(support.picture);
            const auto crop=sheet.cells.at(support.cell);
            heroWidth=support.height*((crop.right-crop.left)/(crop.bottom-crop.top)*
                (std::max(support.pivot,1.f-support.pivot)+.13f)+.10f);
        }
        const auto add=[&](V anchor,float radius,float strength=1.f,float castHeightMetres=0.f,
                           V centreOffset=V{},const char* kind="single",bool postalInk=false){
            const float y0=receiverY(anchor,postalInk);
            const XMFLOAT4 plane=surfaceAt(anchor,y0,postalInk);
            const V receiverAt{anchor.x,y0,anchor.z};
            const bool boot=castHeightMetres>0.f||(airContactManaged&&contactSlot==0);
            if(!airContactManaged||contactSlot!=0)
                strength*=1.f-smooth((std::abs(plane.z)-.105f)/.295f);
            auto& mark=contactMarks.emplace_back();
            mark.actor=contactSlot-1;mark.foot=anchor;mark.center=receiverAt;
            mark.normal=unit({-plane.x,1,-plane.y});mark.lift=std::max(0.f,plane.z);
            mark.radius=radius;mark.rawStrength=strength;mark.kind=kind;
            XMFLOAT4 raw{};
            XMStoreFloat4(&raw,XMVector4Transform(xm(receiverAt,1.f),viewProj));
            mark.w=raw.w;mark.z=raw.z;
            mark.xy=std::abs(raw.w)>1.e-6f;
            if(mark.xy){
                mark.sx=(.5f+.5f*raw.x/raw.w)*width;
                mark.sy=(.5f-.5f*raw.y/raw.w)*height;
            }
            mark.depth=raw.w>=.10f&&raw.z>=0.f&&raw.z<=raw.w;
            mark.margin=mark.depth&&mark.sx>=-200.f&&mark.sx<=width+200.f&&mark.sy>=-250.f&&mark.sy<=height+290.f;
            mark.onScreen=mark.depth&&mark.sx>=0.f&&mark.sx<width&&mark.sy>=0.f&&mark.sy<height;
            mark.patchInView=intersectsView(receiverAt,receiverAt,{radius,radius,radius});
            mark.castEnd=receiverAt;
            if(castHeightMetres>0.f){
                // Bound the real crop and the procedural edge-on fallback.
                // The light ray reaches farther on a descending surface.
                const float halfSheet=contactSlot?crewDraws.halfSheet[contactSlot-1]:heroWidth;
                const float breadth=std::max(.24f*castHeightMetres,halfSheet)+horizontal(centreOffset,V{});
                const float slope=std::sqrt(plane.x*plane.x+plane.y*plane.y);
                const float band=std::abs(plane.w)+(plane.w>0.f?.15f:0.f);
                const float drop=1.1f*castHeightMetres+band+std::abs(plane.z);
                const float incline=1.f+plane.x*rayStep.x+plane.y*rayStep.z;
                const float clipReach=castHeightMetres*1.92f;
                const float rayLimit=(clipReach+breadth)/std::max(.01f,std::max(std::abs(rayStep.x),std::abs(rayStep.z)));
                const bool raised=plane.w<-.12f;
                const float travel=std::min(rayLimit,raised?drop+std::max(0.f,y0):
                    (drop+slope*breadth)/std::max(.01f,incline));
                const V displacement=rayStep*travel;
                mark.castEnd=receiverAt+displacement;
                mark.castEnd.y=raised?shipDeckHeight(ShipDeck::Ramp,mark.castEnd.z):
                    y0+plane.x*displacement.x+plane.y*displacement.z;
                mark.castWidth=breadth+.12f*length(rayStep);
                const float vertical=band+(raised?std::max(0.f,y0):slope*mark.castWidth);
                mark.castInView=intersectsView(receiverAt,mark.castEnd,{mark.castWidth,vertical,mark.castWidth});
            }
            // Record geometric support separately from the weighted contact
            // patch. A faint, still-visible cel can have an atlas projection
            // even when its one planted sole is below the mark threshold.
            if(game.s.chapter==1&&contactSlot>0&&contactSlot<=4&&castHeightMetres>0.f&&
               std::string_view(kind)=="single"&&mark.onScreen&&mark.castInView&&
               std::abs(plane.z)<=.025f&&plane.w<0.f)
                stanceSupport89[contactSlot-1]=true;
            const bool potential=mark.margin||mark.patchInView||mark.castInView;
            const bool submitted=count<data.marks.size()&&strength>.015f&&potential;
            mark.submitted=submitted;
            mark.strength=submitted?strength:0.f;
            mark.reason=submitted?"accepted":strength<=.015f?"weak":!potential?"outside":"capacity";
            if(boot&&contactSlot<static_cast<int>(contactSamples.size())){
                auto& obs=contactSamples[contactSlot];
                if(!obs.submitted||(submitted&&strength>obs.strength)){
                    obs.chapter=game.s.chapter;
                    obs.foot=anchor;obs.center=receiverAt;
                    obs.normal=unit({-plane.x,1,-plane.y});
                    obs.lift=std::max(0.f,plane.z);
                    obs.radius=radius;obs.strength=submitted?strength:0.f;
                    obs.submitted=submitted;
                }
            }
            if(!submitted)return false;
            data.solePlane[count]=plane;
            markOwner[count]=contactSlot;
            anchor=receiverAt;
            anchor+=origin;
            data.projection[count]={centreOffset.x,centreOffset.z,castHeightMetres,strength};
            const float castReach=std::max(radius,castHeightMetres*1.92f);
            if(count==0)data.range={anchor.x-castReach,anchor.z-castReach,anchor.x+castReach,anchor.z+castReach};
            data.range={std::min(data.range.x,anchor.x-castReach),std::min(data.range.y,anchor.z-castReach),
                std::max(data.range.z,anchor.x+castReach),std::max(data.range.w,anchor.z+castReach)};
            data.marks[count]={anchor.x,anchor.y,anchor.z,radius};
            data.strength[count/4][count%4]=strength;
            ++count;
            return true;
        };
        const auto addSole=[&](V pointAt,V torso,V across,float crossRadius,float depthRadius,
                               float strength,float castRise,const char* kind){
            const size_t slot=count;
            const size_t candidate91=contactMarks.size();
            const float extent=std::max(crossRadius,depthRadius);
            if(!add(pointAt,extent,strength,castRise,torso-pointAt,kind))return false;
            if(depthRadius>crossRadius&&crossRadius>.001f){
                const float ratio=depthRadius/crossRadius;
                data.soleMetric[slot]={across.x,across.z,ratio*ratio-1.f,crossRadius};
                if(inspectCheng89&&candidate91<contactMarks.size()&&contactMarks[candidate91].submitted)
                    contactMarks[candidate91].boundMetric91=data.soleMetric[slot];
            }
            return true;
        };
        const bool wet=game.s.chapter==2&&game.s.at.y<WATER-.025f&&!game.gangwayAt(game.s.at.x,game.s.at.z);
        ID3D11ShaderResourceView* playerCastTexture=nullptr;
        if(drawCrew||drawPlayer){
            contactSamples[0].visible=inView(game.s.at+V{0,1.74f,0});
            contactSamples[0].chapter=game.s.chapter;
        }
        // The airborne drawing remains the hand-drawn overlay. Only its
        // diffuse floor patch moves into the terrain pass, below occluders.
        if(drawCrew&&!game.grounded&&!game.swimming&&!game.gliding&&!game.climbing&&!wet){
            airContactManaged=true;
            const float lift=std::max(0.f,game.s.at.y-floorY(game.s.at));
            const float fade=1.f-smooth(lift/2.4f);
            add(game.s.at,.81f+.25f*std::min(lift,2.4f),.56f*fade,0.f,V{},"air");
        }
        if(drawPlayer&&!wet){
            const bool postalInk=game.s.chapter==2&&game.grounded&&!game.swimming&&
                !game.climbing&&!game.gliding&&
                (horizontal(game.s.at,Game::postalFoot143(0))<=.68f||
                 horizontal(game.s.at,Game::postalFoot143(1))<=.68f);
            heroShadowSupport=support.contact;
            if(postalInk)heroShadowSupport.y=receiverY(support.contact,true);
            const bool restingFront=support.picture==Picture::HeroFrontRest;
            if(restingFront||(support.picture==Picture::HomewardRest&&support.cell==0)){
                const V bodyView=unit(V{eye.x-game.s.at.x,0,eye.z-game.s.at.z});
                const V alongBoot{-bodyView.z,0,bodyView.x};
                // The idle cel is centred between the soles (x=425 and 597).
                const float toeSpan=support.height*(restingFront?86.f/1503.f:60.f/1188.f);
                V shoeOffset=alongBoot*toeSpan;
                shoeOffset.y=std::clamp(dot(shoeOffset,support.grade),-.22f,.22f);
                const bool leftMark=add(support.contact-shoeOffset,.236f,.91f,support.height,alongBoot*toeSpan,"first",postalInk);
                const bool rightMark=add(support.contact+shoeOffset,.236f,.91f,support.height,alongBoot*(-toeSpan),"second",postalInk);
                heroShadeBound=leftMark||rightMark;
            }else heroShadeBound=add(support.contact,.39f,.94f,support.height,
                                     V{game.s.at.x-support.contact.x,0,game.s.at.z-support.contact.z},"single",postalInk);
            add(V{game.s.at.x,support.contact.y,game.s.at.z},.91f,.48f,0.f,V{},"diffuse",postalInk);
            if(heroShadeBound&&support.height>.1f){
                // Bind the exact crop chosen by playerFooting for this draw.
                // Keep the AO contacts, replace only their old tapered body.
                auto& castSheet=loadPicture(support.picture);
                const auto castCell=castSheet.cells.at(support.cell);
                const float castSpan=support.height*(castCell.right-castCell.left)/(castCell.bottom-castCell.top);
                const V castView=unit(V{eye.x-support.foot.x,0,eye.z-support.foot.z});
                const V castSide{-castView.z,0,castView.x};
                const float castPivot=support.pivot+dot(support.contact-support.foot,castSide)/castSpan;
                float castU0=(castCell.left+.5f)/castSheet.width,castU1=(castCell.right-.5f)/castSheet.width;
                if(support.mirror)std::swap(castU0,castU1);
                const float castV0=(castCell.top+.5f)/castSheet.height,castV1=(castCell.bottom-.5f)/castSheet.height;
                V castWorld=support.contact+origin;
                castWorld.y=support.foot.y+origin.y;
                V castFoot=support.contact;
                castFoot.y=support.foot.y;
                data.castPlane[0]=surfaceAt(castFoot,receiverY(castFoot,postalInk),postalInk);
                data.playerCastBase={castWorld.x,castWorld.y,castWorld.z,support.height};
                data.playerCastUV={castU0,castV0,castU1-castU0,castV1-castV0};
                data.playerCastFit={castPivot,1.f/castSpan,support.height/castSpan,support.pivot};
                data.playerCastCoat=support.coat;
                data.playerCoatAxes={castSide.x,castSide.z,castView.x,castView.z};
                playerCastTexture=prepareWorldTexture(castSheet);
                // A nearly edge-on sheet has no stable inverse. Blend into
                // the existing procedural cast before the denominator vanishes.
                const float sunBlend=game.flightGangwayLinked()?
                    smooth((game.worldPlayerAt().z-(GangwayHatchZ-9.f))/(GangwayShoreZ-GangwayHatchZ+9.f)):
                    game.s.chapter>=2?1.f:0.f;
                const V across=unit(V{mix(.55f,.48f,sunBlend),0,mix(.43f,.55f,sunBlend)});
                const float blend=smooth((std::abs(dot(castSide,across))-.095f)/.235f);
                for(size_t j=0;j<count;++j){
                    data.projection[j].w*=1.f-blend;
                    if(data.projection[j].w<.002f)data.projection[j].z=0.f;
                }
            }
        }
        const auto registerContacts=[&](int index,V at,float contactHeightV82,float visibility,const CrewStrideMotion* motion){
            if(index>=static_cast<int>(CrewWalkMemberCount))return false;
            const int slot=contactSlot-1;
            if(index>=0&&crewDraws.resting[slot].radius>0.f){
                // The renderer already selected the sheet, mirror and pivot.
                // Never select the view a second time for the two contact marks.
                const auto& pads=crewDraws.resting[slot];
                const float weight=visibility;
                auto& plant=turnPlants[index];
                const bool turning=slot!=8&&motion&&plant.foot>=0;
                const V body=turning?plant.base:at;
                // Retain the broad shadow under both painted soles. A tighter
                // occlusion patch follows pressure within the loaded footprint.
                const float unloading=turning?.43f*plant.load:0.f;
                const float pressureA=.97f-(plant.foot==1?unloading:0.f);
                const float pressureB=.97f-(plant.foot==0?unloading:0.f);
                const bool supportedA=addSole(pads.a,body,pads.across,pads.radius,pads.reach,pressureA*weight,contactHeightV82,"first");
                const bool supportedB=addSole(pads.b,body,pads.across,pads.radius,pads.reach,pressureB*weight,contactHeightV82,"second");
                bootContactCount+=unsigned(supportedA)+unsigned(supportedB);
                if(supportedA&&supportedB&&slot!=8)submittedRestPads[index]=pads;
                if(turning){
                    // This patch has no body cast. Both outlines above and the
                    // cast atlas still use the centre of the rigid painted cel.
                    const bool patchBound=addSole(plant.pressure,body,pads.across,
                        pads.radius*.32f,pads.reach*.32f,(.18f+.32f*plant.load)*weight,0.f,"pressure");
                    plant.seated=patchBound&&(plant.foot==0?supportedA:supportedB);
                    if(patchBound)plant.support=plant.pressure;
                }
                add(body,contactHeightV82*.295f,.272f*weight,0.f,V{},"diffuse");
                return true;
            }
            const auto& art=crewDraws.submittedArt[slot];
            if(!art.ground)return false;
            const V toward=unit(V{eye.x-at.x,0,eye.z-at.z});
            const V side{-toward.z,0,toward.x};
            const float pixelToCell=CrewWalkCellWidth/(CrewWalkCellWidth-1.f);
            const float cellToWorld=contactHeightV82/CrewWalkCropHeight;
            const V soleGrade=crewDraws.submittedGrade[slot];
            // A walking sheet registers the sole centre, not a new boot size.
            // Use its own facing (including obliques), never the idle selector.
            // Profiles use a shared heel/toe span and keep their circular measure.
            const bool stridePad91=motion&&index>=0&&index<static_cast<int>(CrewWalkMemberCount)&&
                art.direction>=2&&art.direction<static_cast<int>(CrewWalkViewCount);
            const float reach91=contactHeightV82*.112f;
            const float width91=stridePad91?std::min(reach91,
                stationaryPads(index,art.direction,at,toward,contactHeightV82).radius):reach91;
            unsigned contacts=0;
            // The stride atlas is now used exclusively for translation.
            int ordinal=0;
            for(float x:art.ground->soles){
                const bool paired=art.ground->soles[0]>=0.f&&art.ground->soles[1]>=0.f;
                const char* kind=paired?(ordinal?"second":"first"):"single";
                ++ordinal;
                if(x<0.f)continue;
                V sole=at+side*((x*pixelToCell-art.ground->bodyAnchor)*cellToWorld);
                sole.y+=std::clamp(dot(sole-at,soleGrade),-.22f,.22f);
                if(art.direction<0&&crewDraws.submittedAspect[slot]>=2){
                    contacts+=addSole(sole,at,side,contactHeightV82*.079f,contactHeightV82*.129f,visibility*.90f,contactHeightV82,kind);
                }else if(stridePad91){
                    contacts+=addSole(sole,at,side,width91,reach91,visibility*.90f,contactHeightV82,kind);
                }else contacts+=add(sole,reach91,visibility*.90f,contactHeightV82,at-sole,kind);
            }
            bootContactCount+=contacts;
            if(contacts&&art.direction>=0)crewGroundedSelections[art.direction][index]|=1u<<art.cell;
            return true;
        };
        // Consume the actual colour-pass placements. In particular a hidden
        // companion, or an omitted station on a different deck, casts nothing.
        if(drawCrew)for(int slot=0;slot<9;++slot){
            if(!crewDraws.submitted[slot])continue;
            const int index=slot==8?0:slot;
            const V at=crewDraws.submittedAt[slot];
            const float contactHeightV82=crewDraws.submittedHeight[slot];
            const float visibility=crewDraws.actorVisibility[slot];
            const auto* motion=crewDraws.submittedMotion[slot];
            contactSlot=slot+1;
            deckActor=motion?index:-2;
            if(slot<8){
                auto& obs=contactSamples[contactSlot];
                obs.drawn=true;
                obs.visible=inView(at+V{0,contactHeightV82*.54f,0});
                obs.chapter=game.s.chapter;
            }
            if(visibility<=.015f)continue;
            if(registerContacts(index,at,contactHeightV82,visibility,motion))continue;
            if(!motion){
                add(at,contactHeightV82*.27f,visibility,contactHeightV82);
                continue;
            }
            const auto& gait=*motion;
            const float heading=gait.headingKnown?gait.heading:game.facing;
            const V forward{std::sin(heading),0,std::cos(heading)};
            const V side{forward.z,0,-forward.x};
            const V soleGrade=crewDraws.submittedGrade[slot];
            for(float boot:{-1.f,1.f}){
                const float stride=boot*std::sin(gait.phase)*gait.weight;
                V sole=at+side*(boot*contactHeightV82*.060f)+forward*(stride*.238f);
                sole.y+=std::clamp(dot(sole-at,soleGrade),-.22f,.22f);
                const float plant=1.f-.72f*std::max(0.f,stride);
                bootContactCount+=add(sole,contactHeightV82*.139f,visibility*plant*.82f,contactHeightV82,at-sole,boot<0.f?"first":"second");
            }
        }
        size_t stepCount=0;
        if(drawCrew&&game.s.chapter==2){
            for(const auto& step:game.waterSteps){
                const float age=game.time-step.time;
                if(age<0.f||age>.73f)continue;
                data.water[stepCount++]={step.at.x+origin.x,step.at.z+origin.z,age,0};
            }
        }
        // Slots reference immutable atlas textures already needed by the
        // colour pass. No duplicated atlas and no per-frame texture copy.
        std::array<ID3D11ShaderResourceView*,8> crewViews{};
        crewInkMask=crewInkStrideMask=0;
        crewInkCells.fill(0);
        size_t activeCasts=0;
        for(size_t k=0;k<crewDraws.used;++k){
            const auto& inkDraw=crewDraws.casts[k];
            if(!inkDraw.texture||inkDraw.anchor.z<=.001f||activeCasts>=crewViews.size())continue;
            bool groundedCast=false;
            for(size_t j=0;j<count;++j){
                auto& fit=data.projection[j];
                if(fit.z<=.01f||markOwner[j]!=inkDraw.member+1)continue;
                fit.w*=1.f-inkDraw.anchor.z;
                if(fit.w<.002f)fit.z=0.f;
                groundedCast=true;
            }
            if(!groundedCast){
                // No synthetic mark or pressure boost. Only bind the actual
                // registered walking atlas with its original colour-pass alpha.
                const int member89=inkDraw.member;
                if(member89<0||member89>=4||!stanceSupport89[member89]||
                   !crewDraws.submittedMotion[member89]||inkDraw.view<0||
                   inkDraw.side.w<=.015f||count>=data.marks.size())continue;
                const float extent89=inkDraw.base.w*1.92f;
                const XMFLOAT4 region89{inkDraw.base.x-extent89,inkDraw.base.z-extent89,
                                        inkDraw.base.x+extent89,inkDraw.base.z+extent89};
                if(!count&&!activeCasts)data.range=region89;
                else data.range={std::min(data.range.x,region89.x),std::min(data.range.y,region89.y),
                                 std::max(data.range.z,region89.z),std::max(data.range.w,region89.w)};
            }
            if(inkDraw.member>=0&&inkDraw.member<4){
                crewInkMask|=1u<<inkDraw.member;
                auto& plant=turnPlants[inkDraw.member];
                if(plant.foot>=0&&inkDraw.view<0)plant.cast=true;
                if(inkDraw.view>=0){
                    crewInkStrideMask|=1u<<inkDraw.member;
                    crewInkCells[inkDraw.member]|=1u<<inkDraw.cell;
                }
            }
            data.crewBases[activeCasts]=inkDraw.base;
            const V baseAt=crewDraws.submittedAt[inkDraw.member];
            deckActor=crewDraws.submittedMotion[inkDraw.member]?inkDraw.member:-2;
            data.castPlane[activeCasts+1]=surfaceAt(baseAt,floorY(baseAt));
            const V bootGrade86=crewDraws.submittedGrade[inkDraw.member];
            data.crewSoleTilt[activeCasts/4][activeCasts%4]=
                bootGrade86.x*inkDraw.side.x+bootGrade86.z*inkDraw.side.y;
            if(deckActor>=0&&deckActor<4){
                auto& bound86=actorFeet[deckActor+1];
                bound86.castSlot=static_cast<int>(activeCasts);
                bound86.castTilt=data.crewSoleTilt[activeCasts/4][activeCasts%4];
                bound86.sideX=inkDraw.side.x;
                bound86.sideZ=inkDraw.side.y;
            }
            data.crewCrops[activeCasts]=inkDraw.uv;
            data.crewSides[activeCasts]=inkDraw.side;
            data.crewAnchors[activeCasts]=inkDraw.anchor;
            data.crewDrape[activeCasts]=inkDraw.drape;
            crewViews[activeCasts++]=inkDraw.texture;
        }
        context->PSSetShaderResources(4,8,crewViews.data());
        data.meta={static_cast<float>(count),static_cast<float>(stepCount),static_cast<float>(activeCasts),game.s.chapter==1?1.f:0.f};
        context->PSSetShaderResources(3,1,&playerCastTexture);
        context->PSSetSamplers(1,1,postSampler.GetAddressOf());
        context->UpdateSubresource(contactUniform.Get(),0,nullptr,&data,0,0);
        context->PSSetConstantBuffers(1,1,contactUniform.GetAddressOf());
    }
    // This wind lives in the unbroken world, not in a deck or a camera.
    // The crew hold off the hatch at x=+/-5.85 and z=32.45 in ship coordinates.
    static V saltDraft105(const Game& game,V at105,float t105,float delay105){
        if(game.s.chapter>2||!gangwayPermitted(game.s)||game.aboardRecall())return {};
        const float gap105=at105.z-GangwayHatchZ;
        const float edge105=std::abs(at105.x);
        const float fade105=smooth((30.f-gap105)/11.f)*smooth((16.f-edge105)/7.f);
        if(fade105<=.001f||gap105<=-17.f)return {};
        const float coast105=smooth(gap105/((GangwayShoreZ-GangwayHatchZ)*.87f));
        const float draft105=.48f*smooth((gap105+17.f)/14.f)*smooth((10.5f-edge105)/5.f);
        const float exposure105=mix(draft105,1.f,coast105)*fade105;
        const V wind105=unit(mix(V{.56f,0,-.83f},V{.78f,0,-.63f},coast105));
        const float phase105=t105*2.06f-.48f*(.78f*at105.x-.63f*gap105)-delay105;
        const float gust105=.56f+.31f*std::sin(phase105)+.13f*std::sin(phase105*1.83f+.82f);
        return wind105*(exposure105*(.34f+.66f*gust105));
    }
    PlayerFooting playerFooting(const Game& game,V eye,float time) const{
        // Hero 0..3 and ExpeditionHero 0, measured on the alpha-188 crop
        // (including its two-pixel border). The torso locates the body and
        // the lowest ink locates the support foot, independently of coat tails.
        struct Registration{float torso,soleOffset,bottomPad;};
        static constexpr Registration art[]={
            {0.554245f,-0.074899f,0.004057f},
            {0.632883f,0.030488f,0.004073f},
            {0.616041f,-0.111111f,0.004049f},
            {0.627551f,-0.181909f,0.003984f},
            {0.675772f,0.095159f,0.003344f}
        };
        const float facing=wrap(game.facing-game.yaw);
        const float forward=std::cos(facing),lateral=std::sin(facing);
        // Never reflect a rear cel: the red clasp stays on the right hip.
        static constexpr Registration rearArt[]={
            {0.5382586f,-0.0390244f,0.0036585f},
            {0.5256798f,-0.0280146f,0.0036541f},
            {0.4962217f,0.0133983f,0.0036541f},
            {0.4798762f,-0.0195360f,0.0036630f}
        };
        // Registered to the collar and sole in the second transparent sheet.
        // Stationary feet straddle the body centre by 60 pixels on each side.
        static constexpr Registration restArt[]={
            {221.f/435.f,0.f,3.f/1188.f},
            {292.f/546.f,24.f/1185.f,3.f/1185.f}
        };
        // Front cells are registered to the collar and grounded boot on the
        // unreflected sheet. A left-foot strike appears on screen right.
        static constexpr Registration towardArt[]={
            {0.5705882f,-0.0243902f,0.0034843f},
            {0.5013928f,-0.0348432f,0.0034843f},
            {0.5504202f,0.0133566f,0.0034843f},
            {0.5110497f,0.0162602f,0.0034843f}
        };
        const bool backView=forward>.86f;
        const bool planted=backView&&!game.moving;
        // The same angular sector applies on both sides of a key release.
        // At rest the pelvis and planted boots stay fixed while the coat breathes.
        static constexpr Registration frontRest={281.f/563.f,0.f,3.f/1503.f};
        const bool approach=forward<-.55f;
        const bool frontPlanted=approach&&!game.moving;
        const bool mirror=!backView&&!approach&&lateral<-.035f;
        const float phase=std::fmod(game.stride,2.f*PI);
        const bool rightStride=backView&&game.moving&&phase>=PI;
        const bool restSheet=planted||rightStride;
        // Exchange support on the same half cycle as the audio event. The
        // older third cel doubled the arm swing and is no longer selected.
        const int rearCell=phase<.23f*PI?3:phase<.73f*PI?0:1;
        const int frontCell=(int(phase*(2.f/PI))+2)%4;
        const int cell=restSheet?int(rightStride):backView?rearCell:frontPlanted?0:approach?frontCell:
            game.moving?(std::sin(game.stride)>0.f?2:3):(forward>.13f?1:0);
        const auto& pose=restSheet?restArt[cell]:backView?rearArt[cell]:frontPlanted?frontRest:approach?towardArt[cell]:art[cell];
        const float celRise=3.4f*(1.f+.005f*std::sin(time*2.513274f));
        const V toward=unit(V{eye.x-game.s.at.x,0,eye.z-game.s.at.z});
        const V side{-toward.z,0,toward.x};
        V anchor=game.s.at;
        const bool hill=game.s.chapter==2&&!game.gangwayAt(anchor.x,anchor.z)&&
                        !tidePorch().inside(anchor.x,anchor.z)&&anchor.y>WATER+.02f&&
                        std::abs(anchor.y-terrain(anchor.x,anchor.z))<.014f;
        const bool onShelf=game.s.chapter==2&&game.grounded&&shoreStoneUnderfoot(anchor.x,anchor.z);
        if(hill&&!onShelf)anchor=shoreContactPoint(anchor);
        V contact=anchor+side*(pose.soleOffset*celRise*(mirror?-1.f:1.f));
        if(const auto deck=game.contactGangwaySlab(contact))contact.y=*deck;
        else if(game.s.chapter==1)contact.y=game.contactDeckHeight(contact,-1);
        else if(game.gangwayAt(anchor.x,anchor.z)){
            // Across the hatch or beyond the side rail, retain the nearest
            // metal support instead of sampling the water under the gangway.
            contact.x=std::clamp(contact.x,-GangwayHalfWidth,GangwayHalfWidth);
            contact.z=std::clamp(contact.z,GangwayHatchZ,GangwayShoreZ);
            contact.y=game.contactDeckHeight(contact,-1);
        }else if(game.s.chapter==3){
            const float seat=std::max(DawnTread95::influence(anchor),DawnTread95::influence(contact));
            if(seat>0.f){
                const float y=game.movementFloor(contact.x,contact.z);
                // A grounded boot uses its own XZ, not the torso's. Preserve
                // lift in the air and only stop a low toe intersecting the lip.
                contact.y=mix(contact.y,game.grounded?y:std::max(contact.y,y),seat);
            }
        }else if((hill||onShelf)&&!game.gangwayAt(contact.x,contact.z)&&!tidePorch().inside(contact.x,contact.z)){
            contact.y=terrain(contact.x,contact.z);
            if(shoreStoneUnderfoot(contact.x,contact.z))
                contact.y=shoreOutcropFloor(contact.x,contact.z,contact.y);
            else contact=shoreContactPoint(contact);
            // Keep a boot reaching beyond a ledge from pulling the body down.
            contact.y=anchor.y+std::clamp(contact.y-anchor.y,-.24f,.32f);
        }
        anchor.y=contact.y+.008f-celRise*pose.bottomPad;
        // Project gravity-driven follow-through into the current view. The
        // split starts below the hands and retains each painted boot contact.
        const auto& cloth=game.heroCoat;
        const V heading{std::sin(game.facing),0,std::cos(game.facing)};
        const V tangent{heading.z,0,-heading.x};
        const float poseGain=backView?1.f:approach?.66f:.50f;
        const float radius=.158f*poseGain;
        const V sleeve105=saltDraft105(game,game.worldPlayerAt(),time,.31f)*(.067f*poseGain);
        const V lag=tangent*(radius*std::sin(cloth.swing.angle))-heading*(radius*std::sin(cloth.trail.angle))+sleeve105;
        const float open=radius*std::sin(cloth.flare.angle);
        const float drift=dot(lag,side),coatLagDepth=dot(lag,toward);
        const XMFLOAT4 flow{drift-open,coatLagDepth+.22f*drift,drift+open,coatLagDepth-.22f*drift};
        return {restSheet?Picture::HomewardRest:backView?Picture::Homeward:frontPlanted?Picture::HeroFrontRest:approach?Picture::HeroForward:Picture::Hero,cell,mirror,celRise,
                mirror?1.f-pose.torso:pose.torso,anchor,contact,flow,bootPlane(game,-1,anchor,contact)};
    }
    // HeroRearRest neutral cel, source coordinates relative to the registered crop.
    // Retain the original shoulder, inclining sleeve and cuff. The bent forearm
    // hinges at the elbow. The near edge of the coat stays behind the joint.
    void poseTerminalArm(std::vector<Vertex>& otMesh,const PlayerFooting& otPose,V otOrigin){
        const bool otFacing=otPose.picture==Picture::HeroFrontRest;
        if(terminalLift<=.001f||(!otFacing&&otPose.picture!=Picture::HomewardRest)||otPose.cell!=0||otPose.mirror||otMesh.size()!=6u)return;
        terminalFront=otFacing;
        const float otWidthUnits=otFacing?563.f*1188.f/1503.f:435.f;
        const Vertex otTL=otMesh[1],otTR=otMesh[2],otBL=otMesh[0];
        const V otU=(otTR.pos-otTL.pos)*(1.f/otWidthUnits);
        const V otV=(otBL.pos-otTL.pos)*(1.f/1188.f);
        const V otOut=unit(otTL.normal);
        const auto otVertex=[&](float otX,float otY,float otTX,float otTY,float otD){
            Vertex otVtx=otTL;
            otVtx.pos=otTL.pos+otU*otX+otV*otY+otOut*otD;
            otVtx.u=mix(otTL.u,otTR.u,otTX/otWidthUnits);
            otVtx.v=mix(otTL.v,otBL.v,otTY/1188.f);
            return otVtx;
        };
        struct Seam{float y,inside,outside;};
        static constexpr Seam otBackPins[]={
            {408.f,305.f,364.f},
            {412.f,306.f,365.f},
            {416.f,307.f,367.f},
            {420.f,308.f,369.f},
            {424.f,309.f,371.f},
            {428.f,310.f,373.f},
            {432.f,310.f,373.f},
            {436.f,310.f,373.f},
            {440.f,305.f,373.f},
            {444.f,303.f,373.f},
            {448.f,312.f,373.f},
            {452.f,319.f,373.f},
            {456.f,317.f,373.f},
            {460.f,314.f,373.f},
            {464.f,313.f,373.f},
            {468.f,314.f,373.f},
            {472.f,315.f,374.f},
            {476.f,316.f,374.f},
            {480.f,317.f,374.f},
            {484.f,317.f,375.f},
            {488.f,318.f,376.f},
            {492.f,318.f,376.f},
            {496.f,319.f,376.f},
            {500.f,321.f,375.f},
            {504.f,321.f,375.f},
            {508.f,321.f,375.f},
            {512.f,321.f,375.f},
            {516.f,322.f,376.f},
            {520.f,323.f,377.f},
            {524.f,325.f,379.f},
            {528.f,328.f,382.f},
            {532.f,329.f,383.f},
            {536.f,330.f,384.f},
            {540.f,330.f,384.f},
            {544.f,328.f,384.f},
            {548.f,325.f,384.f},
            {552.f,323.f,384.f},
            {556.f,323.f,385.f},
            {560.f,323.f,385.f},
            {564.f,324.f,384.f},
            {568.f,324.f,383.f},
            {572.f,325.f,381.f},
            {576.f,328.f,377.f},
            {580.f,325.f,375.f},
            {584.f,325.f,374.f},
            {588.f,325.f,374.f},
            {592.f,325.f,374.f},
            {596.f,323.f,375.f},
            {600.f,321.f,375.f},
            {604.f,322.f,376.f},
            {608.f,322.f,376.f},
            {612.f,322.f,376.f},
            {616.f,323.f,377.f},
            {620.f,323.f,377.f},
            {624.f,323.f,377.f},
            {628.f,322.f,376.f},
            {632.f,319.f,373.f},
            {636.f,315.f,369.f},
            {640.f,311.f,365.f},
            {644.f,316.f,362.f},
            {648.f,325.f,361.f}
        };
        // Independent left sleeve on the front-facing drawing. Crop 230,15..793,1518;
        // rescale to the shared 1188-unit vertical registration, never mirror the clasp.
        static constexpr Seam otFrontPins[]={
            {407.856f,322.491f,380.982f},
            {411.018f,322.491f,381.772f},
            {414.180f,322.491f,382.563f},
            {417.341f,322.293f,381.772f},
            {420.503f,321.898f,381.772f},
            {423.665f,321.701f,381.772f},
            {426.826f,321.898f,382.563f},
            {429.988f,322.689f,383.353f},
            {433.150f,324.072f,384.934f},
            {436.311f,325.653f,385.725f},
            {439.473f,326.838f,386.515f},
            {442.635f,327.234f,388.096f},
            {445.796f,327.036f,388.886f},
            {448.958f,326.641f,388.886f},
            {452.120f,326.443f,389.677f},
            {455.281f,326.443f,389.677f},
            {458.443f,326.641f,390.467f},
            {461.605f,327.431f,390.467f},
            {464.766f,328.617f,391.257f},
            {467.928f,329.802f,391.257f},
            {471.090f,330.988f,391.257f},
            {474.251f,332.174f,391.257f},
            {477.413f,333.359f,391.257f},
            {480.575f,334.347f,392.048f},
            {483.737f,335.138f,392.048f},
            {486.898f,335.928f,392.048f},
            {490.060f,336.719f,392.048f},
            {493.222f,337.509f,392.048f},
            {496.383f,338.299f,392.048f},
            {499.545f,339.090f,392.048f},
            {502.707f,339.683f,392.838f},
            {505.868f,340.078f,392.838f},
            {509.030f,340.671f,392.838f},
            {512.192f,341.461f,392.838f},
            {515.353f,342.054f,393.629f},
            {518.515f,342.449f,401.533f},
            {521.677f,343.042f,403.114f},
            {524.838f,343.042f,403.114f},
            {528.000f,341.461f,403.114f},
            {531.162f,339.880f,403.114f},
            {534.323f,339.683f,403.114f},
            {537.485f,340.078f,403.114f},
            {540.647f,340.671f,403.114f},
            {543.808f,341.461f,403.114f},
            {546.970f,342.251f,403.114f},
            {550.132f,343.042f,403.114f},
            {553.293f,343.832f,403.114f},
            {556.455f,344.623f,403.904f},
            {559.617f,345.216f,403.904f},
            {562.778f,345.611f,403.904f},
            {565.940f,346.006f,404.695f},
            {569.102f,346.401f,403.904f},
            {572.263f,346.994f,399.952f},
            {575.425f,348.772f,392.838f},
            {578.587f,352.527f,391.257f},
            {581.749f,355.886f,390.467f},
            {584.910f,356.084f,390.467f},
            {588.072f,354.305f,390.467f},
            {591.234f,352.527f,391.257f},
            {594.395f,351.144f,391.257f},
            {597.557f,350.156f,392.048f},
            {600.719f,349.563f,392.048f},
            {603.880f,349.365f,392.048f},
            {607.042f,349.563f,392.838f},
            {610.204f,349.958f,392.838f},
            {613.365f,350.156f,393.629f},
            {616.527f,350.749f,393.629f},
            {619.689f,352.132f,394.419f},
            {622.850f,353.317f,395.210f},
            {626.012f,353.910f,395.210f},
            {629.174f,354.305f,393.629f},
            {632.335f,354.701f,392.048f},
            {635.497f,355.096f,390.467f},
            {638.659f,355.689f,388.886f},
            {641.820f,356.281f,388.096f},
            {644.982f,356.677f,386.515f},
            {648.144f,357.269f,384.934f},
            {651.305f,357.862f,384.144f},
            {654.467f,358.257f,380.192f},
            {657.629f,358.653f,371.497f},
            {660.790f,359.048f,367.545f},
            {663.952f,359.443f,368.335f}
        };
        const Seam* otPins=otFacing?otFrontPins:otBackPins;
        const size_t otN=otFacing?sizeof(otFrontPins)/sizeof(Seam):sizeof(otBackPins)/sizeof(Seam);
        const float otBlend=smooth(terminalLift);
        const float otEX=otFacing?357.f:348.f,otEY=456.f,otWX=otFacing?372.f:351.f,otWY=otFacing?579.f:574.f;
        const float otOffset=otFacing?-.067f:0.f;
        const float otSpin=otBlend*(terminalBearing(terminalAim)+otOffset-.026f*terminalPress);
        // Project all five fully extended poses, independent of the current interpolation.
        // A control stays fixed while the thumb, index and cuff follow the same bend.
        const auto otElbow=otVertex(otEX+15.f,otEY-4.f,0.f,0.f,.059f);
        terminalArcReady=project(otElbow.pos-otOrigin,terminalElbowX,terminalElbowY);
        for(int otKey=0;otKey<5;++otKey){
            const float otPhi=terminalBearing(float(otKey))+otOffset;
            const float otPalmAngle=otPhi-.23f;
            const float otQX=otEX+15.f+(otWX-otEX)*std::cos(otPhi)+(otWY-otEY)*std::sin(otPhi)
                             +19.f*std::cos(otPalmAngle)+75.f*std::sin(otPalmAngle);
            const float otQY=otEY-4.f-(otWX-otEX)*std::sin(otPhi)+(otWY-otEY)*std::cos(otPhi)
                             -19.f*std::sin(otPalmAngle)+75.f*std::cos(otPalmAngle);
            const auto otContact=otVertex(otQX,otQY,0.f,0.f,.059f);
            if(!project(otContact.pos-otOrigin,terminalArcX[otKey],terminalArcY[otKey]))terminalArcReady=false;
        }
        const float otCos=std::cos(otSpin),otSin=std::sin(otSpin);
        const float otReach=otBlend*(15.f+9.f*terminalPress);
        const auto otRotate=[&](float otX,float otY,float otAmount,float otD){
            const float otDX=otX-otEX,otDY=otY-otEY;
            const float otBend=otAmount*otSpin;
            const float otC=std::cos(otBend),otS=std::sin(otBend);
            return otVertex(otEX+otDX*otC+otDY*otS+otReach*otAmount,
                            otEY-otDX*otS+otDY*otC-otBlend*4.f*otAmount,otX,otY,otD);
        };
        const auto otQuad=[&](Vertex otA,Vertex otB,Vertex otC,Vertex otD){
            otMesh.insert(otMesh.end(),{otA,otB,otC,otA,otC,otD});
        };
        otMesh.clear();otMesh.reserve(1280);
        const auto otFlat=[&](float otX,float otY){return otVertex(otX,otY,otX,otY,0.f);};
        const float otTop=otPins[0].y,otBottom=otPins[otN-1].y;
        otQuad(otFlat(0,otTop),otFlat(0,0),otFlat(otWidthUnits,0),otFlat(otWidthUnits,otTop));
        otQuad(otFlat(0,1188),otFlat(0,otBottom),otFlat(otWidthUnits,otBottom),otFlat(otWidthUnits,1188));
        const auto otSleeve=[&](const Seam& otP,float otX){
            const float otA=smooth((otP.y-otTop)/(otEY+19.f-otTop));
            return otRotate(otX,otP.y,otA,.016f);
        };
        for(size_t otI=1;otI<otN;++otI){
            const Seam& otA=otPins[otI-1];const Seam& otB=otPins[otI];
            otQuad(otFlat(0,otB.y),otFlat(0,otA.y),otFlat(otA.inside,otA.y),otFlat(otB.inside,otB.y));
            // The far coat edge expands from the inner contour behind the cuff.
            const auto otFold=[&](const Seam& otP,float otT){
                const float otDepth=smooth((otP.y-otEY+8.f)/108.f);
                const float otEdgeX=otFacing?321.f+(otP.y-otEY)*.213f:316.f+(otP.y-otEY)*.114f;
                const float otWidth=std::max(0.f,otEdgeX-otP.inside)*otDepth;
                Vertex otK=otVertex(otP.inside+otT*otWidth,otP.y,otP.inside-otT*13.f,otP.y,.003f);
                return otK;
            };
            otQuad(otFold(otB,0),otFold(otA,0),otFold(otA,1),otFold(otB,1));
            if(otA.y<otWY+7.f)
                otQuad(otSleeve(otB,otB.inside-2.f),otSleeve(otA,otA.inside-2.f),
                       otSleeve(otA,otA.outside+1.f),otSleeve(otB,otB.outside+1.f));
        }
        // Pointing hand in cuff-local space. The thumb and three folded fingers
        // close as the index straightens. Screen projection follows the same tip.
        const float otHX=otEX+(otWX-otEX)*otCos+(otWY-otEY)*otSin+otReach;
        const float otHY=otEY-(otWX-otEX)*otSin+(otWY-otEY)*otCos-otBlend*4.f;
        // Let the wrist trail the forearm mid-lift, returning to the calibrated contact angle.
        const float otMidLift=otBlend*(1.f-otBlend);
        const float otAHand=otSpin-.23f*otBlend-.36f*otMidLift;
        const float otHC=std::cos(otAHand),otHS=std::sin(otAHand);
        const V otLine=rgb(48,38,54),otSkin=rgb(222,174,146),otWarm=rgb(252,213,175),otShade=rgb(160,110,105);
        const auto otPalm=[&](float otAcross,float otAlong,V otColor,float otD){
            Vertex otP=otVertex(otHX+otAcross*otHC+otAlong*otHS,otHY-otAcross*otHS+otAlong*otHC,0.f,0.f,otD);
            otP.color=otColor;otP.material=91.f;otP.wind=0.f;
            return otP;
        };
        const auto otBone=[&](float otX,float otY,float otX2,float otY2,float otR1,float otR2,V otTint,float otD){
            const float otDX=otX2-otX,otDY=otY2-otY;
            const float otInv=1.f/std::max(.1f,std::sqrt(otDX*otDX+otDY*otDY));
            const float otNX=otDY*otInv,otNY=-otDX*otInv;
            const auto otBand=[&](float otPad,V otBase,V otEnd,float otZ){
                const float otL=otR1+otPad,otR=otR2+otPad;
                otQuad(otPalm(otX2-otNX*otR,otY2-otNY*otR,otEnd,otZ),
                       otPalm(otX-otNX*otL,otY-otNY*otL,otBase,otZ),
                       otPalm(otX+otNX*otL,otY+otNY*otL,otBase,otZ),
                       otPalm(otX2+otNX*otR,otY2+otNY*otR,otEnd,otZ));
            };
            otBand(2.2f,otLine,otLine,otD);
            otBand(0.f,otTint,otWarm,otD+.003f);
        };
        otBone(0.f,1.f,0.f,29.f,10.f,16.f,otShade,.019f);
        otBone(-1.f,23.f,1.f,44.f,15.f,13.f,otSkin,.026f);
        for(int otF=0;otF<3;++otF){
            const float otBase=-11.f+float(otF)*8.f;
            // Close from the little finger inward as the index extends.
            const float otCurl=otBlend+(.55f-.55f*float(otF))*otMidLift;
            const float otLength=52.f+float(otF)*2.f-otCurl*(7.f-float(otF));
            otBone(otBase,34.f,otBase+2.f-otBase*.22f*otCurl,otLength,4.2f,3.3f,otSkin,.034f+.005f*float(otF));
        }
        otBone(12.f,17.f,21.f-4.f*otBlend,35.f+4.f*otBlend,5.6f,3.4f,otSkin,.049f);
        const float otTipY=55.f+otBlend*(20.f+2.f*terminalPress);
        const float otTipX=12.f+otBlend*(7.f+1.5f*terminalPress);
        otBone(10.f,33.f,otTipX,otTipY,5.f,3.1f,otSkin,.056f);
        const Vertex otTip=otPalm(otTipX,otTipY,otWarm,.059f);
        terminalPointing=project(otTip.pos-otOrigin,terminalTipX,terminalTipY);
    }
    void drawGroundedPlayerCel(const PlayerFooting& pose,V eye,V origin,V eastHandoffLean={}){
        heroInkSupport=pose.contact;
        heroStrideCell=pose.cell+(pose.picture==Picture::HeroFrontRest?24:pose.picture==Picture::HeroForward?20:pose.picture==Picture::HomewardRest?14:pose.picture==Picture::Homeward?10:0);
        auto& sheet=loadPicture(pose.picture);
        std::vector<Vertex> vertices;
        vertices.reserve(6);
        appendWorldCel(vertices,sheet,pose.cell,pose.foot+origin,eye+origin,pose.height,
            pose.mirror,0.f,pose.pivot,1.f,nullptr,XMFLOAT4{},false,pose.coat,pose.grade,
            eastHandoffLean*.068f+V{0,-.048f*length(eastHandoffLean),0},
            eastHandoffLean*.128f+V{0,-.067f*length(eastHandoffLean),0});
        poseTerminalArm(vertices,pose,origin);
        if(inspectActorShadowPixels&&inspectNear87)
            for(auto& v87:vertices)if(v87.material==92.f)v87.material=924.f;
        playerCelDrawn=sendWorldCels(sheet,vertices);
        actorFeet[0]={playerCelDrawn,false,playerCelDrawn?1.f:0.f,pose.contact,pose.contact.y};
        actorFeet[0].gradeX=pose.grade.x;actorFeet[0].gradeZ=pose.grade.z;
    }
    bool projectCrewSilhouette(V foot,V eye,float rise,float pivot,D2D1_RECT_F crop,
                               D2D1_RECT_F ink,D2D1_RECT_F& result) const{
        const V facing=unit(V{eye.x-foot.x,0,eye.z-foot.z});
        if(length(facing)<.5f||!(rise>0.f))return false;
        // Walking cels use a fixed crop after the atlas records their ink bounds.
        ink.left=std::max(ink.left,crop.left);
        ink.right=std::min(ink.right,crop.right);
        ink.top=std::max(ink.top,crop.top);
        ink.bottom=std::min(ink.bottom,crop.bottom);
        if(!(ink.left<ink.right&&ink.top<ink.bottom))return false;
        const V side{-facing.z,0,facing.x};
        const float pixelScale=rise/(crop.bottom-crop.top);
        const float anchor=crop.left+(crop.right-crop.left)*pivot;
        bool first=true;
        for(float u:{ink.left,ink.right})for(float v:{ink.top,ink.bottom}){
            const V corner=foot+side*((u-anchor)*pixelScale)+V{0,(crop.bottom-v)*pixelScale,0};
            if(layerDistance(corner)<.11f)return false;
            float x=0,y=0;
            project(corner,x,y);
            if(first){result={x,y,x,y};first=false;}
            else{
                result.left=std::min(result.left,x);result.right=std::max(result.right,x);
                result.top=std::min(result.top,y);result.bottom=std::max(result.bottom,y);
            }
        }
        return !first;
    }
    struct LensReturn93 {
        V root{},camera{};
        float requested=0.f,shown=0.f,elapsed=0.f;
        bool tracked=false,continued=false;
        float gap96=0.f,span96=0.f,closing96=0.f,cap96=1.f;
    };
    // Independent histories for Lin and Xu, including when their silhouettes overlap.
    std::array<LensReturn93,2> lensActors94{};
    float crewStep93=0.f;
    unsigned long long linInkSum93=0;
    unsigned long long xuInkSum94=0;
    void prepareDepthCrew(const Game& game,V eye,V origin,float time,bool protectPlayer,const PlayerFooting& sightPose,CrewDrawList& crewDraws){
        const auto previousLens94=lensActors94;
        lensActors94={}; // An absent follower cannot borrow another actor's fade.
        if(protectPlayer&&game.grounded&&sightPose.height>.01f){
            auto& sightSheet=loadPicture(sightPose.picture);
            const auto sightRect=sightSheet.cells.at(sightPose.cell);
            const float sightSpan=std::max(1.f,sightRect.right-sightRect.left);
            const float sightRatio=(sightRect.bottom-sightRect.top)/sightSpan;
            float sightU0=(sightRect.left+.5f)/sightSheet.width;
            float sightU1=(sightRect.right-.5f)/sightSheet.width;
            if(sightPose.mirror)std::swap(sightU0,sightU1);
            const V sightBase=sightPose.foot+origin;
            const V sightOrigin=eye+origin;
            const V sightDirection=unit(V{eye.x-sightPose.foot.x,0,eye.z-sightPose.foot.z});
            const XMFLOAT4 sightData[5]={
                {sightBase.x,sightBase.y,sightBase.z,sightPose.height},
                {sightOrigin.x,sightOrigin.y,sightOrigin.z,0.f},
                {sightU0,(sightRect.top+.5f)/sightSheet.height,sightU1-sightU0,
                    (sightRect.bottom-sightRect.top-1.f)/sightSheet.height},
                {sightDirection.z,-sightDirection.x,sightPose.pivot,sightRatio},sightPose.coat};
            if(!crewSightConstants){
                D3D11_BUFFER_DESC sightDesc{};
                sightDesc.ByteWidth=static_cast<UINT>(sizeof(sightData));
                sightDesc.Usage=D3D11_USAGE_DEFAULT;
                sightDesc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
                must(device->CreateBuffer(&sightDesc,nullptr,crewSightConstants.GetAddressOf()),"Crew visibility constants");
            }
            context->UpdateSubresource(crewSightConstants.Get(),0,nullptr,sightData,0,0);
            context->PSSetConstantBuffers(2,1,crewSightConstants.GetAddressOf());
            crewDraws.sightTexture=prepareWorldTexture(sightSheet);
        }
        struct DirectionalArt{
            Picture front,side,rear,opposite;
            int frontCell,sideCell,rearCell;
            float sidePivot,rearPivot,oppositePivot,frontPivot=-1.f;
        };
        static constexpr DirectionalArt directions[]{
            {Picture::LinAxis,Picture::LinProfile,Picture::LinAxis,Picture::LinOpposite,
                0,0,1,563.f,1049.25f,441.0f,400.75f},
            {Picture::XuForwardPair,Picture::XuTurn,Picture::XuTurn,Picture::XuOpposite,
                0,0,1,497.5f,1321.0f,259.5f,375.f}
        };
        using ForegroundCel=CrewDrawList::ForegroundCel;
        auto& batches=crewDraws.batches;
        auto& foreground=crewDraws.foreground;
        const V subject=game.s.at+V{0,1.74f,0};
        const float subjectDepth=layerDistance(subject);
        float subjectX=0,subjectY=0;
        const bool closeFight=game.firstWatch&&game.s.chapter==1&&game.s.shipDeck==ShipDeck::Lower;
        firstWatchForeground=0.f;firstWatchCutaways=0u;
        crewVisibleSector.fill(-1);
        crewVisibleSheet.fill(-1);
        crewVisibleCell.fill(-1);
        crewReflected.fill(false);
        turnPlants={};
        submittedDrape={};
        boundPearlDrape={};pearlStrideBound=false;
        const bool subjectVisible=(protectPlayer||closeFight)&&project(subject,subjectX,subjectY);
        const auto append=[&](int index,V at,const CrewStrideMotion* motion=nullptr,bool attendant=false){
            const int slot=attendant?8:index;
            const int style=index+1;
            const float celHeight=castHeight(1.f,style);
            const float idleBreath=motion?1.f-smooth((motion->weight-.12f)/.32f):1.f;
            float height=celHeight*(1.f+.004f*idleBreath*std::sin(time*2.513274f+style*.72f));
            RegisteredCrewCel art;
            int restSector=-1;
            float soleHeight=.018f;
            Picture picture=style==8?Picture::Extra:Picture::Cast;
            int cell=style==8?0:style;
            float boot=-1.f;
            if(index<static_cast<int>(CrewWalkMemberCount)){
                const auto angle=crewViewAngle(index,at,eye,motion,attendant);
                restSector=cardinalCrewView(angle);
                art=registeredCrewCel(index,angle,motion);
                if(index==0){
                    const int linView=art.direction>=0?art.direction:restSector;
                    picture=pearlFacing[linView];
                    cell=art.direction>=0?1+art.cell:0;
                    if(art.direction>=0)height=celHeight;
                }else if(art.ground){
                    picture=art.picture;
                    cell=art.cell;
                    boot=art.ground->bodyAnchor+CrewWalkCellWidth*static_cast<float>(cell%2);
                    height=celHeight;
                    soleHeight=.009f-height*(616.f-art.ground->baseline)/(CrewWalkCropHeight-1.f);
                }else{
                    if(restSector>=4){
                        // Right-front, left-front, right-rear, left-rear.
                        // Atlas x coordinates are measured between both soles.
                        struct RestCel{Picture sheet;int slot;float anchor;};
                        static constexpr RestCel oblique[CrewWalkMemberCount][4]{
                            {{Picture::LinFrontRight,0,581.75f},{Picture::LinOblique,3,1543.25f},
                             {Picture::LinOblique,1,663.50f},{Picture::LinOblique,2,1097.75f}},
                            {{Picture::XuDiagonals,0,278.f},{Picture::XuForwardPair,1,877.f},
                             {Picture::XuDiagonals,1,670.f},{Picture::XuDiagonals,2,1096.f}},
                            {{Picture::ShenOblique,0,264.25f},{Picture::ShenOblique,3,1510.75f},{Picture::ShenOblique,1,670.25f},{Picture::ShenOblique,2,1105.00f}},
                            {{Picture::ChengOblique,0,251.00f},{Picture::ChengOblique,3,1520.75f},{Picture::ChengOblique,1,660.50f},{Picture::ChengOblique,2,1108.00f}}
                        };
                        const auto& stance=oblique[index][restSector-4];
                        picture=stance.sheet;cell=stance.slot;boot=stance.anchor;
                    }else if(index<2){
                        const auto& artist=directions[index];
                        if(restSector==2){
                            picture=artist.rear;cell=artist.rearCell;boot=artist.rearPivot;
                        }else if(restSector==0){
                            picture=artist.side;cell=artist.sideCell;boot=artist.sidePivot;
                        }else if(restSector==1){
                            picture=artist.opposite;cell=0;boot=artist.oppositePivot;
                        }else{
                            picture=artist.front;cell=artist.frontCell;boot=artist.frontPivot;
                        }
                    }
                }
            }
            auto& sheet=loadPicture(picture);
            const auto crop=sheet.cells.at(cell);
            if(index==0){
                const int anchorView=art.direction>=0?art.direction:restSector;
                boot=float(pearlAxis[anchorView][cell])*float(sheet.width)/1774.f;
                soleHeight=.003f-1.5f*height/std::max(1.f,crop.bottom-crop.top-1.f);
            }
            const bool fixedStance=index>=0&&index<static_cast<int>(CrewWalkMemberCount)&&!art.ground&&restSector>=0;
            if(fixedStance){
                // These idle sheets are tightly trimmed with two transparent
                // border texels. Drop the border, leaving the ink on the deck.
                soleHeight=.003f-1.5f*height/std::max(1.f,crop.bottom-crop.top-1.f);
            }
            const float pivot=boot<0.f?.5f:(boot-crop.left)/(crop.right-crop.left);
            if(restSector>=0&&art.direction<0&&motion&&motion->pivotCell>=0){
                // A foot can roll from heel to ball while the pressure point
                // stays fixed on the floor. Fit the footprint in its own axes,
                // moving the painted figure only for the residual displacement.
                const V root=at;
                const V target=root+motion->pivotOffset;
                const auto padsAt=[&](V centre){
                    const V toward=unit(V{eye.x-centre.x,0,eye.z-centre.z});
                    return stationaryPads(index,restSector,centre,toward,height);
                };
                const auto metric=[](const RestPads& pads,V offset){
                    const V depthAxis{pads.across.z,0,-pads.across.x};
                    const float transverse=dot(offset,pads.across)/std::max(.001f,pads.radius);
                    const float longitudinal=dot(offset,depthAxis)/std::max(.001f,pads.reach);
                    return std::sqrt(transverse*transverse+longitudinal*longitudinal);
                };
                constexpr float limit=.68f;
                const auto correction=[&](const RestPads& pads,V demand){
                    const float radius=metric(pads,demand);
                    // Soft onset across the heel, asymptotic at the sole rim.
                    const float fraction=limit/std::sqrt(limit*limit+radius*radius);
                    return demand*(1.f-fraction);
                };
                // A longer reach along the sole can absorb more of the turn.
                // Compare actual body shifts at the same loaded point, then
                // keep that boot throughout the billboard-axis refinement.
                const auto initial=padsAt(root);
                const V shiftA=correction(initial,target-initial.a);
                const V shiftB=correction(initial,target-initial.b);
                const bool useA=dot(shiftA,shiftA)<=dot(shiftB,shiftB);
                at=root+(useA?shiftA:shiftB);
                for(int pass=1;pass<4;++pass){
                    const auto fit=padsAt(at);
                    const V restPoint=(useA?fit.a:fit.b)-(at-root);
                    at=root+correction(fit,target-restPoint);
                }
                const auto pads=padsAt(at);
                crewDraws.resting[slot]=pads;
                auto& plant=turnPlants[index];
                plant.base=at;
                plant.foot=useA?0:1;
                plant.load=motion->pivotLoad;
                plant.soleCentre=useA?pads.a:pads.b;
                const V travel=target-plant.soleCentre;
                const float measured=metric(pads,travel);
                plant.pressure=plant.soleCentre+travel*(limit/std::max(limit,measured));
                plant.footprintRadius=metric(pads,plant.pressure-plant.soleCentre);
            }
            if(sightReviewMode==2&&index==3&&!motion)return;
            if(motion){
                // Re-seat a planted turn after the horizontal pivot correction.
                // A trailing actor retains its own support while the hero changes decks.
                at.y=game.contactDeckHeight(at,index);
                auto& plant=turnPlants[index];
                if(plant.foot>=0){
                    plant.base=at;
                    plant.soleCentre.y=game.contactDeckHeight(plant.soleCentre,index);
                    plant.pressure.y=game.contactDeckHeight(plant.pressure,index);
                }
            }
            bool crossesPlayer=false;
            float opacity=1.f;
            const V chest=at+V{0,height*.50f,0};
            const float depth=layerDistance(chest);
            float screenX=0,screenY=0;
            const float relativeSize=subjectDepth/std::max(.12f,depth);
            if(subjectVisible&&depth<subjectDepth-.18f){
                // Keep world scale fixed. Clear a foreground cel before it can fill the lens.
                const float lensClearance=crewLensClearance(relativeSize);
                opacity=lensClearance;
                // Alpha for the whole actor still describes physical lens
                // clearance. The shader alone clears the player's silhouette.
                // Leave the boots, contact shadows and coat solid elsewhere.
                crossesPlayer=protectPlayer&&opacity>.015f&&project(chest,screenX,screenY)&&
                    std::abs(screenX-subjectX)<static_cast<float>(width)*.46f&&
                    std::abs(screenY-subjectY)<static_cast<float>(this->height)*.72f;
            }
            if(motion&&(traceCrewFraming||(art.ground&&subjectVisible&&relativeSize>1.21f&&opacity>.015f))){
                D2D1_RECT_F silhouette{};
                const bool projected=projectCrewSilhouette(at+V{0,soleHeight,0},eye,height,pivot,crop,
                    sheet.inkBounds.at(cell),silhouette);
                const float section=std::max(1.f,silhouette.right-silhouette.left);
                const float clipped=std::max({0.f,-silhouette.left,silhouette.right-width})/section;
                const float close=smooth((relativeSize-1.60f)/.31f);
                if(projected&&subjectVisible&&art.ground)
                    opacity=std::min(opacity,1.f-close*smooth((clipped-.54f)/.34f));
                if(traceCrewFraming){
                    const bool inFrame=projected&&silhouette.left>width*.007f&&silhouette.right<width*.993f&&
                        silhouette.top>this->height*.035f&&silhouette.bottom<this->height*.973f;
                    crewFraming[index]={relativeSize,opacity,inFrame};
                }
            }
            if(closeFight&&subjectVisible&&depth<subjectDepth-.18f){
                // A stationary crew member and a moving follower use the same lens limits.
                // Keep full scale and fade before the silhouette reaches the near plane.
                const float nearFade=1.f-smooth((relativeSize-1.26f)/.30f);
                opacity=std::min(opacity,nearFade);
                if(depth<=.26f)opacity=0.f;
                if(opacity>.015f){
                    D2D1_RECT_F bounds{};
                    if(projectCrewSilhouette(at+V{0,soleHeight,0},eye,height,pivot,crop,sheet.inkBounds.at(cell),bounds)){
                        const float span=std::max(1.f,bounds.right-bounds.left);
                        const float clip=std::max({0.f,-bounds.left,bounds.right-float(width)})/span;
                        const float excess=smooth((relativeSize-1.13f)/.24f);
                        opacity=std::min(opacity,1.f-smooth((clip-.13f)/.31f)*excess);
                    }
                }
                if(opacity<=.015f)++firstWatchCutaways;
                else firstWatchForeground=std::max(firstWatchForeground,relativeSize);
            }
            if(motion){
                // Only discard a fully hidden silhouette. At a deck edge keep
                // both depth passes alive so the visible portion is preserved.
                const V across=unit(V{at.z-eye.z,0,eye.x-at.x})*(height*.16f);
                const bool blocked=deckOccludesLayer(at,height)&&deckOccludesLayer(at+across,height)&&
                                   deckOccludesLayer(at-across,height);
                if(blocked||depth<=.10f)opacity=0.f;
                if((index==0||index==1)&&!attendant){
                    const size_t role94=static_cast<size_t>(index);
                    const auto& prior93=previousLens94[role94];
                    // Release only a lower-deck lens obstruction, within one
                    // character height. A closer obstruction wins immediately.
                    const bool track93=crewStep93>0.f&&protectPlayer&&subjectVisible&&!closeFight&&
                        game.s.chapter==1&&game.s.shipDeck==ShipDeck::Lower&&
                        game.followerDeck[role94]==ShipDeck::Lower&&game.grounded&&!blocked&&
                        depth>.10f&&subjectDepth>.10f&&subjectDepth<height;
                    const bool same93=track93&&prior93.tracked&&
                        length(at-prior93.root)<=.36f+9.6f*crewStep93&&
                        length(eye-prior93.camera)<=.40f+21.f*crewStep93;
                    const float wanted93=opacity;
                    constexpr float releaseSeconds93=.10f;
                    // Anticipate only Xu moving into the lens. Measure the signed
                    // distance to the existing full-clear plane in camera space.
                    const float cutoff96=subjectDepth/(lensStart96+lensBand96);
                    const float gap96=depth-cutoff96;
                    const float span96=subjectDepth-cutoff96;
                    float closing96=0.f,cap96=1.f;
                    if(index==1&&same93&&span96>.18f&&prior93.span96>.18f){
                        closing96=(prior93.gap96-gap96)/crewStep93;
                        if(closing96>0.f&&gap96>0.f&&gap96<span96&&opacity>.015f){
                            // Blend in the approach ramp only for motion fast enough
                            // to cross the foreground within a few frames.
                            const float rate96=smooth(2.f*releaseSeconds93*closing96/span96);
                            cap96=mix(1.f,crossingWeight97(gap96/span96),rate96);
                            opacity=std::min(opacity,cap96);
                        }
                    }
                    if(same93&&opacity>prior93.shown&&opacity>.015f){
                        opacity=std::min(opacity,prior93.shown+crewStep93/releaseSeconds93);
                    }
                    lensActors94[role94]={at,eye,wanted93,opacity,crewStep93,track93,same93,
                                          gap96,span96,closing96,cap96};
                }
                actorFeet[index+1]={false,blocked,opacity,at,at.y};
                if(inspectNear87){
                    auto& o87=actorFeet[index+1];
                    o87.rise87=height;o87.depth87=depth;o87.relativeSize87=relativeSize;
                }
            }
            crewDraws.actorVisibility[slot]=opacity;
            if(opacity<=.015f)return;
            const bool useSight=crossesPlayer&&crewDraws.sightTexture&&sightReviewMode!=1&&sightReviewMode!=3;
            if(inspectNear87&&motion)actorFeet[index+1].nearSight87=useSight;
            auto& vertices=(crossesPlayer||opacity<.995f)?foreground.emplace_back(ForegroundCel{picture,depth,{}}).vertices:batches[picture];
            const size_t vertexCount=vertices.size();
            const bool holdPearl=index==0&&pearlReviewMode==2;
            const bool pearlStride=index==0&&art.direction>=0;
            const int fabricSector=pearlStride?art.direction:restSector;
            XMFLOAT4 flow{};
            if(!holdPearl&&(art.direction<0||pearlStride)){
                flow=crewDrapeMotion(index,fabricSector,motion,pearlStride);
            }
            // Only Lin's side and rear cels have isolated locks. The face,
            // hands and shoe registration remain as painted. The white hem trails.
            if(index==0&&!attendant&&!holdPearl&&fabricSector>=0&&game.s.chapter<=2){
                const V at105=at+origin;
                const float step105=pearlStride?.72f:1.f;
                const V hem105=saltDraft105(game,at105,time,.47f)*(.059f*step105);
                const V locks105=fabricSector<=2?
                    saltDraft105(game,at105,time,0.f)*(.067f*step105*(fabricSector==2?.82f:1.f)):V{};
                flow.x+=locks105.x;flow.y+=locks105.z;flow.z+=hem105.x;flow.w+=hem105.z;
            }
            // Use the selected drawing, including during the four-cell stride.
            // Keep hands, knees and shoe anchors outside the displaced bands.
            const int dressView=index!=0?0:(fabricSector==2?1:(fabricSector<2?2+fabricSector:4));
            if(index>=0&&index<4&&motion)submittedDrape[index]=flow;
            const V celGrade86=motion?bootPlane(game,index,at,at):V{};
            V shenHead141{},shenShoulder141{};
            if(index==2&&!motion&&!attendant&&game.thirdKnock141.live&&game.s.chapter==1){
                const V toGrille141=unit(V{Game::thirdKnockGrille141.x-at.x,0.f,Game::thirdKnockGrille141.z-at.z});
                const auto speaking141=ThirdKnockStory141::pose(game.time-game.thirdKnock141.started);
                shenHead141=toGrille141*speaking141.headTowardSourceM;
                shenShoulder141=toGrille141*(-speaking141.shoulderAwayM);
            }
            if(index==WallPoem147::member&&!attendant&&!motion&&game.s.chapter==1&&
                game.s.shipDeck==ShipDeck::Lower&&game.wallPoem147.responding()&&
                !bit(game.s.crew,WallPoem147::member)){
                const V turn147=unit(V{WallPoem147::faceX-at.x,0.f,WallPoem147::z-at.z});
                const auto& visit147=game.wallPoem147;
                const float focus147=smooth((visit147.progress-.77f)/.23f);
                // Upper-body response only; position, stance and planted feet retain the station.
                shenHead141=turn147*(.052f*focus147);
                shenShoulder141=turn147*(-.035f*focus147);
            }

            appendWorldCel(vertices,sheet,cell,at+origin+V{0,soleHeight,0},eye+origin,
                height,false,0.f,pivot,useSight?2.f+opacity:opacity,(art.ground||fixedStance)?nullptr:motion,flow,dressView,
                XMFLOAT4{},celGrade86,shenHead141,shenShoulder141);
            if(vertices.size()>vertexCount){
                crewDraws.submittedAt[slot]=at;
                crewDraws.submittedGrade[slot]=celGrade86;
                crewDraws.submittedAspect[slot]=restSector;
                crewDraws.submittedArt[slot]=art;
                crewDraws.submittedMotion[slot]=motion;
                crewDraws.submittedHeight[slot]=height;
                crewDraws.submitted[slot]=true;
                if(motion){
                    auto& sent86=actorFeet[index+1];
                    if(inspectActorShadowPixels&&inspectNear87)
                        for(size_t k87=vertexCount;k87<vertices.size();++k87)
                            if(vertices[k87].material==92.f)vertices[k87].material=920.f+static_cast<float>(index);
                    sent86.submitted=true;
                    sent86.aspect=restSector;
                    sent86.sector=art.direction>=0?art.direction:restSector;
                    sent86.sheet=static_cast<int>(picture);
                    sent86.cell=cell;
                    sent86.gradeX=celGrade86.x;
                    sent86.gradeZ=celGrade86.z;
                }
            }
            if(vertices.size()>vertexCount&&crewDraws.used<crewDraws.casts.size()){
                const V inkView=unit(V{eye.x-at.x,0,eye.z-at.z});
                const V inkSide{-inkView.z,0,inkView.x};
                if(restSector>=0&&art.direction<0&&(!motion||turnPlants[index].foot<0))
                    crewDraws.resting[slot]=stationaryPads(index,restSector,at,inkView,height);
                if(motion&&crewDraws.resting[slot].radius>0.f){
                    auto& pads=crewDraws.resting[slot];
                    pads.a.y=game.contactDeckHeight(pads.a,index);
                    pads.b.y=game.contactDeckHeight(pads.b,index);
                }
                const float inkWidth=height*(crop.right-crop.left)/(crop.bottom-crop.top);
                crewDraws.halfSheet[slot]=inkWidth*(std::max(pivot,1.f-pivot)+.04f)+height*.10f;
                const V inkWorld=at+origin;
                const float deckLight=game.flightGangwayLinked()?smooth((game.worldPlayerAt().z-(GangwayHatchZ-9.f))/(GangwayShoreZ-GangwayHatchZ+9.f)):
                    game.s.chapter>=2?1.f:0.f;
                const V lightAxis=unit(V{mix(.55f,.48f,deckLight),0,mix(.43f,.55f,deckLight)});
                const float transverse=std::abs(dot(inkSide,lightAxis));
                const float confidence=smooth((transverse-.095f)/.235f);
                auto& inkDraw=crewDraws.casts[crewDraws.used++];
                inkDraw.base={inkWorld.x,inkWorld.y,inkWorld.z,height};
                inkDraw.uv={(crop.left+.5f)/sheet.width,(crop.top+.5f)/sheet.height,
                            (crop.right-crop.left-1.f)/sheet.width,(crop.bottom-crop.top-1.f)/sheet.height};
                if(!attendant&&index>=0&&index<4){
                    crewVisibleSector[index]=art.direction>=0?art.direction:restSector;
                    crewReflected[index]=inkDraw.uv.z<0.f;
                    crewVisibleSheet[index]=static_cast<int>(picture);
                    crewVisibleCell[index]=cell;
                }
                inkDraw.side={inkSide.x,inkSide.z,1.f/std::max(inkWidth,.001f),opacity};
                inkDraw.anchor={pivot,soleHeight,confidence,static_cast<float>(dressView)};
                inkDraw.drape=flow;
                if(index==0&&motion){
                    boundPearlDrape=inkDraw.drape;
                    pearlStrideBound=pearlStride;
                }
                inkDraw.texture=prepareWorldTexture(sheet);
                inkDraw.member=slot;inkDraw.view=art.direction;inkDraw.cell=cell;
            }
            if(restSector>=0&&motion&&vertices.size()>vertexCount&&project(chest,screenX,screenY)){
                if(art.direction>=0)crewPoseSelections[art.direction][index]|=1u<<cell;
                else{
                    // Axial sheets use cells 0..3. The diagonal sheets have
                    // their own cells 0..3, so record their unique view ids.
                    const int standingView=restSector>=4?restSector:cell;
                    crewStandingSelections[index]|=1u<<standingView;
                }
            }
        };
        game.forStops([&](const Stop& member){
            if(member.kind==Kind::Crew&&game.visible(member)&&member.index>=0&&member.index<8&&
               member.index!=captureExcludedStation)
                append(member.index,game.locate(member));
        });
        game.forFlightFollowers([&](int index,V at){
            if(index!=captureExcludedStation)append(index,at,&game.followerStride[index]);
        });
        if(game.s.chapter==2&&horizontal(game.s.at,game.locate(tideStops()[0]))<40.f)
            append(0,shoreContactPoint(tidePostAttendant()),nullptr,true);
    }
    void submitDepthCrew(CrewDrawList& crewDraws){
        for(const auto& [picture,vertices]:crewDraws.batches)
            sendWorldCels(loadPicture(picture),vertices);
        crewCelsDrawn=true;
    }
    void submitForegroundCrew(CrewDrawList& crewDraws){
        auto& foreground=crewDraws.foreground;
        if(foreground.empty())return;
        using ForegroundCel=CrewDrawList::ForegroundCel;
        std::sort(foreground.begin(),foreground.end(),[](const ForegroundCel& left,const ForegroundCel& right){
            return left.depth>right.depth;
        });
        context->PSSetShaderResources(12,1,&crewDraws.sightTexture);
        context->PSSetSamplers(2,1,postSampler.GetAddressOf());
        for(const auto& item:foreground)sendWorldCels(loadPicture(item.picture),item.vertices,true);
        ID3D11ShaderResourceView* noSightTexture=nullptr;
        context->PSSetShaderResources(12,1,&noSightTexture);
    }
    // The segmented lens and trim do not change with the camera. Keep their
    // vertices in the renderer, and rebuild only when the origin or crew changes.
    Mesh rendezvousDeck;
    V rendezvousAnchor{};
    bool rendezvousQuiet=false;
    void drawDepthShipStations(const Game& game,V origin){
        Mesh console;
        if(!game.aboardRecall()&&game.s.shipDeck==ShipDeck::Lower&&
           (game.s.at.z>14.f||game.bridge.phase)&&bridgeGuides&&bridgeGuideCount){
            bindDraw(bridgeGuides.Get(),bridgeGuideCount);
            bridgeGuidesDrawn=true;
        }
        if(game.s.shipDeck==ShipDeck::Lower){
            const V rvAt=game.locate(flightStops()[0])+origin;
            const bool rvQuiet=(game.s.crew&1u)!=0u;
            const bool rvRefresh=rendezvousDeck.vertices.empty()||rvQuiet!=rendezvousQuiet||
                rvAt.x!=rendezvousAnchor.x||rvAt.y!=rendezvousAnchor.y||rvAt.z!=rendezvousAnchor.z;
            Mesh& rvMesh=rendezvousDeck;
            const float rvTurn=6.28318530718f;
            const auto rvPoint=[&](float a,float radius,float rvLift)->V{
                return V{rvAt.x+radius*std::cos(a),rvAt.y+rvLift,rvAt.z+radius*std::sin(a)};
            };
            const auto rvArc=[&](float first,float span,int count,float inner,float outer,float h,V colour,float mat){
                V a=rvPoint(first,inner,h),d0=rvPoint(first,outer,h);
                for(int k=1;k<=count;++k){
                    const float t=first+span*static_cast<float>(k)/static_cast<float>(count);
                    const V b0=rvPoint(t,inner,h),c0=rvPoint(t,outer,h);
                    rvMesh.quad(a,b0,c0,d0,colour,mat);
                    a=b0;d0=c0;
                }
            };
            if(rvRefresh){
                rendezvousAnchor=rvAt;
                rendezvousQuiet=rvQuiet;
                rvMesh.vertices.clear();
                rvMesh.vertices.reserve(4096);
                const V rvGunmetal{.046f,.103f,.147f},rvBrass{.72f,.44f,.16f};
                const V rvIce{.22f,.83f,.89f};
                const V rvGold=rvQuiet?V{.21f,.45f,.50f}:V{1.f,.733f,.226f};
                rvArc(0.f,rvTurn,96,1.06f,1.44f,.017f,rvGunmetal,0.f);
                rvArc(0.f,rvTurn,96,1.075f,1.105f,.023f,rvBrass,0.f);
                rvArc(0.f,rvTurn,96,1.375f,1.414f,.024f,rvBrass,0.f);
                for(int j=0;j<12;++j){
                    const float theta=rvTurn*static_cast<float>(j)/12.f;
                    rvArc(theta+.035f,rvTurn/12.f-.070f,8,1.161f,1.326f,.027f,rvGold,2.f);
                    rvArc(theta-.011f,.022f,1,1.128f,1.341f,.028f,rvIce,2.f);
                    if(j%3==0){
                        rvArc(theta-.168f,.336f,8,1.488f,1.521f,.020f,rvIce,2.f);
                        for(int side=-1;side<=1;side+=2){
                            const float s0=static_cast<float>(side);
                            const V tip=rvPoint(theta,.792f,.026f),heel=rvPoint(theta,.886f,.026f);
                            const V shoulder=rvPoint(theta+s0*.173f,1.012f,.026f);
                            const V notch=rvPoint(theta+s0*.136f,1.021f,.026f);
                            if(side>0) rvMesh.quad(tip,shoulder,notch,heel,rvGold,2.f);
                            else rvMesh.quad(tip,heel,notch,shoulder,rvGold,2.f);
                        }
                    }
                }
            }
            const auto rvBaseCount=rvMesh.vertices.size();
            // Finish both replies inside the 820 ms link window. The dialogue
            // holds simulation time, so no expanding band can freeze on screen.
            if(!rvQuiet&&deckReplyAge>=0.f&&deckReplyAge<.82f){
                const float phase=deckWavePhase();
                if(phase>0.f&&phase<1.f){
                    const float envelope=std::sin(phase*3.14159265f);
                    const float radius=1.49f+.81f*phase*(2.f-phase);
                    const float bandWidth=.145f*envelope;
                    const V flare{1.f,.73f+.17f*envelope,.23f+.20f*envelope};
                    rvArc(0.f,rvTurn,112,radius,radius+bandWidth,.039f,flare,2.f);
                    rvArc(0.f,rvTurn,96,1.159f,1.328f,.041f,flare,2.f);
                }
            }
            // Submit the light before the first console clears its own scratch
            // mesh. The same depth buffer occludes the floor behind actors.
            uploadWorldVertices(rvMesh.vertices);
            bindDraw(celQuad.Get(),static_cast<UINT>(rvMesh.vertices.size()));
            rvMesh.vertices.resize(rvBaseCount);
        }
        console.vertices.reserve(480);
        game.forStops([&](const Stop& stop){
            if(!isShipServiceConsole(stop.kind)||!game.visible(stop))return;
            const V at=game.locate(stop);
            float x,y;
            if(!project(at,x,y)&&!project(at+V{0,1.55f,0},x,y))return;
            const V tint=stop.kind==Kind::Reactor?
                (game.s.reactor?rgb(137,232,185):rgb(190,128,64)):
                stop.kind==Kind::ShipOrder&&game.visited(stop)?rgb(149,224,192):stop.color;
            console.vertices.clear();
            appendShipServiceConsole(console,at+origin,stop.kind,tint);
            uploadWorldVertices(console.vertices);
            bindDraw(celQuad.Get(),static_cast<UINT>(console.vertices.size()));
        });
        shipStationsDrawn=true;
    }
    void drawGlassBreathInlay(const Game& game){
        using Visit = Game::GlassBreathVisit;
        const auto& v = game.glassBreath;
        if(game.s.chapter!=2 || v.beat==Visit::Off) return;
        const auto& frame=shoreEchoLayouts()[2].frame;
        const auto& grid=shoreSurfaceGrid();
        Mesh mesh;
        mesh.vertices.reserve(1008);
        const auto floorPoint=[&](float u,float z,float lift){
            V a=frame.point(u,0,z);
            // The engraved lights can be read as reflections on the existing
            // water plane when submerged. Never lift the glass mesh or the player.
            a.y=std::max(grid.height(a.x,a.z)+lift,WATER+.008f);
            return a;
        };
        // The original glass already follows the same grid. Place a hairline
        // above its actual facets; depth tests in world space, never a HUD overlay.
        const auto band=[&](float u,float z,float inner,float width,float start,
                            float arc,int n,V tint,float lift){
            const auto p=[&](float a,float rad){
                return floorPoint(u+rad*std::cos(a),z+rad*std::sin(a),lift);
            };
            for(int i=0;i<n;++i){
                const float a=start+arc*float(i)/n,b=start+arc*float(i+1)/n;
                mesh.quad(p(a,inner),p(b,inner),p(b,inner+width),p(a,inner+width),tint);
            }
        };
        const V chalk=rgb(234,228,195),aqua=rgb(105,220,218),gold=rgb(243,193,119);
        const float oscill=.5f+.5f*std::sin((game.time-v.started)*3.1f);
        if(v.beat==Visit::First || v.beat==Visit::Second){
            const bool second=v.beat==Visit::Second;
            const float z=second?1.12f:-1.12f;
            const V tint=mix(second?gold:aqua,chalk,.22f+.22f*oscill);
            // One notch on near bank, twin notches on far bank: readable without hue.
            band(0,z,.27f,.098f,.12f,2.f*PI-.26f,20,tint,.090f);
            if(second)band(0,z,.42f,.067f,PI*.25f,PI*1.5f,16,tint,.090f);
            if(v.hold>.015f)band(0,z,.18f,.047f,PI*.5f,2.f*PI*sat(v.hold/.27f),14,chalk,.094f);
        }
        const float t=game.time-(v.beat==Visit::Answer?v.answerAt:v.firstAt);
        const bool exhale=v.beat==Visit::Answer;
        if(t>=0.f && t<(exhale?2.35f:1.55f)){
            const float life=exhale?2.35f:1.55f;
            const float k=smooth(t/life);
            const float centre=exhale?.13f+1.35f*k:1.4f-1.25f*k;
            const float tail=std::min(1.f,std::max(0.f,(life-t)/.57f));
            const V tint=mix(rgb(86,134,146),exhale?gold:aqua,tail);
            // Both responses stay on the sealed glass; the second opens outward.
            for(int piece=0;piece<3;++piece)
                band(0,0,centre,.065f*tail+.009f,piece*(2.f*PI/3.f)+.065f,
                     2.f*PI/3.f-.13f,11,tint,.088f);
        }
        if(mesh.vertices.empty())return;
        uploadWorldVertices(mesh.vertices);
        bindDraw(celQuad.Get(),static_cast<UINT>(mesh.vertices.size()));
    }


    Microsoft::WRL::ComPtr<ID3D11Buffer> postalShelf143;
    UINT postalShelfCount143=0;
    void drawPostalShelf143(const Game& game){
        if(game.s.chapter!=2||horizontal(game.s.at,game.locate(shoreStops()[1]))>24.f)return;
        if(!postalShelf143)postalShelf143=staticBuffer(PostalShelf143::makeFixture(),postalShelfCount143);
        if(postalShelf143)bindDraw(postalShelf143.Get(),postalShelfCount143);
        using Stage143=Game::PostalSort143::Phase;
        const auto& stage143=game.postalSort143;
        const float opened143=stage143.phase==Stage143::Seen?1.f:
            stage143.phase==Stage143::Press?sat((game.time-stage143.since)/.42f):0.f;
        const float lowered143=stage143.phase==Stage143::Seen?sat((game.time-stage143.since)/.56f):0.f;
        static thread_local Mesh small143;
        small143.vertices.clear();
        PostalShelf143::appendMotion(small143,opened143,lowered143,
                                    stage143.phase==Stage143::Press||stage143.phase==Stage143::Seen);
        if(!small143.vertices.empty()){
            uploadWorldVertices(small143.vertices);
            bindDraw(celQuad.Get(),static_cast<UINT>(small143.vertices.size()));
        }
    }
    std::array<ComPtr<ID3D11Buffer>,3> wallPoemMeshes147;
    std::array<UINT,3> wallPoemCounts147{};
    void drawWallPoem147(const Game& game,V origin){
        if(game.s.chapter!=1||game.s.shipDeck!=ShipDeck::Lower||
            horizontal(game.s.at,{WallPoem147::faceX,0.f,WallPoem147::z})>22.f)return;
        const float progress147=game.wallPoem147.progress;
        // Closed/fully open plates and their sculpture share one static draw each.
        // Rebuild only the rotating cover during a transition, never the engraved body.
        const unsigned mesh147=progress147<=0.f?0u:progress147>=1.f?2u:1u;
        if(wallPoemMeshes147[mesh147])bindDraw(wallPoemMeshes147[mesh147].Get(),wallPoemCounts147[mesh147]);
        if(mesh147!=1u)return;
        static thread_local Mesh movingLid147;
        movingLid147.vertices.clear();
        WallPoem147::appendLid(movingLid147,origin,progress147);
        if(!movingLid147.vertices.empty()){
            uploadWorldVertices(movingLid147.vertices);
            bindDraw(celQuad.Get(),static_cast<UINT>(movingLid147.vertices.size()));
        }
    }


    static constexpr unsigned breakwaterSteps=12u;
    ComPtr<ID3D11Buffer> breakwaterBody;
    UINT breakwaterBodyCount=0;
    std::array<ComPtr<ID3D11Buffer>,breakwaterSteps+1> breakwaterViews;
    std::array<UINT,breakwaterSteps+1> breakwaterViewCounts{};
    void drawBreakwaterLens(const Game& game){
        if(game.s.chapter!=2||std::hypot(game.s.at.x-BreakwaterLens::x,game.s.at.z-BreakwaterLens::z)>40.f)return;
        if(breakwaterBody)bindDraw(breakwaterBody.Get(),breakwaterBodyCount);
        const auto slot=static_cast<unsigned>(std::lround(sat(game.breakwaterLens.reveal)*breakwaterSteps));
        if(breakwaterViews[slot])bindDraw(breakwaterViews[slot].Get(),breakwaterViewCounts[slot]);
    }

    static constexpr unsigned passageHoodSteps=10u;
    ComPtr<ID3D11Buffer> passageHoodBase;
    UINT passageHoodBaseCount=0;
    std::array<ComPtr<ID3D11Buffer>,passageHoodSteps+1> passageHoodMeshes;
    std::array<UINT,passageHoodSteps+1> passageHoodCounts{};
    void drawPassageHood(const Game& game){
        if(game.s.chapter!=1||game.s.shipDeck!=ShipDeck::Lower||game.aboardRecall()||
           game.passageHoodGap()>23.f)return;
        if(passageHoodBase)bindDraw(passageHoodBase.Get(),passageHoodBaseCount);
        const auto slot=static_cast<unsigned>(std::lround(sat(game.passageHood.angle)*passageHoodSteps));
        if(passageHoodMeshes[slot])bindDraw(passageHoodMeshes[slot].Get(),passageHoodCounts[slot]);
    }
    static constexpr unsigned eastHandoffSteps=14u;
    ComPtr<ID3D11Buffer> eastHandoffFixture;
    UINT eastHandoffFixtureCount=0;
    static constexpr unsigned eastHandoffPhases=3u;
    std::array<std::array<ComPtr<ID3D11Buffer>,eastHandoffSteps+1>,eastHandoffPhases> eastHandoffStroke;
    std::array<std::array<UINT,eastHandoffSteps+1>,eastHandoffPhases> eastHandoffCount{};
    void drawEastHandoff(const Game& game){
        if(game.s.chapter!=4||!eastHandoffFixture||
           std::hypot(game.s.at.x-EastHandoffTouch::x,game.s.at.z-EastHandoffTouch::z)>31.f)return;
        bindDraw(eastHandoffFixture.Get(),eastHandoffFixtureCount);
        const unsigned k=game.eastHandoff.press>=1.f?eastHandoffSteps:std::min(eastHandoffSteps-1u,static_cast<unsigned>(sat(game.eastHandoff.press)*eastHandoffSteps));
        // Motion may be binned for reuse; stamping follows the real detents,
        // keeping a pressed skin until its physical tray returns into the case.
        const auto& visit=game.eastHandoff;
        const unsigned phase=visit.press<=.001f?0u:visit.age>=EastHandoffTouch::latchContact?2u:
            visit.age>=EastHandoffTouch::firstContact?1u:0u;
        if(eastHandoffStroke[phase][k])bindDraw(eastHandoffStroke[phase][k].Get(),eastHandoffCount[phase][k]);
    }
    void drawThirdKnockGrille141(const Game& game,V origin){
        const auto& listen141=game.thirdKnock141;
        if(!listen141.live||game.s.chapter!=1||game.s.shipDeck!=ShipDeck::Lower)return;
        // Mounted on the existing machine-room starboard rib. Use actual world
        // depth, not a screen sprite, spotlight or newly collidable object.
        const V loc141=Game::thirdKnockGrille141+origin;
        const auto moving141=ThirdKnockStory141::pose(game.time-listen141.started);
        Mesh relief141;relief141.vertices.reserve(30);
        const auto plate141=[&](float z0,float z1,float y0,float y1,float inset141,V shade141,float material141){
            const float x141=loc141.x-inset141;
            relief141.quad({x141,loc141.y+y0,loc141.z+z0},{x141,loc141.y+y0,loc141.z+z1},
                           {x141,loc141.y+y1,loc141.z+z1},{x141,loc141.y+y1,loc141.z+z0},shade141,material141);
        };
        plate141(-.083f,.083f,-.118f,.112f,0.f,rgb(52,70,83),18.f);
        for(unsigned i141=0;i141<3;++i141){
            const float lift141=.056f*float(i141)-.059f;
            const bool heard141=i141<listen141.heard;
            const float bright141=heard141?.66f+.34f*(1.f-smooth((game.time-listen141.lastAt)/.18f)):.06f;
            plate141(-.060f,.061f,lift141,lift141+.026f,.003f+moving141.grilleOffsetM,
                     mix(rgb(50,67,78),rgb(238,191,119),bright141),heard141?2.f:18.f);
        }
        uploadWorldVertices(relief141.vertices);
        bindDraw(celQuad.Get(),static_cast<UINT>(relief141.vertices.size()));
    }
    void drawShoreRadioLampMeshes(const Game& game,unsigned visible){
        Mesh lamps;
        lamps.vertices.reserve(480);
        for(const auto& stop:shoreRadioStops()){
            if(!(visible&(1u<<stop.index)))continue;
            const auto housing=shoreRadioHousing(stop);
            float x,y;
            if(!project(housing.at,x,y)&&!project(housing.at+V{0,housing.height,0},x,y))continue;
            const bool tower=stop.index==1||stop.index==2,recorded=game.visited(stop);
            const float phase=tower?game.shoreRadio.phase(stop.index-1,game.time):0;
            const bool ready=tower&&!recorded&&game.shoreRadio.ready(stop.index-1,game.time);
            const V tint=ready?rgb(255,213,135):recorded?rgb(141,237,209):stop.color;
            appendShoreRadioLights(lamps,stop,tint,phase,tower&&!recorded,
                stop.index==3&&recorded&&(game.s.side&ShoreRadioPublic),
                tower&&!recorded&&game.shoreRadio.held(stop.index-1,game.time));
            if(stop.index==0&&game.saltDuet145.active){
                // The display is part of the existing sloped receiver glass.
                // A long horizontal bar is copper, three uprights are porcelain.
                const float pan=SaltDuet145::blend(game.s.at.x,game.s.at.z);
                const auto mark=[&](float x0,float x1,float z0,float z1,V color){
                    const auto on=[&](float x,float z){return housing(x,.815f+(.42f-z)*(.227f/.375f),z);};
                    lamps.quad(on(x0,z1),on(x1,z1),on(x1,z0),on(x0,z0),color,3.f);
                };
                const V amber=rgb(252,215,151),pale=rgb(209,246,246),off=rgb(82,104,112);
                mark(-.40f,-.064f,.248f,.279f,off);
                mark(-.40f,-.40f+.322f*(.61f-.36f*pan),.243f,.279f,amber);
                for(int i=0;i<3;++i){
                    const float voiceX=.13f+.079f*i,barEdge=.298f;
                    mark(voiceX,voiceX+.032f,barEdge-.115f,barEdge,off);
                    mark(voiceX,voiceX+.032f,barEdge-(.058f+.021f*i)*(.68f+.32f*pan),barEdge,pale);
                }
            }
        }
        if(!lamps.vertices.empty()){
            uploadWorldVertices(lamps.vertices);
            bindDraw(celQuad.Get(),static_cast<UINT>(lamps.vertices.size()));
        }
    }
    // Bend the base into the same triangulated surface that the GPU draws.
    // Contact follows the slope while the upper illustration keeps its proportions.
    void appendShoreObject(std::vector<Vertex>& vertices,const Atlas& sheet,int cell,V at,V camera,
                           V origin,float rise,bool mirror,float opacity,float sway=0.f) const{
        const V normal=unit(V{camera.x-at.x,0,camera.z-at.z});
        if(length(normal)<.5f)return;
        const V side{-normal.z,0,normal.x};
        const auto crop=sheet.cells.at(cell);
        const float span=rise*(crop.right-crop.left)/(crop.bottom-crop.top);
        const auto& grid=shoreSurfaceGrid();
        const float datum=grid.height(at.x,at.z);
        const bool onSoil=std::abs(at.y-terrain(at.x,at.z))<.18f;
        const float sink=std::min(.16f,rise*.075f);
        constexpr int strips=8;
        std::array<Vertex,strips+1> previous{};
        for(float h:{0.f,.13f,.37f,1.f}){
            std::array<Vertex,strips+1> row{};
            for(int j=0;j<=strips;++j){
                const float u=float(j)/strips;
                const float lateral=(u-.5f)*span;
                V p=at+side*(lateral+sway*h);
                const float local=onSoil?grid.height(p.x,p.z):at.y;
                const float centre=onSoil?datum:at.y;
                const float contact=1.f-smooth(h/.42f);
                const float offset=std::clamp(local-centre,-rise*.35f,rise*.24f);
                p.y=centre+rise*h+(offset-sink)*contact;
                const float tx=mix(crop.left+.5f,crop.right-.5f,mirror?1.f-u:u)/sheet.width;
                const float ty=mix(crop.bottom-.5f,crop.top+.5f,h)/sheet.height;
                row[j]={p+origin,normal,{opacity,h,1.f},28.f,0.f,tx,ty};
                if(j&&h>0.f)
                    vertices.insert(vertices.end(),{previous[j-1],row[j-1],row[j],previous[j-1],row[j],previous[j]});
            }
            previous=row;
        }
    }
    struct TideLanternBuffer {
        V at;
        ComPtr<ID3D11Buffer> buffer;
        UINT count;
    };
    std::vector<TideLanternBuffer> tideLanterns;
    ComPtr<ID3D11Buffer> shorePathLights;
    UINT shorePathLightCount=0;
    ComPtr<ID3D11Buffer> shoreEchoPavilions;
    UINT shoreEchoCount=0;
    bool northernRecordersDrawn=false;
    ComPtr<ID3D11Buffer> wardBuilding,wardReceiving;
    UINT wardBuildingSize=0,wardReceivingSize=0;
    int wardPattern110=-1;
    bool wardBuildingDrawn=false,wardReceivingDrawn=false,wardPodDrawn=false;
    ComPtr<ID3D11Buffer> archiveCounter,archiveCollector,archiveKeyBody,archiveSeaHorn;
    UINT archiveCounterCount=0,archiveCollectorCount=0,archiveKeyCount=0,archiveHornCount=0;
    int archiveCounterVariant=-1;
    bool counterDrawn=false,collectorDrawn=false,archiveKeyDrawn=false,seaHornDrawn=false;
    ComPtr<ID3D11Buffer> recallBuoy,gangwayEntryLights;
    UINT recallBuoyCount=0,gangwayEntryCount=0;
    bool recallBuoyDrawn=false;
    bool archiveMastsDrawn=false;
    Mesh wardPodMesh;
    bool lanternsInScene=false;
    void drawTideLanterns(const Game& game){
        game.forStops([&](const Stop& stop){
            if(shoreStopCel(stop).frame!=3||!game.visible(stop))return;
            const V at=game.locate(stop);
            for(const auto& item:tideLanterns){
                if(length(item.at-at)<.01f){
                    bindDraw(item.buffer.Get(),item.count);
                    return;
                }
            }
            UINT count=0;
            auto buffer=staticBuffer(makeTideLantern(at),count);
            bindDraw(buffer.Get(),count);
            tideLanterns.push_back({at,buffer,count});
        });
    }
    void drawDepthShoreLandmarks(const Game& game,V eye,V origin,float time){
        auto& scenery=loadPicture(Picture::Scenery);
        auto& expedition=loadPicture(Picture::ExpeditionProps);
        std::vector<Vertex> vertices;
        vertices.reserve(6*std::size(ShoreLandmarks));
        for(const auto& prop:ShoreLandmarks){
            const V at{prop.x,surface(prop.x,prop.z),prop.z};
            if(groundOccludes(at,prop.size))continue;
            const float sway=prop.frame==2?std::sin(time*1.4f+prop.x)*prop.size*.025f:0.f;
            appendShoreObject(vertices,expedition,prop.frame,at,eye,origin,prop.size,prop.x>0,1.f,sway);
        }
        // The rim and the regional installations used to be painted after
        // depth resolve. Keep story effects in the overlay, but give the
        // bodies the same surface contacts and depth test as the coast.
        if(horizontal(game.s.at,game.locate(wellStops()[0]))<47.f){
            for(size_t k=0;k<std::size(wellRimLocations);++k){
                V basePoint=wellRimLocations[k];
                basePoint.y=surface(basePoint.x,basePoint.z);
                const int part=k==2||k==5?2:0;
                appendShoreObject(vertices,expedition,part,basePoint,eye,origin,part==2?1.37f:1.5f,k%2!=0,1.f);
            }
        }
        if(game.nearHarbor()){
            for(const auto& prop:coastalStrand){
                const V at{prop.x,surface(prop.x,prop.z),prop.z};
                const float sway=prop.cell==1?std::sin(time*1.7f+prop.z)*prop.height*.031f:0.f;
                appendShoreObject(vertices,expedition,prop.cell,at,eye,origin,prop.height,prop.z<16,1.f,sway);
            }
        }
        sendWorldCels(expedition,vertices);
        vertices.clear();
        std::vector<Vertex> wellBodies,riftBodies,tideBodies;
        const auto addBody=[&](std::vector<Vertex>& batch,Picture picture,int frame,V at,float rise,bool mirror){
            if(groundOccludes(at,rise))return;
            appendShoreObject(batch,loadPicture(picture),frame,at,eye,origin,rise,mirror,1.f);
        };
        game.forStops([&](const Stop& stop){
            if(!game.visible(stop))return;
            const auto k=stop.kind;
            V at=game.locate(stop);
            if(k>=Kind::WellConsole&&k<=Kind::WellGate){
                const bool gate=k==Kind::WellGate;
                addBody(wellBodies,Picture::WellAssets,gate?2:0,at,gate?6.4f:k==Kind::WellSource?3.1f:3.8f,false);
            }else if(k>=Kind::HarborSignal&&k<=Kind::HarborDock){
                const bool hut=k==Kind::HarborSignal,dock=k==Kind::HarborDock;
                addBody(tideBodies,Picture::TideProps,hut?0:dock?3:2,at,hut?5.05f:dock?4.1f:3.5f,dock&&stop.index==2);
            }else if(k>=Kind::RiftStation&&k<=Kind::RiftArena){
                const bool hut=k==Kind::RiftStation,arena=k==Kind::RiftArena;
                addBody(riftBodies,Picture::RiftProps,hut?0:arena?3:1,at,hut?4.9f:arena?2.8f:3.6f,arena);
            }else if(k>=Kind::TideEscort&&k<=Kind::TideDock){
                const bool hut=k==Kind::TideEscort,relay=k==Kind::TideRelay||k==Kind::TideReceiver;
                if(hut||k==Kind::TideFlight){
                    at.x+=hut?-1.30f:1.12f;
                    at.y=surface(at.x,at.z);
                }
                addBody(tideBodies,Picture::TideProps,hut?0:relay?2:3,at,hut?4.3f:relay?3.25f:5.1f,hut);
            }
        });
        if(!wellBodies.empty())sendWorldCels(loadPicture(Picture::WellAssets),wellBodies);
        if(!riftBodies.empty())sendWorldCels(loadPicture(Picture::RiftProps),riftBodies);
        if(!tideBodies.empty())sendWorldCels(loadPicture(Picture::TideProps),tideBodies);
        game.forStops([&](const Stop& stop){
            const auto art=shoreStopCel(stop);
            if(stop.kind==Kind::Course||stop.kind==Kind::Vault||stop.kind==Kind::Reply||art.frame==3)return;
            if(art.frame<0||!game.visible(stop))return;
            const V at=game.locate(stop);
            if(stop.kind==Kind::Echo&&(stop.index==2||stop.index==3)&&northernRecordersDrawn)return;
            if(groundOccludes(at,art.height))return;
            if(stop.kind==Kind::Echo&&(stop.index==0||stop.index==1)&&shoreEchoPavilions){
                // The inset stays in the frame as the camera orbits. Show the
                // unmirrored painting on the near side of its opaque backing.
                const auto frame=shoreEchoFrame(stop);
                const float face=dot(eye-at,frame.along)>=0.f?1.f:-1.f;
                const auto crop=scenery.cells.at(art.frame);
                const float w=crop.right-crop.left,h=crop.bottom-crop.top;
                const float scale=std::min(1.31f/w,1.04f/h);
                const auto corner=[&](float s,float t){
                    const V p=frame.point((.5f-s)*face*w*scale,4.60f+(.5f-t)*h*scale,face*.047f);
                    const float tx=mix(crop.left+.5f,crop.right-.5f,s)/scenery.width;
                    const float ty=mix(crop.top+.5f,crop.bottom-.5f,t)/scenery.height;
                    return Vertex{p+origin,frame.along*face,{1,1,1},28.f,0.f,tx,ty};
                };
                const Vertex a=corner(0,0),b=corner(1,0),c=corner(1,1),d=corner(0,1);
                vertices.insert(vertices.end(),{a,b,c,a,c,d});
                return;
            }
            appendShoreObject(vertices,scenery,art.frame,at,eye,origin,art.height,false,1.f);
        });
        sendWorldCels(scenery,vertices);
        shoreLandmarksDrawn=true;
    }
    static constexpr unsigned groveLeaders=3u,groveLimbs=7u,groveSteps=6u;
    static constexpr unsigned groveParents[groveLimbs]={0,1,2,0,1,0,1};
    static constexpr unsigned groveKnots[groveLimbs]={0,0,0,2,2,3,3};
    static constexpr size_t groveRingStride=36u;
    static constexpr size_t groveCapacity=504u+groveLimbs*(groveSteps*groveRingStride+96u);
    void appendShoreTree(std::vector<Vertex>& vertices,const Atlas& sheet,int cell,
                         const ScenicProp& tree,V camera,V origin,float opacity) const{
        const V toward=unit(V{camera.x-tree.at.x,0,camera.z-tree.at.z});
        if(length(toward)<.5f)return;
        const auto crop=sheet.cells.at(cell);
        const V side{-toward.z,0,toward.x};
        const float crownWidth=tree.size*(crop.right-crop.left)/(crop.bottom-crop.top);
        const auto& grid=shoreSurfaceGrid();
        const float ground=grid.height(tree.at.x,tree.at.z);
        // Keep broad, separated leaf masses through the middle distance. The same
        // nodes support both the full and simplified limb meshes at the transition.
        const float groveRange=horizontal(camera,tree.at);
        const float groveNear=1.f-smooth((groveRange-18.f)/34.f);
        const float groveFar=1.f-smooth((groveRange-60.f)/54.f);
        const float depthWeight=groveFar*(.73f+.27f*groveNear);
        const unsigned groveSides=groveRange<38.f?6u:3u;
        const int groveSpan=groveRange<43.f?4:2;
        const auto frame=shoreTreeFrame(cell);
        const bool flipped=tree.at.x<0.f;
        const float pivot=flipped?1.f-frame.rootU:frame.rootU;
        const float forkU=flipped?1.f-frame.forkU:frame.forkU;
        const float levels[]{0.f,.055f,.14f,.27f,frame.forkHeight,.54f,.77f,1.f};
        // Both root and fork are explicit grid corners, including on mirrored trees.
        const auto alongCard=[&](float u,float y){
            const float lateral=2.f*u-1.f;
            const float foliage=smooth((y-.23f)/.42f);
            const float curve=(.5f-lateral*lateral)*tree.size*.19f*foliage*depthWeight;
            V p=tree.at+side*(crownWidth*(u-pivot))+toward*curve;
            const float blend=1.f-smooth(y/.27f);
            const float base=blend>0.f?grid.height(p.x,p.z):ground;
            p.y=ground+tree.size*y+blend*(base-ground-.038f);
            return p;
        };
        constexpr int columns=12;
        const float leftPin=std::min(pivot,forkU),rightPin=std::max(pivot,forkU);
        const auto gridU=[&](int j){
            if(j<=4)return j==4?leftPin:leftPin*float(j)*.25f;
            if(j<=6)return j==6?rightPin:mix(leftPin,rightPin,.5f);
            return mix(rightPin,1.f,float(j-6)/6.f);
        };
        std::array<Vertex,columns+1> previous{};
        for(float h:levels){
            std::array<Vertex,columns+1> row{};
            const float crown=smooth((h-.23f)/.42f);
            for(int j=0;j<=columns;++j){
                const float u=gridU(j),lateral=2.f*u-1.f;
                const V p=alongCard(u,h);
                const float texU=flipped?1.f-u:u;
                const float tx=mix(crop.left+.5f,crop.right-.5f,texU)/sheet.width;
                const float ty=mix(crop.bottom-.5f,crop.top+.5f,h)/sheet.height;
                const V normal=unit(toward+side*(lateral*crown*.92f)+V{0,crown*(h-.53f)*1.95f,0});
                row[j]={p+origin,normal,{opacity,h,crown},25.f,0.f,tx,ty};
                if(j&&h>0.f){
                    vertices.insert(vertices.end(),{previous[j-1],row[j-1],row[j],previous[j-1],row[j],previous[j]});
                }
            }
            previous=row;
        }
        // Branches and leaf centres stay in world space. Only the face of
        // each leaf cluster turns toward the eye. Collapse into the original
        // distant illustration gradually, before increasing its draw cost.
        if(depthWeight<.012f)return;
        const float h=tree.size;
        const V root{tree.at.x,ground,tree.at.z};
        const float growth=smooth((depthWeight-.012f)/.988f);
        const V groveLift{0.f,1.f,0.f};
        // Three leaders grow from the illustration. The four younger limbs
        // start at real nodes of these leaders, even as the crown changes LOD.
        const V junction=alongCard(forkU,frame.forkHeight);
        // Every branch shares the same section angles at this tree's current LOD.
        struct RingSample{float cosine,sine,u;};
        std::array<RingSample,6> ringSamples{};
        for(unsigned k=0;k<groveSides;++k){
            const float angle=2.f*PI*float(k)/float(groveSides);
            ringSamples[k]={std::cos(angle),std::sin(angle),float(k)/float(groveSides)};
        }
        std::array<std::array<V,groveSteps+1>,groveLeaders> leaders{};
        for(unsigned index=0;index<groveLimbs;++index){
            const ShoreBough limb=shoreBough(tree,ground,index);
            const V endPoint=mix(junction,limb.tip,growth);
            const bool major=index<groveLeaders;
            const V baseNode=major?junction:leaders[groveParents[index]][groveKnots[index]];
            const V span=endPoint-baseNode;
            const V wind=unit(V{root.z-limb.tip.z,0,limb.tip.x-root.x});
            const float twist=tree.at.x*.61f+tree.at.z*.38f+float(index)*2.399963f;
            const float twistSin=std::sin(twist),ringShade=.5f+.5f*twistSin;
            const float reach=h*growth*(major?1.f:.59f);
            const float curl=(.032f+.014f*std::cos(twist*2.f))*(twistSin<0.f?-1.f:1.f);
            // Alternate the outward bend with a shallow dip and a new upright tip.
            const V sweep=wind*(curl*reach);
            const V lift{0,reach,0};
            std::array<V,groveSteps+1> nodes{};
            nodes[0]=baseNode;
            // A cubic sweep with a gentle upright finish. The two control
            // points vary with the limb's azimuth instead of forming a zigzag.
            const V firstControl=baseNode+span*.22f+sweep*2.22f+lift*(.059f+.021f*twistSin);
            const V lastControl=baseNode+span*.85f-sweep*.82f-lift*(.083f+.017f*std::cos(twist));
            for(unsigned knot=1u;knot<groveSteps;++knot){
                const float t=float(knot)/float(groveSteps),u=1.f-t;
                nodes[knot]=baseNode+(firstControl-baseNode)*(3.f*u*u*t)
                           +(lastControl-baseNode)*(3.f*u*t*t)+span*(t*t*t);
            }
            nodes[groveSteps]=endPoint;
            if(major)leaders[index]=nodes;
            const float thickness=reach*(.0129f+.0015f*twistSin)*(major?1.f:.81f);
            constexpr float girth[groveSteps+1]={1.f,.87f,.79f,.6f,.435f,.259f,.089f};
            // Parallel transport keeps the facets aligned. Adjacent segments
            // use exactly the same end ring, including its normals and UVs.
            std::array<Vertex,7> lowerRing{};
            V ridgeAxis=wind;
            for(unsigned j=0;j<=groveSteps;++j){
                const V axisDir=unit(nodes[j==groveSteps?j:j+1]-nodes[j==0?0:j-1]);
                ridgeAxis=unit(ridgeAxis-axisDir*dot(ridgeAxis,axisDir));
                if(length(ridgeAxis)<.5f)ridgeAxis=unit(cross(axisDir,std::abs(axisDir.y)>.9f?V{1,0,0}:V{0,1,0}));
                const V ringUp=unit(cross(ridgeAxis,axisDir));
                std::array<Vertex,7> upperRing{};
                for(unsigned k=0;k<groveSides;++k){
                    const auto& sample=ringSamples[k];
                    const V n=ridgeAxis*sample.cosine+ringUp*sample.sine;
                    upperRing[k]={nodes[j]+origin+n*(thickness*girth[j]),n,
                                  {opacity,ringShade,0},67.f,0.f,sample.u,float(j)/float(groveSteps)};
                }
                upperRing[groveSides]=upperRing[0];upperRing[groveSides].u=1.f;
                if(j>0u)for(unsigned k=0;k<groveSides;++k){
                    vertices.insert(vertices.end(),{lowerRing[k],upperRing[k],lowerRing[k+1],
                        lowerRing[k+1],upperRing[k],upperRing[k+1]});
                }
                lowerRing=upperRing;
            }
            const float seed=float(index)*1.731f+tree.at.z*.56f;
            const V outward=unit(V{limb.tip.x-root.x,0,limb.tip.z-root.z});
            const V groveTangent{-outward.z,0.f,outward.x};
            // Each tuft has its own fixed branch plane. A shallow curvature keeps
            // the original leaf brushwork readable through oblique views.
            const auto groveFan=[&](V svCentre,float svRadius,float svKey,float svSway,int svCells,bool svMirror){
                const float svPatchU=(cell==0?.425f:.56f)+.087f*std::sin(svKey);
                const float svPatchV=(cell==0?.812f:.804f)+.024f*std::cos(svKey);
                const V svDirection=unit(toward+outward*(.31f*svSway)+groveTangent*(.21f*std::sin(svKey)));
                const V svAcross{-svDirection.z,0.f,svDirection.x};
                const float svTilt=.084f*std::sin(svKey)+.046f*dot(svAcross,groveTangent);
                std::array<Vertex,5> svLast{};
                for(int svJ=0;svJ<=svCells;++svJ){
                    std::array<Vertex,5> svCurrent{};
                    const float svY=2.f*float(svJ)/float(svCells)-1.f;
                    for(int svK=0;svK<=svCells;++svK){
                        const float svX=2.f*float(svK)/float(svCells)-1.f;
                        const float svArch=.33f*(1.f-svX*svX-svY*svY);
                        const V svPos=svCentre+svAcross*(svRadius*svX)+groveLift*(svRadius*(svY*.542f+svTilt*svX))+
                                      svDirection*(svRadius*svArch);
                        const V svNormal=unit(outward*.61f+svDirection*.23f+svAcross*(svX*.68f)+groveLift*(.49f+svY*.91f));
                        const float svU=svPatchU+(svMirror?-.217f:.217f)*svX;
                        const float svV=svPatchV+.144f*svY;
                        const float svTX=mix(crop.left+.5f,crop.right-.5f,svU)/sheet.width;
                        const float svTY=mix(crop.bottom-.5f,crop.top+.5f,svV)/sheet.height;
                        svCurrent[svK]={svPos+origin,svNormal,{opacity,svX,svY},66.f,0.f,svTX,svTY};
                        if(svK&&svJ)vertices.insert(vertices.end(),{svLast[svK-1],svCurrent[svK-1],svCurrent[svK],
                            svLast[svK-1],svCurrent[svK],svLast[svK]});
                    }
                    svLast=svCurrent;
                }
            };
            const float svCrown=limb.radius*growth*(cell==0?1.03f:1.08f)*(.99f+.093f*std::cos(twist));
            groveFan(endPoint,svCrown,seed,1.f,groveSpan,(index%2u)!=0u);
            // Smaller sunward and shaded sprays sit directly on intermediate nodes.
            // Fade geometry by size before retiring distant detail.
            if(groveNear>.045f){
                const unsigned svFork=major?4u:5u;
                const float svSide=index%2u?1.f:-1.f;
                const V svOffset=groveTangent*(svSide*.32f*svCrown*groveNear);
                groveFan(nodes[svFork]+svOffset,svCrown*(major?.74f:.56f)*groveNear,
                         seed+2.38f,-.82f,2,(index%2u)==0u);
            }
        }
    }
    void drawDepthShoreScenery(const Game& game,V eye,V origin,bool showPlayer,std::vector<Vertex>& fading){
        auto& art=loadPicture(Picture::Scenery);
        std::vector<Vertex> vertices;
        vertices.reserve(784u*scenery().size());
        const V actor=game.s.at+V{0,2.21f,0};
        const int tuning=game.nearbyShoreRadioPost();
        V lamp{};
        if(tuning>=0){
            const auto housing=shoreRadioHousing(shoreRadioStops()[tuning+1]);
            lamp=housing.at+V{0,housing.height-.15f,0};
        }
        struct FadingProp{const ScenicProp* prop;int cell;float depth,opacity;};
        std::vector<FadingProp> foreground;
        for(const auto& prop:scenery()){
            float px=0,py=0;
            if(!project(prop.at,px,py)&&!project(prop.at+V{0,prop.size,0},px,py))continue;
            const int cell=prop.tree?(prop.hue<.5f?0:1):2;
            if((showPlayer||tuning>=0)&&horizontal(eye,prop.at)<24.f){
                const V normal=unit(V{eye.x-prop.at.x,0,eye.z-prop.at.z});
                const V side{-normal.z,0,normal.x};
                const auto crop=art.cells.at(cell);
                const float half=.5f*prop.size*(crop.right-crop.left)/(crop.bottom-crop.top);
                const float rootU=prop.tree?shoreTreeFrame(cell).rootU:.5f;
                const float cardCentre=(prop.at.x<0.f?rootU-.5f:.5f-rootU)*2.f*half;
                const float planeDepth=dot(prop.at-eye,normal);
                const auto blockage=[&](V subject){
                    const float denom=dot(subject-eye,normal);
                    if(denom>=-.10f||planeDepth>=-.10f)return 0.f;
                    const float t=planeDepth/denom;
                    if(t>=1.f)return 0.f;
                    const V hit=mix(eye,subject,t)-prop.at;
                    const float lateral=dot(hit,side);
                    const float cardEdge=1-smooth((std::abs(lateral-cardCentre)/half-.76f)/.24f);
                    const float leaves=prop.tree?smooth(hit.y/prop.size*5.f-1.8f)*
                        (1.f-smooth((std::abs(lateral)/prop.size-.35f)/.24f)):0.f;
                    const float edge=std::max(cardEdge,leaves);
                    const float height=smooth(hit.y/(prop.size*.12f))*smooth((prop.size-hit.y)/(prop.size*.12f));
                    return edge*height;
                };
                float occlusion=tuning>=0?blockage(lamp):0.f;
                if(showPlayer){
                    const float torso=std::max(blockage(actor),blockage(game.s.at+V{0,1.40f,0}));
                    const float legs=std::max(blockage(game.s.at+V{0,.78f,0}),blockage(game.s.at+V{0,.23f,0}));
                    occlusion=std::max(occlusion,std::max(torso,legs)*(prop.tree?.74f:1.f));
                }
                if(occlusion>.035f){
                    foreground.push_back({&prop,cell,layerDistance(prop.at),1.f-occlusion*.83f});
                    continue;
                }
            }
            if(prop.tree)appendShoreTree(vertices,art,cell,prop,eye,origin,1.f);
            else appendShoreObject(vertices,art,cell,prop.at,eye,origin,prop.size,prop.at.z<0,1.f);
        }
        std::sort(foreground.begin(),foreground.end(),[](const FadingProp& a,const FadingProp& b){
            return a.depth>b.depth;
        });
        fading.reserve(foreground.size()*groveCapacity);
        for(const auto& item:foreground){
            const auto& prop=*item.prop;
            if(prop.tree)appendShoreTree(fading,art,item.cell,prop,eye,origin,item.opacity);
            else appendShoreObject(fading,art,item.cell,prop.at,eye,origin,prop.size,prop.at.z<0,item.opacity);
        }
        sendWorldCels(art,vertices);
        shoreCelsDrawn=true;
    }
    void states(){
        D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;rd.MultisampleEnable=TRUE;
        must(device->CreateRasterizerState(&rd,&raster),"Rasterizer");
        rd.DepthBias=130;rd.SlopeScaledDepthBias=1.45f;
        must(device->CreateRasterizerState(&rd,&shadowRaster),"Shadow rasterizer");
        D3D11_DEPTH_STENCIL_DESC ds{};ds.DepthEnable=TRUE;ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;ds.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        must(device->CreateDepthStencilState(&ds,&depthOn),"Depth state");
        ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
        must(device->CreateDepthStencilState(&ds,&depthRead),"Read-only cel depth");
        ds.DepthEnable=FALSE;
        must(device->CreateDepthStencilState(&ds,&depthOff),"Sky state");
        D3D11_BLEND_DESC coverage{};
        coverage.AlphaToCoverageEnable=samples>1;
        coverage.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        must(device->CreateBlendState(&coverage,&celCoverage),"Cel alpha coverage");
        D3D11_BLEND_DESC transparency{};
        auto& blend=transparency.RenderTarget[0];
        blend.BlendEnable=TRUE;
        blend.SrcBlend=D3D11_BLEND_SRC_ALPHA;blend.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;
        blend.BlendOp=D3D11_BLEND_OP_ADD;
        blend.SrcBlendAlpha=D3D11_BLEND_ONE;blend.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
        blend.BlendOpAlpha=D3D11_BLEND_OP_ADD;blend.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        must(device->CreateBlendState(&transparency,&celTransparency),"Foreground cel transparency");
        D3D11_TEXTURE2D_DESC s{};s.Width=s.Height=2048;s.MipLevels=s.ArraySize=1;s.Format=DXGI_FORMAT_R32_TYPELESS;
        s.SampleDesc.Count=1;s.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
        must(device->CreateTexture2D(&s,nullptr,&shadow),"Shadow surface");
        D3D11_DEPTH_STENCIL_VIEW_DESC dv{};dv.Format=DXGI_FORMAT_D32_FLOAT;dv.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
        must(device->CreateDepthStencilView(shadow.Get(),&dv,&shadowView),"Shadow view");
        D3D11_SHADER_RESOURCE_VIEW_DESC sv{};sv.Format=DXGI_FORMAT_R32_FLOAT;sv.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;sv.Texture2D.MipLevels=1;
        must(device->CreateShaderResourceView(shadow.Get(),&sv,&shadowRead),"Shadow sampling");
        D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;sd.MaxLOD=D3D11_FLOAT32_MAX;
        must(device->CreateSamplerState(&sd,&shadowSampler),"Shadow filter");
        sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sd.ComparisonFunc=D3D11_COMPARISON_NEVER;
        must(device->CreateSamplerState(&sd,&postSampler),"Postprocess filter");
    }
    void makeOverlay(){
        ComPtr<IDXGISurface> surface;
        must(back.As(&surface),"2D back surface");
        auto config=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
        must(d2d->CreateDxgiSurfaceRenderTarget(surface.Get(),config,&overlay),"2D renderer");
        must(overlay->CreateSolidColorBrush(D2D1::ColorF(1,1,1),&brush),"UI brush");
    }
    // Keep historical Picture numbers readable, but never upload Lin's retired
    // uniform / ponytail cels. Native eight-way pose selection remains upstream.
    static constexpr Picture canonicalLinArt(Picture key){
        switch(key){
        case Picture::LinWalk: return Picture::PearlRight;
        case Picture::LinWalkLeft: return Picture::PearlLeft;
        case Picture::LinWalkRear: return Picture::PearlBack;
        case Picture::LinWalkFront: return Picture::PearlFront;
        case Picture::LinWalkRight3Q: return Picture::PearlFrontRight;
        case Picture::LinWalkLeft3Q: return Picture::PearlFrontLeft;
        case Picture::LinWalkRearRight: return Picture::PearlBackRight;
        case Picture::LinWalkRearLeft: return Picture::PearlBackLeft;
        case Picture::LinAxis: return Picture::PearlFront;
        case Picture::LinProfile: return Picture::PearlRight;
        case Picture::LinOpposite: return Picture::PearlLeft;
        case Picture::LinFrontRight: return Picture::PearlFrontRight;
        case Picture::LinOblique: return Picture::PearlFrontLeft;
        default: return key;
        }
    }
    // One optional CPU-only decode. No device, overlay, cache or renderer
    // pointer crosses the thread boundary. The jthread is destroyed first.
    struct PictureJob87 {
        Picture key{};
        Atlas decoded;
        std::atomic<bool> ready{false};
        std::jthread worker;
    };
    std::unique_ptr<PictureJob87> pictureJob87;
    static Atlas decodePicture87(Picture key,std::stop_token stop87={}){
        const auto resource=key==Picture::HeroFrontRest?std::span<const uint8_t>(heroFrontRestPng):
            key==Picture::HeroForward?std::span<const uint8_t>(heroFrontPng):
            key==Picture::HomewardRest?std::span<const uint8_t>(heroRestPng):
            key==Picture::Homeward?std::span<const uint8_t>(homewardPng):
            embeddedResource(static_cast<WORD>(key));
        if(stop87.stop_requested())return {};
        std::vector<BYTE> bytes(resource.begin(),resource.end());
        if(bytes.empty())throw std::runtime_error("Missing embedded original illustration");
        Atlas atlas;
        atlas.resourceId=static_cast<unsigned>(key);
        const bool walkArt=key==Picture::LinWalk||key==Picture::XuWalk||
            key==Picture::LinWalkLeft||key==Picture::XuWalkLeft||
            key==Picture::LinWalkRear||key==Picture::XuWalkRear||
            key==Picture::LinWalkFront||key==Picture::XuWalkFront||
            key==Picture::LinWalkRight3Q||key==Picture::XuWalkRight3Q||
            key==Picture::LinWalkLeft3Q||key==Picture::XuWalkLeft3Q||
            key==Picture::LinWalkRearRight||key==Picture::XuWalkRearRight||
            key==Picture::LinWalkRearLeft||key==Picture::XuWalkRearLeft||
            key==Picture::ShenWalkRight||key==Picture::ChengWalkRight||
            key==Picture::ShenWalkLeft||key==Picture::ChengWalkLeft||
            key==Picture::ShenWalkRear||key==Picture::ChengWalkRear||
            key==Picture::ShenWalkFront||key==Picture::ChengWalkFront||
            key==Picture::ShenStand||key==Picture::ChengStand||
            key==Picture::ShenWalkFrontRight||key==Picture::ChengWalkFrontRight||
            key==Picture::ShenWalkFrontLeft||key==Picture::ChengWalkFrontLeft||
            key==Picture::ShenWalkRearRight||key==Picture::ChengWalkRearRight||
            key==Picture::ShenWalkRearLeft||key==Picture::ChengWalkRearLeft;
        atlas.character=key==Picture::HeroFrontRest||key==Picture::HeroForward||key==Picture::HomewardRest||key==Picture::Homeward||walkArt||key==Picture::Hero||key==Picture::Cast||key==Picture::Extra||key==Picture::ExpeditionHero||
            key==Picture::ArchiveCaptain||key==Picture::ArchiveStrike||key==Picture::BladePoses||
            key==Picture::DefensePoses||key==Picture::BridgeGuard||key==Picture::BridgeStrike;
        ComPtr<IWICImagingFactory> imaging;ComPtr<IWICStream> input;
        ComPtr<IWICBitmapDecoder> decoder;ComPtr<IWICBitmapFrameDecode> frame;ComPtr<IWICFormatConverter> convert;
        must(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&imaging)),"Art imaging");
        must(imaging->CreateStream(&input),"Art stream");must(input->InitializeFromMemory(bytes.data(),static_cast<DWORD>(bytes.size())),"Inline art");
        must(imaging->CreateDecoderFromStream(input.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder),"Open PNG atlas");
        must(decoder->GetFrame(0,&frame),"Atlas frame");must(frame->GetSize(&atlas.width,&atlas.height),"Atlas size");
        must(imaging->CreateFormatConverter(&convert),"Art conversion");
        must(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom),"Art color");
        if(stop87.stop_requested())return {};
        atlas.pixels.resize(size_t(atlas.width)*atlas.height*4);
        must(convert->CopyPixels(nullptr,atlas.width*4,static_cast<UINT>(atlas.pixels.size()),atlas.pixels.data()),"Decode pixels");
        if(stop87.stop_requested())return {};
        if(walkArt&&(atlas.width!=896||atlas.height!=1280))throw std::runtime_error("Invalid crew gait atlas size");
        const int pearlView=pearlDirection(key);
        // In profile the hair of one pose and the toes of its neighbour
        // occupy overlapping x ranges at different heights. Move the entire
        // pose into the unused outer gutter before computing the UV bounds.
        // Do this once after decode. Keep source files and texture size intact.
        if(pearlView==0||pearlView==1){
            const int pw=int(atlas.width),ph=int(atlas.height);
            if(pw!=1774||ph!=887)throw std::runtime_error("Unexpected Lin profile sheet dimensions");
            for(int y=0;y<ph;++y){
                auto* scan=atlas.pixels.data()+size_t(y)*pw*4;
                const bool upper=y<ph*67/100;
                if(pearlView==0){
                    const int start=upper?1446:1476;
                    std::copy_backward(scan+4*start,scan+4*(pw-36),scan+4*pw);
                    std::fill(scan+4*start,scan+4*(start+36),BYTE{0});
                }else{
                    const int end=upper?1056:1008;
                    std::copy(scan+4*731,scan+4*end,scan+4*702);
                    std::fill(scan+4*(end-29),scan+4*end,BYTE{0});
                }
            }
        }
        int cols=1,rows=1;
        if(pearlView>=0){cols=5;atlas.character=true;}
        else if(key==Picture::HeroFrontRest){cols=1;rows=1;}
        else if(key==Picture::HeroForward){cols=4;rows=1;}
        else if(key==Picture::HomewardRest){cols=2;rows=1;}
        else if(key==Picture::Homeward){cols=4;rows=1;}
        else if(key==Picture::Hero||key==Picture::DawnProps||key==Picture::BladePoses||key==Picture::DefensePoses){cols=3;rows=2;}
        else if(key==Picture::Cast||key==Picture::Scenery){cols=rows=3;}
        else if(key==Picture::XuTurn||key==Picture::XuForwardPair||key==Picture::LinAxis){cols=2;rows=1;}
        else if(key==Picture::XuDiagonals||key==Picture::LinOblique||
                key==Picture::ShenOblique||key==Picture::ChengOblique){cols=4;rows=1;}
        else if(walkArt){cols=rows=2;}
        else if(key==Picture::ArchiveCoast){cols=rows=9;}
        else if(key==Picture::Extra||key==Picture::ArchiveProps||key==Picture::TideProps||
            key==Picture::ExpeditionHero||key==Picture::ExpeditionProps||key==Picture::WellAssets||key==Picture::RiftProps){cols=rows=2;}
        for(int row=0;row<rows;row++)for(int col=0;col<cols;col++){
            int x=int(atlas.width)*col/cols,right=int(atlas.width)*(col+1)/cols;
            int y=int(atlas.height)*row/rows,bottom=int(atlas.height)*(row+1)/rows;
            if(pearlView>=0){
                x=pearlCuts[pearlView][col]*int(atlas.width)/1774;
                right=pearlCuts[pearlView][col+1]*int(atlas.width)/1774;
            }
            if(key==Picture::Cast&&atlas.width==1024&&atlas.height==1536){
                const int cutsY[]={0,495,984,1536};
                const int cutsTop[]={0,341,683,1024},cutsLast[]={0,339,647,1024};
                const int* cutsX=row==2?cutsLast:cutsTop;
                x=cutsX[col];right=cutsX[col+1];y=cutsY[row];bottom=cutsY[row+1];
            }
            if(key==Picture::Scenery&&atlas.width==1312&&atlas.height==1199){
                const int cutsX[]={0,449,893,1312},cutsY[]={0,374,821,1199};
                x=cutsX[col];right=cutsX[col+1];y=cutsY[row];bottom=cutsY[row+1];
            }
            if(key==Picture::DawnProps&&atlas.width==1536&&atlas.height==1024){
                const int topX[]={0,526,1019,1536},bottomX[]={0,465,1018,1536};
                const int cutY[]={0,475,1024};
                const int* cutX=row?bottomX:topX;
                x=cutX[col];right=cutX[col+1];y=cutY[row];bottom=cutY[row+1];
            }
            if(key==Picture::ArchiveProps&&atlas.width==1261&&atlas.height==1247){
                const int cut=row?727:630;
                x=col?cut:0;right=col?1261:cut;
                y=row?604:0;bottom=row?1247:604;
            }
            if(key==Picture::TideProps&&atlas.width==1278&&atlas.height==1230){
                const int cut=col?544:597;
                y=row?cut:0;bottom=row?1230:cut;
            }
            if(key==Picture::ExpeditionHero&&atlas.width==1199&&atlas.height==1312){
                y=row?628:0;bottom=row?1312:628;
            }
            if(key==Picture::ExpeditionProps&&atlas.width==1448&&atlas.height==1086){
                const int split=row?700:743;
                const int rise=col?555:539;
                x=col?split:0;right=col?1448:split;
                y=row?rise:0;bottom=row?1086:rise;
            }
            if(key==Picture::WellAssets&&atlas.width==1261&&atlas.height==1247){
                const int split=row?700:685;
                const int cut=col?624:571;
                x=col?split:0;right=col?1261:split;
                y=row?cut:0;bottom=row?1247:cut;
            }
            if(key==Picture::BladePoses&&atlas.height==1024){
                y=row?496:0;bottom=row?1024:496;
            }
            if(key==Picture::DefensePoses&&atlas.width==1536&&atlas.height==1024){
                constexpr int cuts[2][4]={{0,489,974,1536},{0,473,1043,1536}};
                x=cuts[row][col];right=cuts[row][col+1];
            }
            if(key==Picture::RiftProps&&atlas.width==1247&&atlas.height==1261){
                const int split=row?652:665;
                x=col?split:0;right=col?1247:split;
                y=row?719:0;bottom=row?1261:719;
            }
            int left=right,top=bottom,end=x,lower=y;
            if(cols>1||key==Picture::LinProfile||key==Picture::LinOpposite||key==Picture::LinFrontRight||key==Picture::XuOpposite){
                for(int py=y;py<bottom;py++){
                    if(stop87.stop_requested())return {};
                    for(int px=x;px<right;px++){
                        BYTE* pixel=atlas.pixels.data()+(size_t(py)*atlas.width+px)*4;
                        if(key==Picture::DawnProps&&pixel[3]<248){
                            const unsigned old=std::max(1u,unsigned(pixel[3]));
                            const unsigned alpha=unsigned(std::clamp((int(pixel[3])-180)*255/65,0,255));
                            for(int c=0;c<3;c++)pixel[c]=BYTE(unsigned(pixel[c])*alpha/old);
                            pixel[3]=BYTE(alpha);
                        }
                        const auto alpha=pixel[3];
                        if(alpha<(pearlView>=0?64:36)){pixel[0]=pixel[1]=pixel[2]=pixel[3]=0;}
                        if(alpha<188)continue;
                        left=std::min(left,px);end=std::max(end,px+1);
                        top=std::min(top,py);lower=std::max(lower,py+1);
                    }
                }
            }
            if(key==Picture::BladePoses||key==Picture::DefensePoses||end<=left||lower<=top){
                left=x;top=y;end=right;lower=bottom;
            }
            else{left=std::max(x,left-2);end=std::min(right,end+2);top=std::max(y,top-2);lower=std::min(bottom,lower+2);}
            atlas.inkBounds.push_back(D2D1::RectF(float(left),float(top),float(end),float(lower)));
            if(walkArt){left=x;end=right;top=y+31;lower=y+617;}
            atlas.cells.push_back(D2D1::RectF(float(left),float(top),float(end),float(lower)));
        }
        if(key==Picture::HeroFrontRest){
            atlas.cells={D2D1_RECT_F{230.f,15.f,793.f,1518.f}};
        }
        else if(key==Picture::HeroForward){
            atlas.cells={
                D2D1_RECT_F{37.f,13.f,377.f,874.f},
                D2D1_RECT_F{493.f,13.f,852.f,874.f},
                D2D1_RECT_F{921.f,13.f,1278.f,874.f},
                D2D1_RECT_F{1375.f,13.f,1737.f,874.f}};
        }
        else if(key==Picture::HomewardRest){
            atlas.cells={D2D1_RECT_F{104.f,38.f,539.f,1226.f},D2D1_RECT_F{627.f,40.f,1173.f,1225.f}};
        }
        if(key==Picture::Homeward){
            atlas.cells={
                D2D1_RECT_F{28.f,35.f,407.f,855.f},
                D2D1_RECT_F{496.f,34.f,827.f,855.f},
                D2D1_RECT_F{913.f,34.f,1310.f,855.f},
                D2D1_RECT_F{1392.f,36.f,1715.f,855.f}
            };
        }
        return atlas;
    }
    static void readPicture87(std::stop_token stop87,PictureJob87* job87) noexcept{
        const HRESULT init87=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        if(SUCCEEDED(init87)){
            try{
                if(!stop87.stop_requested()){
                    auto staged87=decodePicture87(job87->key,stop87);
                    if(!stop87.stop_requested())job87->decoded=std::move(staged87);
                }
            }catch(...){
                // No exceptions leave the worker. The original synchronous
                // demand path reports an error if the asset is really bad.
            }
            CoUninitialize();
        }
        job87->ready.store(true,std::memory_order_release);
    }
    Atlas& loadPicture(Picture key){
        key=canonicalLinArt(key);
        if(auto existing=pictures.find(key);existing!=pictures.end())return existing->second;
        Atlas atlas;
        if(pictureJob87&&pictureJob87->key==key){
            if(pictureJob87->ready.load(std::memory_order_acquire)){
                if(!pictureJob87->worker.get_stop_token().stop_requested())
                    atlas=std::move(pictureJob87->decoded);
                pictureJob87.reset();
            }else{
                // An early demand never waits for a speculative decode.
                // Discard late CPU pixels; the on-demand render path stays authoritative.
                pictureJob87->worker.request_stop();
            }
        }
        const bool cold92=atlas.pixels.empty();
        const auto decodeStart92=boat92::stamp();
        if(atlas.pixels.empty())atlas=decodePicture87(key);
        if(cold92)boat92::cost("foregroundDecode",decodeStart92,static_cast<unsigned>(key));
        ++artPrepared.atlasDecodes;
        artPrepared.lastAtlasResource=atlas.resourceId;
        return pictures.emplace(key,std::move(atlas)).first->second;
    }
    // Cache only a CPU prefix for the upcoming Dawn palette. Use complete
    // image coordinates so character edge lighting can look back two rows.
    static constexpr size_t stripe97=384u*1024u, cap97=12u*1024u*1024u;
    struct Prefix97 {
        const Atlas* owner=nullptr;
        std::vector<BYTE> pixels;
    };
    std::array<Prefix97,2> prefixes97{};
    bool skipPrefix97=false;
    static void appendGrade97(const Atlas& image,int chapter,std::vector<BYTE>& corrected,size_t end97){
        const auto& grade=SceneGrades[chapter-1];
        const float gain[]={grade.gain.z,grade.gain.y,grade.gain.x};
        const float lift[]={grade.lift.z,grade.lift.y,grade.lift.x};
        std::array<std::array<BYTE,256>,3> gradeCurves{};
        for(int channel=0;channel<3;channel++)for(int gray=0;gray<256;gray++){
            const float value=gray/255.f,dark=1-value;
            gradeCurves[channel][gray]=BYTE(std::lround(sat(value*gain[channel]+lift[channel]*dark*dark)*255.f));
        }
        const auto& source=image.pixels;
        const size_t first97=corrected.size();
        corrected.resize(end97);
        const size_t topSample=size_t(image.width)*8;
        const BYTE blue=BYTE(grade.rim.z*255.f),green=BYTE(grade.rim.y*255.f),red=BYTE(grade.rim.x*255.f);
        for(size_t i=first97;i<end97;i+=4){
            const BYTE alpha=source[i+3];
            if(!alpha)continue;
            corrected[i]=gradedPremultiplied(source[i],alpha,gradeCurves[0]);
            corrected[i+1]=gradedPremultiplied(source[i+1],alpha,gradeCurves[1]);
            corrected[i+2]=gradedPremultiplied(source[i+2],alpha,gradeCurves[2]);
            corrected[i+3]=alpha;
            if(image.character){
                const int above=i>=topSample?source[i-topSample+3]:0;
                const unsigned weight=unsigned(std::max(0,int(alpha)-above))*100u/255u;
                corrected[i]=lightRim(corrected[i],alpha,blue,weight);
                corrected[i+1]=lightRim(corrected[i+1],alpha,green,weight);
                corrected[i+2]=lightRim(corrected[i+2],alpha,red,weight);
            }
        }
    }
    ID2D1Bitmap* prepare(Atlas& image,int chapter=0){
        const auto format=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
        if(chapter==0){
            const bool missing92=!image.bitmap;
            const auto rawStart92=missing92?boat92::stamp():boat92::Time{};
            if(!image.bitmap)must(overlay->CreateBitmap(D2D1::SizeU(image.width,image.height),image.pixels.data(),
                image.width*4,&format,&image.bitmap),"Upload art");
            if(missing92)boat92::cost("rawUpload",rawStart92,image.resourceId);
            return image.bitmap.Get();
        }
        if(image.gradedBitmap&&image.gradedFor==chapter)return image.gradedBitmap.Get();
        const int previous92=image.gradedBitmap?image.gradedFor:0;
        const auto gradeStart92=boat92::stamp();
        std::vector<BYTE> corrected;
        if(chapter==3){
            for(auto& prefix97:prefixes97){
                if(prefix97.owner!=&image)continue;
                corrected.swap(prefix97.pixels);
                prefix97.owner=nullptr;
                if(boat92::sink&&boat92::sink->phase)
                    boat92::sink->record97(image.resourceId,corrected.size(),corrected.size(),
                                           image.pixels.size(),gradeStart92,true);
                break;
            }
        }
        appendGrade97(image,chapter,corrected,image.pixels.size());
        boat92::cost("gradePixels",gradeStart92,image.resourceId,chapter,previous92);
        const auto uploadStart92=boat92::stamp();
        image.gradedBitmap.Reset();
        must(overlay->CreateBitmap(D2D1::SizeU(image.width,image.height),corrected.data(),image.width*4,
            &format,&image.gradedBitmap),"Upload graded world art");
        boat92::cost("gradeUpload",uploadStart92,image.resourceId,chapter,previous92);
        image.gradedFor=chapter;
        ++artPrepared.gradedBitmaps;
        artPrepared.lastGradedResource=image.resourceId;
        return image.gradedBitmap.Get();
    }
    ComPtr<ID2D1Bitmap> linChannelBitmap;
    void resetPictures(){
        bridgePaneBrush145.Reset();
        discardLanding97();
        linChannelBitmap.Reset();
        coastBitmap.Reset();coastUploaded.reset();
        presentationBitmap.Reset();presentationUploaded.reset();
        for(auto& fadeSlot:fades)fadeSlot.stroke.Reset();
        fadeCursor=0;
        for(auto& entry:pictures){
            entry.second.bitmap.Reset();
            entry.second.gradedBitmap.Reset();
        }
        for(auto& map:saltRelief)map.Reset();
        for(auto& pair106:contours106)for(auto& contour106:pair106)contour106.Reset();
        deferContours106.fill(false);
        deckGraph114={};
        nearby98.Reset();reliefDeferred98=false;reliefPrepared98=false;
    }
    IDWriteTextFormat* font(float size,bool bold,bool heading=false){
        int key=int(size*10)+(bold?10000:0)+(heading?20000:0);
        for(auto& f:fonts)if(f.first==key)return f.second.Get();
        ComPtr<IDWriteTextFormat> f;
        must(textFactory->CreateTextFormat(heading?headingTypeface.c_str():bodyTypeface.c_str(),nullptr,bold?DWRITE_FONT_WEIGHT_BOLD:DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"zh-CN",&f),"Chinese typeface");
        fonts.emplace_back(key,f);return f.Get();
    }
public:
    UINT width=0,height=0;
    void warmPicture(Picture key,int chapter=0){prepare(loadPicture(key),chapter);}
    void discardLanding97() noexcept{
        for(auto& prefix97:prefixes97){
            if(!prefix97.owner)continue;
            prefix97.owner=nullptr;
            std::vector<BYTE>().swap(prefix97.pixels);
        }
        skipPrefix97=false;
    }
    void stageLanding97(){
        if(skipPrefix97)return;
        constexpr Picture keys97[]={Picture::WellAssets,Picture::Hero};
        for(size_t j97=0;j97<std::size(keys97);++j97){
            const auto found97=pictures.find(keys97[j97]);
            if(found97==pictures.end())continue;
            const auto& source97=found97->second;
            const size_t bytes97=source97.pixels.size();
            if(!source97.gradedBitmap||source97.gradedFor!=4||bytes97>cap97||bytes97<=stripe97)continue;
            auto& slot97=prefixes97[j97];
            if(slot97.owner&&slot97.owner!=&source97){discardLanding97();return;}
            const size_t first97=slot97.pixels.size();
            // The existing demand path completes one final slice and the upload.
            if(first97+stripe97>=bytes97)continue;
            const auto begin97=boat92::stamp();
            try{
                if(!slot97.owner){
                    slot97.pixels.reserve(bytes97);
                    slot97.owner=&source97;
                }
                appendGrade97(source97,3,slot97.pixels,first97+stripe97);
            }catch(const std::bad_alloc&){
                discardLanding97();
                skipPrefix97=true;
                return;
            }
            if(boat92::sink&&boat92::sink->phase)
                boat92::sink->record97(source97.resourceId,first97,slot97.pixels.size(),bytes97,begin97,false);
            return; // At most one CPU slice per frame and no speculative GPU uploads.
        }
    }
    // Called only by the isolated stability probe, outside its paced window.
    void compareLanding97(const std::filesystem::path& proof97)const{
        std::ofstream out97(proof97/L"grade-equality97.csv");
        out97.exceptions(std::ios::badbit|std::ios::failbit);
        out97<<"resource,bytes,split_equal,partial_equal,cache_released\n";
        for(auto key97:{Picture::WellAssets,Picture::Hero}){
            const auto it97=pictures.find(key97);
            if(it97==pictures.end())continue;
            const auto& src97=it97->second;
            const size_t n97=src97.pixels.size();
            if(n97>cap97||n97<=stripe97)continue;
            std::vector<BYTE> full97,split97;
            appendGrade97(src97,3,full97,n97);
            split97.reserve(n97);
            for(size_t end97=stripe97;end97<n97;end97+=stripe97)appendGrade97(src97,3,split97,end97);
            appendGrade97(src97,3,split97,n97);
            const bool exact97=full97==split97;
            split97.clear();
            appendGrade97(src97,3,split97,stripe97);
            appendGrade97(src97,3,split97,n97);
            const bool released97=std::all_of(prefixes97.begin(),prefixes97.end(),
                [](const Prefix97& entry97){return !entry97.owner&&entry97.pixels.empty();});
            out97<<src97.resourceId<<','<<n97<<','<<exact97<<','<<(full97==split97)<<','<<released97<<'\n';
        }
        out97.close();
    }
    void cancelUpcomingPicture87(){
        if(!pictureJob87)return;
        if(pictureJob87->ready.load(std::memory_order_acquire))pictureJob87.reset();
        else pictureJob87->worker.request_stop();
    }
    // False while a worker runs. True when done or handed back to the
    // existing launch-time path. All GPU creation stays on the render thread.
    bool preparePictureStep87(Picture key,int chapter){
        key=canonicalLinArt(key);
        if(pictureJob87&&(pictureJob87->key!=key||pictureJob87->worker.get_stop_token().stop_requested())){
            cancelUpcomingPicture87();
            if(pictureJob87)return false;
        }
        if(pictures.find(key)!=pictures.end()){
            warmPicture(key,chapter);
            return true;
        }
        if(!pictureJob87){
            try{
                auto slot87=std::make_unique<PictureJob87>();
                slot87->key=key;
                slot87->worker=std::jthread(&Renderer::readPicture87,slot87.get());
                pictureJob87=std::move(slot87);
            }catch(...){return true;}
            return false;
        }
        if(!pictureJob87->ready.load(std::memory_order_acquire))return false;
        if(pictureJob87->decoded.pixels.empty()){pictureJob87.reset();return true;}
        warmPicture(key,chapter);
        return true;
    }
    void prepareBridgeCombatArt(){
        for(const auto picture:{Picture::Hero,Picture::BladePoses,Picture::DefensePoses,
                               Picture::BridgeGuard,Picture::BridgeStrike})
            warmPicture(picture,1);
    }
    ArtPreparationCounts artPreparationCounts() const{return artPrepared;}
    double voyageArtWarmupMs() const{return voyageArtPreparationMs;}
    WindowPlayTraceV99* windowPlayTraceV99=nullptr;
    double presentBlockMs() const{return lastPresentBlockMs;}
    float foreHatchFraction() const{return foreHatchProgress;}
    void excludeStationForCapture(int stationIndex){captureExcludedStation=stationIndex;}
    void setBareDeckheadForCapture(bool bare){captureBareDeckhead=bare;}
    void setBaseInkForCapture(bool base){captureBaseInk=base;}
    void setUnlitTrailForCapture(bool unlit){captureUnlitTrail=unlit;}
    void setPearlReviewMode(int mode){pearlReviewMode=mode;}
    void resetCrewPoseTrace(){crewPoseSelections={};crewStandingSelections={};crewFraming={};crewRestSector.fill(-1);}
    bool captureRestPads(int index,float& ax,float& ay,float& bx,float& by) const{
        if(index<0||index>=static_cast<int>(CrewWalkMemberCount))return false;
        const auto& pads=submittedRestPads[index];
        return pads.radius>0.f&&project(pads.a,ax,ay)&&project(pads.b,bx,by);
    }
    int captureCrewSector(int index) const{return crewVisibleSector[index];}
    int captureCrewSheet(int index) const{return crewVisibleSheet[index];}
    int captureCrewCell(int index) const{return crewVisibleCell[index];}
    int captureTurnSheet(int index) const{return crewVisibleSheet[index];}
    int captureTurnFoot(int index) const{return turnPlants[index].foot;}
    bool captureTurnGround(int index) const{return turnPlants[index].seated;}
    bool captureTurnCast(int index) const{return turnPlants[index].cast;}
    V captureTurnSupport(int index) const{return turnPlants[index].support;}
    V captureTurnCentre(int index) const{return turnPlants[index].base;}
    V captureTurnSoleCentre(int index) const{return turnPlants[index].soleCentre;}
    float captureTurnRadius(int index) const{return turnPlants[index].footprintRadius;}
    float captureTurnLoad(int index) const{return turnPlants[index].load;}
    XMFLOAT4 captureDrape(int member) const{return submittedDrape[member];}
    XMFLOAT4 capturePearlCastMotion() const{return boundPearlDrape;}
    bool capturePearlStrideBound() const{return pearlStrideBound;}
    bool captureCrewReflection(int index) const{return crewReflected[index];}
    const auto& crewStandingTrace() const{return crewStandingSelections;}
    void captureCrewFraming(bool enabled){traceCrewFraming=enabled;}
    const auto& crewPoseTrace() const{return crewPoseSelections;}
    const auto& crewGroundedTrace() const{return crewGroundedSelections;}
    unsigned watchCutawayCount() const{return firstWatchCutaways;}
    void setSightReviewMode(int mode){sightReviewMode=mode;}
    float watchLargestForeground() const{return firstWatchForeground;}
    unsigned crewInkBoundMask() const{return crewInkMask;}
    unsigned crewInkMovingMask() const{return crewInkStrideMask;}
    const auto& crewInkPoseCells() const{return crewInkCells;}
    const auto& crewFramingTrace() const{return crewFraming;}
    unsigned crewBootContacts() const{return bootContactCount;}
    const std::wstring& uiTypeface(bool heading) const{return heading?headingTypeface:bodyTypeface;}
    const wchar_t* presentationModel() const{
        DXGI_SWAP_CHAIN_DESC desc{};
        if(!swap||FAILED(swap->GetDesc(&desc)))return L"unavailable";
        return desc.SwapEffect==DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL?L"DXGI flip sequential":L"DXGI discard blit";
    }
    void restartCoastMovie(){coastMovie.frameAt(0);}
    bool drawCoastMovie(double seconds,float x,float y,float w,float h){
        auto frame=coastMovie.frameAt(seconds,!window);
        if(!frame)return false;
        if(frame!=coastUploaded){
            if(!coastBitmap){
                const auto properties=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
                must(overlay->CreateBitmap(D2D1::SizeU(frame->width,frame->height),frame->pixels.data(),frame->width*4,
                    &properties,&coastBitmap),"Upload movie frame");
            }else must(coastBitmap->CopyFromMemory(nullptr,frame->pixels.data(),frame->width*4),"Update movie frame");
            coastUploaded=std::move(frame);
        }
        overlay->DrawBitmap(coastBitmap.Get(),D2D1::RectF(x,y,x+w,y+h),1.f,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        return true;
    }
    void clearMoviePresentation(){
        presentationUploaded.reset();presentationBitmap.Reset();
    }
    bool hasMoviePresentation() const{return presentationBitmap&&presentationUploaded;}
    bool drawMovieFrame(const std::shared_ptr<const MovieFrame>& frame,float x,float y,float w,float h){
        if(!frame||!frame->width||!frame->height||w<=0||h<=0)return false;
        const uint64_t pixels=uint64_t(frame->width)*frame->height;
        if(pixels>16777216ull||frame->pixels.size()!=pixels*4)
            throw std::runtime_error("Invalid movie presentation frame");
        if(frame!=presentationUploaded){
            if(presentationBitmap){
                const auto size=presentationBitmap->GetPixelSize();
                if(size.width!=frame->width||size.height!=frame->height)presentationBitmap.Reset();
            }
            if(!presentationBitmap){
                const auto properties=D2D1::BitmapProperties(
                    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
                must(overlay->CreateBitmap(D2D1::SizeU(frame->width,frame->height),
                    frame->pixels.data(),frame->width*4,&properties,&presentationBitmap),"Upload cinematic frame");
            }else must(presentationBitmap->CopyFromMemory(nullptr,frame->pixels.data(),
                frame->width*4),"Update cinematic frame");
            presentationUploaded=frame;
        }
        const float scale=std::min(w/static_cast<float>(frame->width),h/static_cast<float>(frame->height));
        const float imageWidth=static_cast<float>(frame->width)*scale;
        const float imageHeight=static_cast<float>(frame->height)*scale;
        const float left=x+(w-imageWidth)*.5f,top=y+(h-imageHeight)*.5f;
        overlay->DrawBitmap(presentationBitmap.Get(),D2D1::RectF(left,top,left+imageWidth,top+imageHeight),
            1.f,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        return true;
    }
    void setWorldArt(int chapter){worldArtChapter=chapter;}
    void init(HWND native,UINT w,UINT h,bool software=false){
        window=native;
        UINT flags=D3D11_CREATE_DEVICE_BGRA_SUPPORT;
        HRESULT result=E_FAIL;
        if(window){
            if(!software){
                HRESULT flip=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,flags,
                    nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context);
                ComPtr<IDXGIDevice> dxgiDevice;
                ComPtr<IDXGIAdapter> dxgiAdapter;
                ComPtr<IDXGIFactory2> factory;
                ComPtr<IDXGISwapChain1> flipChain;
                if(SUCCEEDED(flip))flip=device.As(&dxgiDevice);
                if(SUCCEEDED(flip))flip=dxgiDevice->GetAdapter(&dxgiAdapter);
                if(SUCCEEDED(flip))flip=dxgiAdapter->GetParent(IID_PPV_ARGS(factory.GetAddressOf()));
                if(SUCCEEDED(flip)){
                    DXGI_SWAP_CHAIN_DESC1 desc{};
                    desc.Width=w;desc.Height=h;
                    desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
                    desc.SampleDesc.Count=1;
                    desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
                    desc.BufferCount=2;
                    desc.Scaling=DXGI_SCALING_STRETCH;
                    desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
                    desc.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
                    flip=factory->CreateSwapChainForHwnd(device.Get(),window,&desc,nullptr,nullptr,
                        flipChain.GetAddressOf());
                }
                if(SUCCEEDED(flip))flip=flipChain.As(&swap);
                if(SUCCEEDED(flip)){
                    result=flip;
                    hardware=true;
                }else{
                    context.Reset();
                    device.Reset();
                }
            }
            if(!swap){
                DXGI_SWAP_CHAIN_DESC sd{};sd.BufferDesc.Width=w;sd.BufferDesc.Height=h;
                sd.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;sd.SampleDesc.Count=1;
                sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=2;sd.OutputWindow=window;
                sd.Windowed=TRUE;sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
                for(auto driver:{D3D_DRIVER_TYPE_HARDWARE,D3D_DRIVER_TYPE_WARP}){
                    if(software&&driver==D3D_DRIVER_TYPE_HARDWARE)continue;
                    result=D3D11CreateDeviceAndSwapChain(nullptr,driver,nullptr,flags,nullptr,0,D3D11_SDK_VERSION,
                        &sd,swap.ReleaseAndGetAddressOf(),device.ReleaseAndGetAddressOf(),nullptr,context.ReleaseAndGetAddressOf());
                    if(SUCCEEDED(result)){hardware=driver==D3D_DRIVER_TYPE_HARDWARE;break;}
                }
            }
        }else{
            if(!software){
                result=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,flags,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context);
                hardware=SUCCEEDED(result);
            }
            if(FAILED(result))result=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,flags,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context);
        }
        must(result,"Direct3D 11");
        UINT quality=0;
        if(hardware&&SUCCEEDED(device->CheckMultisampleQualityLevels(DXGI_FORMAT_R11G11B10_FLOAT,2,&quality))&&quality)samples=2;
        auto vs=compile("meshVS","vs_5_0"),ps=compile("meshPS","ps_5_0");
        auto bgvs=compile("skyVS","vs_5_0"),bgps=compile("skyPS","ps_5_0"),sv=compile("shadowVS","vs_5_0"),fx=compile("finishPS","ps_5_0");
        must(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&meshVS),"World vertex shader");
        must(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&meshPS),"World pixel shader");
        must(device->CreateVertexShader(bgvs->GetBufferPointer(),bgvs->GetBufferSize(),nullptr,&skyVS),"Sky vertex shader");
        must(device->CreatePixelShader(bgps->GetBufferPointer(),bgps->GetBufferSize(),nullptr,&skyPS),"Sky pixel shader");
        must(device->CreateVertexShader(sv->GetBufferPointer(),sv->GetBufferSize(),nullptr,&shadowVS),"Shadow vertex shader");
        must(device->CreatePixelShader(fx->GetBufferPointer(),fx->GetBufferSize(),nullptr,&finishPS),"Bloom and color shader");
        const auto cel=compile("characterCelPS","ps_5_0");
        must(device->CreatePixelShader(cel->GetBufferPointer(),cel->GetBufferSize(),nullptr,&characterCelPS),"World cel shader");
        D3D11_BUFFER_DESC contactBuffer{};
        contactBuffer.ByteWidth=sizeof(ContactShadowData);
        contactBuffer.Usage=D3D11_USAGE_DEFAULT;
        contactBuffer.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        must(device->CreateBuffer(&contactBuffer,nullptr,&contactUniform),"Actor ground contact data");
        D3D11_BUFFER_DESC celBuffer{};
        celBuffer.ByteWidth=WorldCelCapacity*sizeof(Vertex);celBuffer.Usage=D3D11_USAGE_DYNAMIC;
        celBuffer.BindFlags=D3D11_BIND_VERTEX_BUFFER;celBuffer.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        must(device->CreateBuffer(&celBuffer,nullptr,&celQuad),"World cel quad");
        const D3D11_INPUT_ELEMENT_DESC attrs[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,36,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",1,DXGI_FORMAT_R32G32_FLOAT,0,44,D3D11_INPUT_PER_VERTEX_DATA,0}};
        must(device->CreateInputLayout(attrs,5,vs->GetBufferPointer(),vs->GetBufferSize(),&layout),"Mesh layout");
        D3D11_BUFFER_DESC cb{};cb.ByteWidth=sizeof(Constants);cb.Usage=D3D11_USAGE_DEFAULT;cb.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        must(device->CreateBuffer(&cb,nullptr,&uniform),"Frame constants");
        states();
        must(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,d2d.GetAddressOf()),"Direct2D");
        must(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(textFactory.GetAddressOf())),"DirectWrite");
        chooseUiTypefaces();
        const auto inWorld=[](Mesh mesh){
            for(auto& vertex:mesh.vertices)vertex.pos=flightToWorld(vertex.pos);
            return mesh;
        };
        ship=staticBuffer(inWorld(makeShip()),shipSize);
        Mesh passageBase;
        PassageHood::fixture(passageBase);
        passageHoodBase=staticBuffer(inWorld(passageBase),passageHoodBaseCount);
        for(unsigned i=0;i<=passageHoodSteps;++i){
            Mesh hood;
            const float progress=float(i)/float(passageHoodSteps);
            PassageHood::hood(hood,progress);
            PassageHood::shoulderMarks(hood,progress);
            passageHoodMeshes[i]=staticBuffer(inWorld(hood),passageHoodCounts[i]);
        }
        if(eastHandoffSiteClear()){
            Mesh eastFixture;EastHandoffTouch::appendFixture(eastFixture);
            eastHandoffFixture=staticBuffer(eastFixture,eastHandoffFixtureCount);
            for(unsigned phase=0;phase<eastHandoffPhases;++phase)for(unsigned k=0;k<=eastHandoffSteps;++k){
                Mesh stroke;EastHandoffTouch::appendMotion(stroke,float(k)/float(eastHandoffSteps),phase);
                eastHandoffStroke[phase][k]=staticBuffer(stroke,eastHandoffCount[phase][k]);
            }
        }
        // Build once with the hull on this renderer's device; buffers share its lifetime.
        Mesh poem147;
        WallPoem147::appendFixture(poem147,FlightWorldOrigin);
        wallPoemMeshes147[1]=staticBuffer(poem147,wallPoemCounts147[1]);
        const size_t poemBackSize147=poem147.vertices.size();
        WallPoem147::appendLid(poem147,FlightWorldOrigin,0.f);
        wallPoemMeshes147[0]=staticBuffer(poem147,wallPoemCounts147[0]);
        poem147.vertices.resize(poemBackSize147);
        WallPoem147::appendLid(poem147,FlightWorldOrigin,1.f);
        wallPoemMeshes147[2]=staticBuffer(poem147,wallPoemCounts147[2]);

        bridgeMeridian=staticBuffer(inWorld(makeBridgeMeridian()),bridgeMeridianCount);
        bridgeGuides=staticBuffer(inWorld(makeBridgeGuides()),bridgeGuideCount);
        shipExterior=staticBuffer(inWorld(makeShipExterior()),shipExteriorSize);
        shipForeShutter=staticBuffer(inWorld(makeShipForeShutter()),shipForeShutterSize);
        shore=staticBuffer(tileMesh(makeShore(),shoreTiles),shoreSize);
        Mesh breakwaterBase;
        BreakwaterLens::fixture(breakwaterBase);
        breakwaterBody=staticBuffer(breakwaterBase,breakwaterBodyCount);
        for(unsigned i=0;i<=breakwaterSteps;++i){
            Mesh lens;
            BreakwaterLens::stateMesh(lens,float(i)/float(breakwaterSteps));
            breakwaterViews[i]=staticBuffer(lens,breakwaterViewCounts[i]);
        }

        const auto arrivalBuffer=[&](const Mesh& geometry,UINT& count,int id){
            if(id>=0)arrivalDetails[id]=static_cast<UINT>(std::count_if(geometry.vertices.begin(),geometry.vertices.end(),
                [id](const Vertex& point){return point.material==float(130+id);}));
            return staticBuffer(geometry,count);
        };
        courseArch=arrivalBuffer(makeCourseArch(),courseArchSize,2);
        tidePost=arrivalBuffer(makeTidePost(),tidePostSize,1);
        vaultInlays=staticBuffer(makeVaultInlays(),vaultInlayCount);
        clockGate=staticBuffer(makeClockGate(),clockGateCount);
        for(const auto& stop:shoreRadioStops())
            shoreRadioBodies[stop.index]=arrivalBuffer(makeShoreRadio(stop),shoreRadioSizes[stop.index],stop.index==0?0:-1);
        shipRamp=staticBuffer(inWorld(makeShipRamp()),shipRampSize);
        shipLookout=staticBuffer(inWorld(makeShipLookout()),shipLookoutSize);
        for(unsigned gate=0;gate<2;gate++)for(unsigned locked=0;locked<2;locked++){
            const unsigned slot=2u*gate+locked;
            bulkheads[slot]=staticBuffer(inWorld(makeShipBulkhead(gate,locked!=0)),bulkheadSizes[slot]);
        }
        shipGangway=staticBuffer(makeShipGangway(),shipGangwaySize);
        Mesh dawnLocal=makeDawn();
        static_assert(DawnGardenArt138::valveStep.x==DawnGarden138::valveX&&
                      DawnGardenArt138::valveStep.z==DawnGarden138::valveZ&&
                      DawnGardenArt138::bedStep.x==DawnGarden138::bedX&&
                      DawnGardenArt138::bedStep.z==DawnGarden138::bedZ);
        const auto gardenFixed138=makeDawnGardenFixed138();
        dawnLocal.vertices.insert(dawnLocal.vertices.end(),gardenFixed138.vertices.begin(),gardenFixed138.vertices.end());
        dawn=staticBuffer(tileMesh(dawnLocal,dawnTiles),dawnSize);
        // Small immutable variants: the render loop does not re-tessellate a water frame or paint a second actor.
        for(unsigned state=0;state<flowerSteps138+3;++state){
            Mesh mesh;
            const bool done=state==flowerSteps138+2;
            const float flow=state>0&&!done?float(state-1)/float(flowerSteps138):0.f;
            appendDawnGardenState138(mesh,state!=0,done,flow);
            dawnGardenState138[state]=staticBuffer(mesh,dawnGardenSize138[state]);
        }
        for(auto& vertex:dawnLocal.vertices){
            vertex.pos+=DawnWorldOrigin;
            if(vertex.material==12.f)vertex.pos.y+=.02f;
        }
        dawnFerryTerrain=staticBuffer(dawnLocal,dawnFerryTerrainSize);
        Mesh archiveLocal=makeArchive();
        ArchiveReceiptReveal::append(archiveLocal);
        const auto liftExtent127=archiveLocal.vertices.size();
        appendArchiveSouth127(archiveLocal);
        archive=staticBuffer(tileMesh(archiveLocal,archiveTiles),archiveSize);
        archiveLocal.vertices.resize(liftExtent127);
        for(auto& vertex:archiveLocal.vertices)vertex.pos+=ArchiveWorldOrigin;
        archiveLiftTerrain=staticBuffer(archiveLocal,archiveLiftTerrainSize);
        liftShaft=staticBuffer(makeArchiveLiftShaft(),liftShaftSize);
        liftPlatformLocal=makeArchiveLiftPlatform();
        D3D11_BUFFER_DESC liftBuffer{};
        liftBuffer.ByteWidth=static_cast<UINT>(liftPlatformLocal.vertices.size()*sizeof(Vertex));
        liftBuffer.Usage=D3D11_USAGE_DYNAMIC;
        liftBuffer.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        liftBuffer.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        must(device->CreateBuffer(&liftBuffer,nullptr,&liftPlatform),"Lift platform");
        grass=staticBuffer(tileMesh(makePlants(),grassTiles),grassSize);
        resize(w,h);
        for(auto item:{Picture::Cover,Picture::Hero,Picture::Cast,Picture::Extra,Picture::Scenery,
                Picture::BladePoses,Picture::DefensePoses})prepare(loadPicture(item));
        // Prepare the shared ship and shore cels before the first live transition.
        const auto voyageStart=std::chrono::steady_clock::now();
        for(Picture item:{Picture::Hero,Picture::Homeward,Picture::HomewardRest,Picture::HeroForward,Picture::HeroFrontRest,Picture::Cast,Picture::Extra,Picture::Scenery,
                Picture::XuTurn,Picture::XuOpposite,Picture::XuDiagonals,Picture::XuForwardPair,
                Picture::PearlFront,Picture::PearlBack,Picture::PearlLeft,Picture::PearlRight,
                Picture::PearlFrontLeft,Picture::PearlFrontRight,Picture::PearlBackLeft,Picture::PearlBackRight,
                Picture::XuWalk,Picture::XuWalkLeft,Picture::XuWalkRear,Picture::XuWalkFront,
                Picture::XuWalkRight3Q,Picture::XuWalkLeft3Q,Picture::XuWalkRearRight,Picture::XuWalkRearLeft,
                Picture::ShenWalkRight,Picture::ChengWalkRight,Picture::ShenWalkLeft,Picture::ChengWalkLeft,
                Picture::ShenWalkRear,Picture::ChengWalkRear,Picture::ShenWalkFront,Picture::ChengWalkFront,
                Picture::ShenStand,Picture::ChengStand,Picture::ShenOblique,Picture::ChengOblique,
                Picture::ShenWalkFrontRight,Picture::ChengWalkFrontRight,Picture::ShenWalkFrontLeft,Picture::ChengWalkFrontLeft,
                Picture::ShenWalkRearRight,Picture::ChengWalkRearRight,Picture::ShenWalkRearLeft,Picture::ChengWalkRearLeft,
                Picture::ExpeditionHero,Picture::ExpeditionProps})
            prepareWorldTexture(loadPicture(item));
        warmPicture(Picture::Scenery,2);
        warmPicture(Picture::ExpeditionProps,2);
        // Both distant landmarks can enter the first shoreline viewport before
        // their regional quests begin. The compositor uses their graded bitmaps.
        warmPicture(Picture::WellAssets,2);
        warmPicture(Picture::RiftProps,2);
        voyageArtPreparationMs=std::chrono::duration<double,std::milli>(
            std::chrono::steady_clock::now()-voyageStart).count();
        const auto moviePath=coastMovieFile();
        std::error_code moviePathError;
        const bool packagedMovie=!moviePath.empty()&&std::filesystem::is_regular_file(moviePath,moviePathError);
        if(packagedMovie)coastMovie.startFile(moviePath.wstring());
        else coastMovie.start(embeddedResource(2001));
        if(!coastMovie.frameAt(0,true)&&packagedMovie){
            coastMovie.start(embeddedResource(2001));
            coastMovie.frameAt(0,true);
        }
    }
    void trackFrame(double seconds){
        if(seconds>.12)return;
        frameSum+=seconds;
        if(++frameCount<24)return;
        double avg=frameSum/frameCount;
        if(avg>.0176)grassFraction=std::max(.18f,grassFraction*.72f);
        else if(avg<.0143)grassFraction=std::min(1.f,grassFraction+.06f);
        frameSum=0;frameCount=0;
    }
    std::wstring adapter() const{
        if(!hardware)return L"Microsoft WARP (software)";
        ComPtr<IDXGIDevice> dx;
        ComPtr<IDXGIAdapter> info;
        DXGI_ADAPTER_DESC desc{};
        if(SUCCEEDED(device.As(&dx))&&SUCCEEDED(dx->GetAdapter(&info))&&SUCCEEDED(info->GetDesc(&desc)))return desc.Description;
        return L"Direct3D hardware";
    }
    void resize(UINT w,UINT h){
        if(!w||!h||(width==w&&height==h))return;
        bool created=width!=0;width=w;height=h;
        context->OMSetRenderTargets(0,nullptr,nullptr);
        resetPictures();
        brush.Reset();overlay.Reset();output.Reset();finalOutput.Reset();sceneRead.Reset();scene.Reset();back.Reset();msaa.Reset();depthView.Reset();depth.Reset();
        D3D11_TEXTURE2D_DESC td{};td.Width=w;td.Height=h;td.MipLevels=td.ArraySize=1;
        td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.SampleDesc.Count=1;td.BindFlags=D3D11_BIND_RENDER_TARGET;
        if(swap){
            if(created)must(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0),"Resize window");
            must(swap->GetBuffer(0,IID_PPV_ARGS(back.GetAddressOf())),"Swap backbuffer");
        }else must(device->CreateTexture2D(&td,nullptr,&back),"Offscreen framebuffer");
        must(device->CreateRenderTargetView(back.Get(),nullptr,&finalOutput),"Display target");
        // Keep 2D sprites, subtitles and HUD at display resolution on WARP.
        if(!hardware){td.Width=std::max(1u,w*2/3);td.Height=std::max(1u,h*2/3);}
        sceneViewport={0,0,float(td.Width),float(td.Height),0,1};
        td.Format=DXGI_FORMAT_R11G11B10_FLOAT;td.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        must(device->CreateTexture2D(&td,nullptr,&scene),"HDR scene buffer");
        must(device->CreateShaderResourceView(scene.Get(),nullptr,&sceneRead),"HDR scene sampling");
        td.SampleDesc.Count=samples;td.BindFlags=D3D11_BIND_RENDER_TARGET;
        if(samples>1)must(device->CreateTexture2D(&td,nullptr,&msaa),"Antialiasing buffer");
        must(device->CreateRenderTargetView(samples>1?msaa.Get():scene.Get(),nullptr,&output),"Color target");
        td.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;td.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        must(device->CreateTexture2D(&td,nullptr,&depth),"Depth target");
        must(device->CreateDepthStencilView(depth.Get(),nullptr,&depthView),"Depth view");
        viewport={0,0,float(w),float(h),0,1};
        makeOverlay();
    }
    enum class CinemaSky { Stylized, World };
    void render(const Game& game,V eye,V focus,float time,bool title,bool panorama=false,bool cinemaCamera=false,
                CinemaSky cinemaSky=CinemaSky::Stylized,float ferryBlend=-1.f,const V* liftPosition=nullptr,
                bool followCamera=false,bool enableWorldPlayer=false,bool gameplayCels=false,float followFov=PI*.32f,bool showDecisionRing=false){
        playerCelDrawn=crewCelsDrawn=shoreCelsDrawn=shipGatesDrawn=false;
        actorFeet={};
        heroShadeBound=false;
        heroStrideCell=-1;
        shipStationsDrawn=shoreLandmarksDrawn=tidePostDrawn=shoreRadiosDrawn=false;
        arrivals={};
        bridgeGuidesDrawn=false;
        lanternsInScene=game.s.chapter==2&&!liftPosition;
        const bool pathLights=lanternsInScene&&gameplayCels&&followCamera&&!title&&!cinemaCamera;
        if(pathLights&&!shorePathLights)shorePathLights=staticBuffer(makeBeaconPathLights(),shorePathLightCount);
        if(pathLights&&!shoreEchoPavilions)shoreEchoPavilions=staticBuffer(makeShoreEchoPavilions(),shoreEchoCount);
        northernRecordersDrawn=false;
        wardBuildingDrawn=wardReceivingDrawn=wardPodDrawn=false;
        counterDrawn=collectorDrawn=archiveKeyDrawn=seaHornDrawn=false;
        recallBuoyDrawn=false;
        const bool outside=game.s.chapter>=2,dusk=game.s.chapter==3,last=game.s.chapter==4;
        const bool ferry=ferryBlend>=0.f;
        const V origin=liftPosition?(dusk?DawnWorldOrigin:ArchiveWorldOrigin):
            ferry&&dusk?DawnWorldOrigin:outside?V{}:FlightWorldOrigin;
        const V worldPlayer=game.worldPlayerAt();
        archiveReader131=game.s.at;archiveDepth131=game.s.chapter==4&&!title&&followCamera&&!cinemaCamera;
        const bool linked=game.flightGangwayLinked();
        const bool distantShip=game.s.chapter==2&&!linked&&game.s.shipWalkedAshore;
        const bool upperDeck=!outside&&game.s.shipDeck!=ShipDeck::Lower;
        const float daylight=linked?smooth((worldPlayer.z-(GangwayHatchZ-9.f))/(GangwayShoreZ-GangwayHatchZ+9.f)):
            outside?1.f:0.f;
        const bool coastalPanorama=panorama&&outside&&(!linked||worldPlayer.z>=GangwayShoreZ);
        const V sun=unit(mix(V{-.43f,.707f,.55f},V{-.55f,.707f,.48f},daylight));
        if(coastalPanorama&&!title){
            const V forward{std::sin(game.yaw),0,std::cos(game.yaw)};
            const float tilt=std::clamp(game.pitch-.20f,-.54f,.64f);
            focus=game.s.at+forward*8.7f+V{0,2.75f-tilt*16.f,0};
            eye=game.s.at-forward*13.7f+V{0,5.8f+tilt*4.f,0};
            for(int i=1;i<=7;i++){
                const float fraction=float(i)/7;
                const V at=mix(game.s.at,eye,fraction);
                eye.y=std::max(eye.y,game.s.at.y+(floorAt(game.s.chapter,at.x,at.z)+.48f-game.s.at.y)/fraction);
            }
        }else if(!title&&!cinemaCamera&&!followCamera){
            V forward{std::sin(game.yaw),0,std::cos(game.yaw)};
            focus=game.s.at+forward*mix(4.f,4.5f,daylight);
            const float incline=std::clamp((last?.68f:.82f)+game.pitch*.47f,.56f,1.21f);
            eye=focus-forward*46+V{0,46*incline,0};
        }
        XMMATRIX view=XMMatrixLookAtLH(xm(eye),xm(focus),XMVectorSet(0,1,0,0));
        cameraEye=eye;cameraChapter=game.s.chapter;scenicView=(coastalPanorama||(followCamera&&outside))&&!title;
        playLayerDepth=followCamera&&!title;
        const float defaultSpan=game.drill.active?18.4f:game.witness.active()?19.6f:game.inRift()?20.4f:
            game.aboardRecall()?13.25f:outside?22.8f:15.0f;
        // Visiting the auxiliary deck is distinct from having unlocked it.
        // Reach the ordinary deck span before crossing resets recallAboard.
        const float toHatch=smooth((worldPlayer.z-GangwayHatchZ+9.f)/9.f);
        const float deckSpan=game.aboardRecall()?mix(13.25f,15.f,toHatch):15.f;
        const float viewSpan=linked&&!title?mix(deckSpan,22.8f,daylight):defaultSpan;
        XMMATRIX proj=cinemaCamera?XMMatrixPerspectiveFovLH(.66f,float(width)/height,.15f,680):
            title||coastalPanorama||followCamera?
                XMMatrixPerspectiveFovLH((title||coastalPanorama)?PI*.32f:followFov,float(width)/height,.12f,680):
            XMMatrixOrthographicLH(viewSpan*float(width)/height,viewSpan,.075f,680);
        viewProj=view*proj;
        const XMMATRIX worldViewProj=XMMatrixTranslation(-origin.x,-origin.y,-origin.z)*viewProj;
        // Center the shadow volume on the navigable region rather than the camera.
        V aim=liftPosition?archiveLiftWorldPosition(.5f):ferry?V{64,19,182}:linked?V{0,10,-8}:
            last?V{0,9,35}:dusk?V{0,5,29}:outside?V{0,9,48}:flightToWorld({0,1,6});
        float span=ferry?250.f:linked?280.f:dusk||last?160.f:outside?260.f:90.f;
        const V shadowSun=linked?unit(V{-.55f,.707f,.48f}):sun;
        XMMATRIX lv=XMMatrixLookAtLH(xm(aim+shadowSun*(span*.69f)),xm(aim),XMVectorSet(0,1,0,0))*
            XMMatrixOrthographicLH(span,span,.6f,span*1.66f);
        Constants globals{};
        if(last){
            const auto& ringStop=archiveStops()[4];
            globals.wardSight={game.s.at.x,game.s.at.y+1.12f,game.s.at.z,0};
            globals.archiveOriginals={(game.s.finalArc&ArchiveWest)?1.f:0.f,
                (game.s.finalArc&ArchiveEast)?1.f:0.f,
                bit(game.s.dead,CaptainId)?1.f:(game.s.finalArc&ArchiveDuel)?-1.f:0.f,float(game.s.finalChoice)};
            globals.archiveKeySpace={ringStop.x,ringStop.z,archiveStops()[7].z,
                                     (game.s.finalArc&ArchiveEpilogueSeen)?1.f:0.f};
        }
        if(dusk){
            if(!last)globals.archiveKeySpace.w=game.returnBoatAvailable()?1.f:0.f;
            globals.hospitalService={(game.s.relayDone&DawnRelayDone)?1.f:0.f,
                (game.s.dawn&DawnBothPumps)==DawnBothPumps?1.f:0.f,
                float(game.s.dawnChoice),game.s.rescueStage==4?1.f:0.f};
            globals.wardSight={game.s.at.x,game.s.at.y+1.12f,game.s.at.z,rescueStops()[1].z};
        }
        if(pathLights){
            const auto approachRecorder=[&](int recordIndex){
                const auto& recorderStop=shoreStops()[recordIndex];
                const V recorderAt=game.locate(recorderStop);
                const float closeness=1.f-smooth((horizontal(game.s.at,recorderAt)-3.15f)/10.f);
                const float recorderLevel=1.f-smooth((std::abs(game.s.at.y-recorderAt.y)-3.1f)/4.f);
                return closeness*recorderLevel;
            };
            globals.shoreRecorders={approachRecorder(2),approachRecorder(3),
                                  bit(game.s.echo,2)?1.f:0.f,bit(game.s.echo,3)?1.f:0.f};
        }
        XMStoreFloat4x4(&globals.vp,worldViewProj);XMStoreFloat4x4(&globals.inverse,XMMatrixInverse(nullptr,worldViewProj));XMStoreFloat4x4(&globals.lightView,lv);
        const V worldEye=eye+origin;
        globals.eyeTime={worldEye.x,worldEye.y,worldEye.z,time};globals.sunMode={sun.x,sun.y,sun.z,ferry?2.f:last?3.f:dusk?2.f:daylight};
        const auto& grade=SceneGrades[game.s.chapter-1];
        const V gain=ferry?mix(SceneGrades[1].gain,SceneGrades[2].gain,ferryBlend):
            linked?mix(SceneGrades[0].gain,SceneGrades[1].gain,daylight):grade.gain;
        const V lift=ferry?mix(SceneGrades[1].lift,SceneGrades[2].lift,ferryBlend):
            linked?mix(SceneGrades[0].lift,SceneGrades[1].lift,daylight):grade.lift;
        globals.gradeGain={gain.x,gain.y,gain.z,0};
        globals.gradeLift={lift.x,lift.y,lift.z,0};
        const bool gateReleased=gangwayPermitted(game.s);
        globals.watchDeck={0.f,0.f,1.f,-100.f};
        if(!outside&&!title&&followCamera&&!cinemaCamera){
            const bool onRamp=game.s.shipDeck==ShipDeck::Ramp;
            const bool downhill=game.s.shipDeck==ShipDeck::Lookout||(onRamp&&std::cos(game.facing)<0.f);
            const bool returned=gateReleased&&game.s.shipWalkedAshore&&!game.aboardRecall();
            const bool shelter119=game.s.chapter==1&&!game.aboardRecall()&&
                (onRamp||game.s.shipDeck==ShipDeck::Lookout);
            globals.watchDeck={shelter119?2.f:1.f,returned?1.f:0.f,downhill?-1.f:1.f,onRamp?game.s.at.z-ShipRamp.aft:-100.f};
        }
        if(game.s.chapter<=2){
            const float direction=game.s.chapter==2&&game.s.shipWalkedAshore?1.f:-1.f;
            globals.wardSight={worldPlayer.x,worldPlayer.y+1.12f,worldPlayer.z,direction};
            const bool unavailable=game.tideActive()||game.trial.active||game.arena.active||
                                   game.drill.active||game.rift.duel;
            const auto& bank=game.s.recallGrid;
            globals.recallSignal={float(bank[0]),float(bank[1]),float(bank[2]),
                unavailable?0.f:game.s.recallChoice?3.f:game.recallAligned()?2.f:1.f};
        }
        const bool trackForeHatch=!outside&&!title&&!game.aboardRecall();
        if(trackForeHatch){
            if(!foreHatchSampled||time<foreHatchChangedAt)foreHatchChangedAt=time-1.f;
            else if(gateReleased!=foreHatchWasOpen)foreHatchChangedAt=time;
            foreHatchWasOpen=gateReleased;
            foreHatchSampled=true;
        }else foreHatchSampled=false;
        foreHatchProgress=gateReleased?(trackForeHatch?smooth((time-foreHatchChangedAt)/.78f):1.f):0.f;
        globals.shipServices={game.s.reactor?1.f:0.f,game.s.order?1.f:0.f,gateReleased?1.f:0.f,foreHatchProgress};
        archiveMastsDrawn=false;
        const bool mastPass=last&&archive&&archiveSize&&!archiveTiles.empty()&&!title&&!liftPosition&&!ferry&&
                            !cinemaCamera&&followCamera&&gameplayCels;
        globals.archiveMastService={-1.f,-1.f,0.f,-1.f};
        if(last){
            // -1 dormant, 0/1 in progress, 2 ready to submit, 3 actually recorded.
            const float replay=game.trace.state==TraceState::Playing?float(game.archiveMast.echoSamples):0.f;
            const float westMast=(game.s.finalArc&ArchiveWest)?3.f:!game.archiveMastActive(0)?-1.f:
                game.archiveMastReady(0)?2.f:replay;
            const float eastMast=(game.s.finalArc&ArchiveEast)?3.f:!game.archiveMastActive(1)?-1.f:
                game.archiveMastReady(1)?2.f:game.archiveMast.window(game.time)?1.f:0.f;
            globals.archiveMastService={westMast,eastMast,game.archiveMast.phase(game.time),
                mastPass?sat(game.archiveMast.remaining(game.time)/ArchiveDialHold):-1.f};
        }
        globals.dawnPumpService={-1.f,-1.f,0.f,0.f};
        if(game.s.dawn&DawnWardOpen){
            const auto plateContact=[&](int index){
                if(!dusk)return 0.f;
                const bool playing=game.trace.state==TraceState::Playing&&game.onDawnPlate(game.trace.at,index);
                return (game.onDawnPlate(game.s.at,index)?1.f:0.f)+(playing?2.f:0.f);
            };
            const float westPower=(game.s.dawn&DawnWest)?2.f:sat(game.westCharge/DawnWestChargeTime);
            const float eastPower=(game.s.dawn&DawnEast)?3.f:(game.s.dawn&DawnEastAligned)?2.f:
                                  sat(game.dawnSync/DawnEastHold);
            globals.dawnPumpService={westPower,eastPower,plateContact(0),plateContact(1)};
        }
        globals.deckEmitter={0,0,0,0};
        const V lampOrigin=flightToWorld({0,0,0});
        globals.hullLightSpace={lampOrigin.x,lampOrigin.z,HullLampInset,(sightReviewMode>=3||pearlReviewMode==1)?1.f:0.f};
        const bool guideLive=game.bridge.phase&&!bit(game.s.dead,BridgeGuardId);
        const auto guideState=[&](int index){
            return bit(game.bridge.lamps,index)?2.f:guideLive?1.f:0.f;
        };
        globals.materialResponse={captureBaseInk?0.f:1.f,guideState(0),guideState(1),0.f};
        const auto& lights63=saltTrailLanterns();
        for(size_t beacon63=0;beacon63<lights63.size();++beacon63){
            const auto lamp63=lights63[beacon63];
            globals.saltLamps[beacon63]={lamp63.x,lamp63.y,lamp63.z,
                (!captureUnlitTrail&&game.s.chapter==2)?1.f:0.f};
        }
        static_assert(HullCeilingBays.size()==5);
        for(size_t bayIndex=0;bayIndex<HullCeilingBays.size();++bayIndex){
            const auto& room=HullCeilingBays[bayIndex];
            globals.ceilingBays[bayIndex]={room.aft,room.fore,
                static_cast<float>(room.windows)/(room.fore-room.aft),room.railHalfSpan};
        }
        if(game.s.chapter==1&&game.s.shipDeck==ShipDeck::Lower){
            const V lampCentre=game.locate(flightStops()[0])+origin;
            const float lampEnergy=(game.s.crew&1u)?-.34f:
                (.88f+.59f*std::sin(deckWavePhase()*3.14159265f));
            globals.deckEmitter={lampCentre.x,lampCentre.y,lampCentre.z,lampEnergy};
        }
        const auto plateActive=[&](int index){
            if(game.onPlate(game.s.at,index))return 1.f;
            return game.trace.state==TraceState::Playing&&game.onPlate(game.trace.at,index)?2.f:0.f;
        };
        inlaysDrawn=game.s.chapter==2&&!title&&!cinemaCamera&&followCamera&&gameplayCels&&
            !liftPosition&&!(game.s.side&VaultOpened);
        const bool vaultOpen=(game.s.side&VaultOpened)!=0;
        globals.vaultSignal={0,0,vaultOpen?1.f:sat(game.plateSync/VaultHold),vaultOpen?1.f:0.f};
        globals.letterSignal={float(game.s.reply),(game.s.side&VaultRead)?1.f:0.f,ReplyShelter::level()+2.93f,0.f};
        if(lanternsInScene&&!vaultOpen){
            globals.vaultSignal.x=plateActive(0);globals.vaultSignal.y=plateActive(1);
        }
        globals.beaconService={shoreBeaconLampLevel(game.s.ending,0,-1.f),
            shoreBeaconLampLevel(game.s.ending,1,-1.f),shoreBeaconLampLevel(game.s.ending,2,-1.f),
            float(game.s.ending)};
        const bool stylizedSky=cinemaCamera&&cinemaSky==CinemaSky::Stylized;
        globals.control={hardware?1.f:2.f,float(width),float(height),stylizedSky?2.f:title?1.f:0.f};
        if(game.nearHarbor()){
            const float exposure=smooth((-85.f-game.s.at.x)/16.f);
            globals.coastWeather={game.s.harborArrived?0.f:exposure,game.s.harborArrived?exposure:0.f,0,0};
        }
        if(game.inRift()&&game.riftStormActive()){
            globals.coastWeather={.43f*smooth((game.s.at.x-73.f)/14.f),0,0,0};
        }
        if(game.aboardRecall()){
            globals.coastWeather=game.s.recallChoice==1?XMFLOAT4{0,.52f,.14f,0}:
                XMFLOAT4{0,0,game.s.recallChoice==2?.84f:.57f,0};
        }
        // The fourth channel carries the two-sided course dial state.
        globals.coastWeather.w=game.trial.active?2.f:game.s.bestTrial>0?1.f:0.f;
        const auto radioLevel=[&](unsigned tone){
            return (game.s.side&ShoreRadioResult)?3.f:(game.s.side&tone)?2.f:
                   (game.s.side&ShoreRadioStarted)?1.f:0.f;
        };
        const unsigned routes=((game.s.tideFlags&TideDelivered)?1u:0u)|(game.s.tideTones==3?2u:0u)|
                              ((game.s.tideFlags&TideAirborne)?4u:0u);
        globals.arrivalService={radioLevel(ShoreRadioWest),radioLevel(ShoreRadioEast),float(routes),
                                (game.s.tideFlags&TideOpened)?1.f:0.f};
        context->UpdateSubresource(uniform.Get(),0,nullptr,&globals,0,0);
        context->VSSetConstantBuffers(0,1,uniform.GetAddressOf());context->PSSetConstantBuffers(0,1,uniform.GetAddressOf());
        const bool drawShipGates=followCamera&&!title&&(!outside||linked)&&!game.aboardRecall();
        const unsigned gateLocks=shipBulkheadLockBits(game);
        const bool drawTidePost=followCamera&&gameplayCels&&!title&&!cinemaCamera&&
            game.s.chapter==2&&game.visible(tideStops()[0]);
        unsigned shoreRadios=0;
        if(followCamera&&gameplayCels&&!title&&!cinemaCamera&&game.s.chapter==2)
            for(const auto& stop:shoreRadioStops())if(game.visible(stop))shoreRadios|=1u<<stop.index;
        const auto drawShoreRadioBodies=[&](){
            for(unsigned i=0;i<shoreRadioBodies.size();i++)
                if(shoreRadios&(1u<<i))bindDraw(shoreRadioBodies[i].Get(),shoreRadioSizes[i]);
        };
        const bool closeForeShutter=!outside&&!game.aboardRecall()&&foreHatchProgress<.999f;
        shipExteriorDrawn=false;
        // Mirror the original architecture only in paired historical controls.
        // All current gameplay, movie and visibility samples use the full hull.
        const bool bareDeckhead=captureBareDeckhead||sightReviewMode>=3;
        const auto shipDressing=[&](){
            if(!bareDeckhead)bindDraw(bridgeMeridian.Get(),bridgeMeridianCount);
            if(linked||distantShip){
                bindDraw(shipExterior.Get(),shipExteriorSize);
                shipExteriorDrawn=true;
            }
            if(closeForeShutter)bindDraw(shipForeShutter.Get(),shipForeShutterSize);
            bindDraw(shipRamp.Get(),shipRampSize);
            if(upperDeck||followCamera)bindDraw(shipLookout.Get(),shipLookoutSize);
            if(drawShipGates){
                for(unsigned gate=0;gate<2;gate++){
                    const unsigned slot=2u*gate+((gateLocks>>gate)&1u);
                    bindDraw(bulkheads[slot].Get(),bulkheadSizes[slot]);
                }
                shipGatesDrawn=true;
            }
        };
        const auto drawMooredShip=[&](){
            bindDraw(ship.Get(),shipSize);
            shipDressing();
            bindDraw(shipGangway.Get(),shipGangwaySize);
        };
        auto landscape=[&](){
            if(liftPosition){
                bindDraw(dawnFerryTerrain.Get(),dawnFerryTerrainSize);
                bindDraw(archiveLiftTerrain.Get(),archiveLiftTerrainSize);
                bindDraw(liftShaft.Get(),liftShaftSize);
                return;
            }
            if(ferry){
                bindDraw(shore.Get(),shoreSize);
                bindDraw(dawnFerryTerrain.Get(),dawnFerryTerrainSize);
                if(distantShip)drawMooredShip();
                return;
            }
            bindDraw(last?archive.Get():dusk?dawn.Get():outside?shore.Get():ship.Get(),
                     last?archiveSize:dusk?dawnSize:outside?shoreSize:shipSize);
            if(!outside)shipDressing();
            if(outside&&(linked||distantShip))drawMooredShip();
            if(!outside&&linked){
                bindDraw(shore.Get(),shoreSize);
                bindDraw(shipGangway.Get(),shipGangwaySize);
            }
        };
        ID3D11ShaderResourceView* none=nullptr;
        context->PSSetShaderResources(0,1,&none);
        context->IASetInputLayout(layout.Get());context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        const bool wardScene=dusk&&!liftPosition&&!ferry&&gameplayCels&&followCamera&&!title&&!cinemaCamera;
        const bool buoyScene=pathLights&&!ferry&&game.recallAvailable();
        const bool landingScene=(linked||distantShip)&&!liftPosition&&!ferry&&
                                gameplayCels&&followCamera&&!title&&!cinemaCamera;
        if(buoyScene&&!recallBuoy)recallBuoy=staticBuffer(makeRecallBuoy(),recallBuoyCount);
        if(landingScene&&!gangwayEntryLights)
            gangwayEntryLights=staticBuffer(makeGangwayEntryLights(),gangwayEntryCount);
        const bool receivingScene=wardScene&&game.s.rescueStage>0;
        const int wardRoute110=receivingScene&&game.s.rescueStage==4?game.s.rescueRoute:0;
        const bool collectorScene=last&&!liftPosition&&!ferry&&gameplayCels&&followCamera&&!title&&!cinemaCamera;
        const bool endingRing=showDecisionRing&&last&&!liftPosition&&!ferry&&!title&&cinemaCamera;
        if(endingRing&&!archiveCollector)archiveCollector=staticBuffer(makeArchiveControlRing(),archiveCollectorCount);
        const bool seaHornScene=collectorScene&&game.s.finalChoice!=0;
        const bool keyScene=collectorScene&&bit(game.s.dead,CaptainId)&&game.s.finalChoice==0;
        if(collectorScene){
            const bool opened=(game.s.finalArc&ArchiveConsent)!=0;
            const int variant=2*game.s.dawnChoice+int(opened);
            if(!archiveCounter||archiveCounterVariant!=variant){
                archiveCounter=staticBuffer(makeArchiveCounter(opened,game.s.dawnChoice),archiveCounterCount);
                archiveCounterVariant=variant;
            }
            if(!archiveCollector)archiveCollector=staticBuffer(makeArchiveControlRing(),archiveCollectorCount);
            if(keyScene&&!archiveKeyBody)archiveKeyBody=staticBuffer(makeArchiveDecisionKey(),archiveKeyCount);
            if(seaHornScene&&!archiveSeaHorn)archiveSeaHorn=staticBuffer(makeArchiveSeaHorn(),archiveHornCount);
        }
        if(wardScene&&!wardBuilding)wardBuilding=staticBuffer(makeWardStation(false),wardBuildingSize);
        if(receivingScene&&(!wardReceiving||wardPattern110!=wardRoute110)){
            wardReceiving=staticBuffer(makeWardStation(true,wardRoute110),wardReceivingSize);
            wardPattern110=wardRoute110;
        }
        const int shadowRegion=liftPosition?28:ferry?24:(linked?20:game.s.chapter*4)+((upperDeck||(!outside&&followCamera))?2:0);
        const int shadowScene=shadowRegion+(drawShipGates?32+int(gateLocks)*32:0)+
            (drawTidePost?256:0)+int(shoreRadios)*512+(distantShip?16384:0)+(bareDeckhead?65536:0)+
            (pathLights?131072:0)+(wardScene?262144:0)+(receivingScene?524288:0)+
            (collectorScene?1048576:0)+(seaHornScene?2097152:0)+
            (collectorScene&&(game.s.finalArc&ArchiveConsent)?4194304:0)+
            (buoyScene?8388608:0)+(landingScene?16777216:0)+(endingRing?33554432:0)+
            67108864*wardRoute110;
        if(shadowChapter!=shadowScene){
            shadowChapter=shadowScene;
            D3D11_VIEWPORT square{0,0,2048,2048,0,1};
            context->RSSetViewports(1,&square);context->RSSetState(shadowRaster.Get());
            context->OMSetDepthStencilState(depthOn.Get(),0);context->OMSetRenderTargets(0,nullptr,shadowView.Get());
            context->ClearDepthStencilView(shadowView.Get(),D3D11_CLEAR_DEPTH,1,0);
            context->VSSetShader(shadowVS.Get(),nullptr,0);context->PSSetShader(nullptr,nullptr,0);landscape();
            if(drawTidePost)bindDraw(tidePost.Get(),tidePostSize);
            if(wardScene)bindDraw(wardBuilding.Get(),wardBuildingSize);
            if(buoyScene)bindDraw(recallBuoy.Get(),recallBuoyCount);
            if(landingScene)bindDraw(gangwayEntryLights.Get(),gangwayEntryCount);
            if(receivingScene)bindDraw(wardReceiving.Get(),wardReceivingSize);
            if(collectorScene){
                bindDraw(archiveCounter.Get(),archiveCounterCount);
                bindDraw(archiveCollector.Get(),archiveCollectorCount);
                if(seaHornScene)bindDraw(archiveSeaHorn.Get(),archiveHornCount);
            }else if(endingRing)bindDraw(archiveCollector.Get(),archiveCollectorCount);
            if(lanternsInScene){
                bindDraw(courseArch.Get(),courseArchSize);
                bindDraw(clockGate.Get(),clockGateCount);
                drawTideLanterns(game);
                if(pathLights)bindDraw(shorePathLights.Get(),shorePathLightCount);
                if(pathLights)bindDraw(shoreEchoPavilions.Get(),shoreEchoCount);
            }
            drawShoreRadioBodies();
        }
        context->RSSetViewports(1,&sceneViewport);context->RSSetState(raster.Get());
        context->OMSetRenderTargets(1,output.GetAddressOf(),depthView.Get());context->ClearDepthStencilView(depthView.Get(),D3D11_CLEAR_DEPTH,1,0);
        context->OMSetDepthStencilState(depthOff.Get(),0);context->IASetInputLayout(nullptr);
        context->VSSetShader(skyVS.Get(),nullptr,0);context->PSSetShader(skyPS.Get(),nullptr,0);context->Draw(3,0);
        context->OMSetDepthStencilState(depthOn.Get(),0);context->IASetInputLayout(layout.Get());
        const bool depthCamera=followCamera&&!title&&!cinemaCamera;
        shipExteriorDrawn=false;
        // Resolve one immutable pose for this camera pass, including breathing
        // and the sloped deck. No separate simulation clock for the shadow.
        PlayerFooting heroPose=enableWorldPlayer&&game.grounded?
            playerFooting(game,eye,time):PlayerFooting{};
        if(terminalLift>.0001f)heroPose.coat={};
        CrewDrawList crewDraws;
        if(gameplayCels&&depthCamera)prepareDepthCrew(game,eye,origin,time,enableWorldPlayer,heroPose,crewDraws);
        else lensActors94={};
        crewStep93=0.f; // One live gameplay draw consumes the step.
        contactForward=unit(focus-eye);contactFov=depthCamera?followFov:0.f;
        bindActorContacts(game,eye,origin,sun,gameplayCels&&depthCamera,enableWorldPlayer&&depthCamera&&game.grounded,heroPose,crewDraws);
        shadowPixelCounts={};
        if(inspectActorShadowPixels)beginShadowObservation(origin);
        context->VSSetShader(meshVS.Get(),nullptr,0);
        context->PSSetShader(inspectActorShadowPixels?(inspectNear87?observedMesh87.Get():diagnosticMeshPS.Get()):meshPS.Get(),nullptr,0);
        context->PSSetShaderResources(0,1,shadowRead.GetAddressOf());context->PSSetSamplers(0,1,shadowSampler.GetAddressOf());
        if(liftPosition){
            landscape();
            D3D11_MAPPED_SUBRESOURCE mapped{};
            must(context->Map(liftPlatform.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"Move lift platform");
            auto* vertices=static_cast<Vertex*>(mapped.pData);
            for(const auto& source:liftPlatformLocal.vertices){
                *vertices=source;
                vertices->pos+=*liftPosition;
                ++vertices;
            }
            context->Unmap(liftPlatform.Get(),0);
            bindDraw(liftPlatform.Get(),static_cast<UINT>(liftPlatformLocal.vertices.size()));
        }else if(ferry)landscape();
        else if(outside&&!dusk&&!last&&!title){
            drawVisibleTiles(shore.Get(),shoreTiles);
            const float grassBudget=hardware?grassFraction:std::min(grassFraction,.32f);
            drawVisibleTiles(grass.Get(),grassTiles,grassBudget);
            if(linked||distantShip)drawMooredShip();
        }else if(dusk&&!title){
            drawVisibleTiles(dawn.Get(),dawnTiles);
            if(horizontal(eye,game.locate(dawnStops()[8]))<46.f){
                using Phase=DawnGarden138::Phase;
                const auto phase=game.dawnGarden138.phase;
                const bool flowing=phase==Phase::ToBed||phase==Phase::Watering;
                const unsigned slot=phase==Phase::Watered?flowerSteps138+2:
                    flowing?1u+static_cast<unsigned>(std::lround(sat(game.dawnGardenFlow138())*float(flowerSteps138))):0u;
                bindDraw(dawnGardenState138[slot].Get(),dawnGardenSize138[slot]);
            }
        }else if(last&&!title)drawVisibleTiles(archive.Get(),archiveTiles,1.f,mastPass?&archiveMastsDrawn:nullptr);
        else landscape();
        if(lanternsInScene){
            bindDraw(courseArch.Get(),courseArchSize);
            const V gate{CourseArch::x,CourseArch::datum()+CourseArch::spring,CourseArch::z};
            recordArrival(2,courseArchSize,gate,horizontal(game.s.at,gate),static_cast<unsigned>(globals.coastWeather.w));
            bindDraw(clockGate.Get(),clockGateCount);
            drawTideLanterns(game);
            if(pathLights)bindDraw(shorePathLights.Get(),shorePathLightCount);
            if(pathLights&&shoreEchoPavilions&&shoreEchoCount){
                bindDraw(shoreEchoPavilions.Get(),shoreEchoCount);
                northernRecordersDrawn=true;
            }
        }
        if(drawTidePost){
            bindDraw(tidePost.Get(),tidePostSize);
            tidePostDrawn=true;
            const V doorway{TidePostWalls.east,tidePorch().top+1.5f,TidePorch::midZ};
            recordArrival(1,tidePostSize,doorway,horizontal(game.s.at,game.locate(tideStops()[0])),game.s.tideFlags);
        }
        if(!title&&!cinemaCamera&&ferryBlend<0.f&&!liftPosition){
            drawGlassBreathInlay(game);
            drawWallPoem147(game,origin);
            drawPassageHood(game);
            drawThirdKnockGrille141(game,origin);
            drawPostalShelf143(game);
            drawBreakwaterLens(game);
            drawEastHandoff(game);
        }
        if(inlaysDrawn)bindDraw(vaultInlays.Get(),vaultInlayCount);
        if(endingRing){bindDraw(archiveCollector.Get(),archiveCollectorCount);collectorDrawn=true;}
        std::vector<Vertex> nearCanopy;
        if(gameplayCels&&followCamera&&!title&&!cinemaCamera){
            if(game.s.chapter==1)drawDepthShipStations(game,origin);
            if(landingScene&&horizontal(worldEye,V{0,0,GangwayShoreZ})<59.f)
                bindDraw(gangwayEntryLights.Get(),gangwayEntryCount);
            if(buoyScene&&horizontal(worldEye,game.locate(recallStops()[0]))<47.f){
                bindDraw(recallBuoy.Get(),recallBuoyCount);
                recallBuoyDrawn=true;
            }
            if(collectorScene){
                if(horizontal(eye,game.locate(archiveStops()[1]))<48.f){
                    bindDraw(archiveCounter.Get(),archiveCounterCount);
                    counterDrawn=true;
                }
                if(horizontal(eye,game.locate(archiveStops()[4]))<58.f){
                    bindDraw(archiveCollector.Get(),archiveCollectorCount);
                    collectorDrawn=true;
                    if(keyScene){
                        bindDraw(archiveKeyBody.Get(),archiveKeyCount);
                        archiveKeyDrawn=true;
                    }
                }
                if(seaHornScene&&horizontal(eye,game.locate(archiveStops()[7]))<48.f){
                    bindDraw(archiveSeaHorn.Get(),archiveHornCount);
                    seaHornDrawn=true;
                }
            }
            if(wardScene){
                if(horizontal(eye,game.locate(dawnStops()[1]))<58.f){
                    bindDraw(wardBuilding.Get(),wardBuildingSize);
                    wardBuildingDrawn=true;
                }
                if(receivingScene&&horizontal(eye,game.locate(rescueStops()[1]))<51.f){
                    bindDraw(wardReceiving.Get(),wardReceivingSize);
                    wardReceivingDrawn=true;
                }
                if((game.rescue.active||game.s.rescueStage==4)&&horizontal(eye,wardPodLocation(game))<48.f){
                    wardPodMesh.vertices.clear();
                    appendWardPod(wardPodMesh,game,time);
                    uploadWorldVertices(wardPodMesh.vertices);
                    bindDraw(celQuad.Get(),static_cast<UINT>(wardPodMesh.vertices.size()));
                    wardPodDrawn=true;
                }
            }
            if(game.s.chapter==2){
                drawShoreRadioBodies();
                if(shoreRadios&1u){
                    const V receiver=game.locate(shoreRadioStops()[0]);
                    recordArrival(0,shoreRadioSizes[0],receiver+V{0,1.8f,0},horizontal(game.s.at,receiver),
                                  game.s.side&ShoreRadioMask);
                }
                drawShoreRadioLampMeshes(game,shoreRadios);
                shoreRadiosDrawn=shoreRadios!=0;
                drawDepthShoreScenery(game,eye,origin,enableWorldPlayer,nearCanopy);
                drawDepthShoreLandmarks(game,eye,origin,time);
            }
            if(probeMember92>=0)captureSoles92(0);
            submitDepthCrew(crewDraws);
            if(probeMember92>=0)captureSoles92(1);
        }
        if(enableWorldPlayer&&followCamera&&!title&&!cinemaCamera&&game.grounded)
            drawGroundedPlayerCel(heroPose,eye,origin,
                game.s.chapter==4&&game.eastHandoff.active&&terminalLift<=.001f&&game.eastHandoffSafe()?
                unit(V{EastHandoffTouch::pressX-game.s.at.x,0.f,EastHandoffTouch::pressZ-game.s.at.z})*
                    EastHandoffTouch::protagonistReach(game.eastHandoff):V{});
        if(probeMember92>=0)captureSoles92(2);
        contactSamples[0].drawn=playerCelDrawn;
        // The player now owns its depth before the transparent, depth-read
        // foreground pass. A nearer sleeve can overlap the hero naturally.
        if(gameplayCels&&followCamera&&!title&&!cinemaCamera)submitForegroundCrew(crewDraws);
        if(!nearCanopy.empty())sendWorldCels(loadPicture(Picture::Scenery),nearCanopy,true);
        if(probeMember92>=0)captureSoles92(3);
        context->OMSetRenderTargets(0,nullptr,nullptr);
        if(inspectActorShadowPixels)endShadowObservation();
        if(samples>1)context->ResolveSubresource(scene.Get(),0,msaa.Get(),0,DXGI_FORMAT_R11G11B10_FLOAT);
        context->RSSetViewports(1,&viewport);
        context->OMSetRenderTargets(1,finalOutput.GetAddressOf(),nullptr);
        context->OMSetDepthStencilState(depthOff.Get(),0);context->IASetInputLayout(nullptr);
        context->VSSetShader(skyVS.Get(),nullptr,0);context->PSSetShader(finishPS.Get(),nullptr,0);
        context->PSSetShaderResources(1,1,sceneRead.GetAddressOf());context->PSSetSamplers(1,1,postSampler.GetAddressOf());
        context->Draw(3,0);context->PSSetShaderResources(1,1,&none);
        context->PSSetShaderResources(3,1,&none);
        const std::array<ID3D11ShaderResourceView*,8> clearCrewViews{};
        context->PSSetShaderResources(4,8,clearCrewViews.data());
        context->OMSetRenderTargets(0,nullptr,nullptr);
    }
    float deckReplyAge=-10.f;
    float deckWavePhase() const{
        if(deckReplyAge<0.f||deckReplyAge>=.81f)return 0.f;
        if(deckReplyAge<.30f)return deckReplyAge/.30f;
        return deckReplyAge<.40f?0.f:(deckReplyAge-.40f)/.41f;
    }
    bool project(V at,float& x,float& y) const{
        XMFLOAT4 p;
        XMStoreFloat4(&p,XMVector4Transform(xm(at,1),viewProj));
        if(p.w<.10f)return false;
        x=(.5f+.5f*p.x/p.w)*width;y=(.5f-.5f*p.y/p.w)*height;
        return p.z>=0&&p.z<=p.w&&x>=-200&&x<=width+200&&y>=-250&&y<=height+290;
    }
    bool usesPlayLayerDepth() const{return playLayerDepth;}
    // Presentation-only terminal rig. These values never advance the simulation.
    float terminalLift=0.f,terminalPress=0.f,terminalAim=0.f;
    float terminalTipX=0.f,terminalTipY=0.f;
    bool terminalPointing=false,terminalFront=false,terminalArcReady=false;
    float terminalElbowX=0.f,terminalElbowY=0.f;
    std::array<float,5> terminalArcX{},terminalArcY{};
    static float terminalBearing(float slot){return 1.51f+(2.f-slot)*.555f;}
    bool drewPlayerInWorld() const{return playerCelDrawn;}
    // Distinct from a regular depth-cel submission and not a pixel claim.
    unsigned heroActionPaint101=0;
    auto actorFooting(int actor) const{
        return actor>=-1&&actor<4?actorFeet[actor+1]:ActorFooting{};
    }
    const auto& actorContactSamples() const{return contactSamples;}
    const auto& actorContactMarks() const{return contactMarks;}
    V contactCameraForward() const{return contactForward;}
    float contactCameraFov() const{return contactFov;}
    bool inspectActorShadowPixels=false,inspectNear87=false,inspectCheng89=false;
    void allowCrewReturn93(float dt93){
        if(crewStep93>0.f||!(dt93>0.f&&dt93<=.10f))lensActors94={};
        crewStep93=dt93>0.f&&dt93<=.10f?dt93:0.f;
    }
    auto lensReturn93() const{return lensActors94[0];}
    auto xuReturn94() const{return lensActors94[1];}
    auto xuCoverage94() const{return xuInkSum94;}
    auto linCoverage93() const{return linInkSum93;}
    int probeMember92=-1;
    const auto& measuredSoles92() const{return soleAudit92;}
    auto nearPixels87() const{return nearCount87;}
    unsigned nearCandidates87() const{return nearFeet87;}
    auto actorShadowPixels() const{return shadowPixelCounts;}
    bool ownsAirContact() const{return airContactManaged;}
    void noteAirCelDraw(){if(airContactManaged)contactSamples[0].drawn=true;}
    V heroCelSupport() const{return heroInkSupport;}
    V heroShadeSupport() const{return heroShadowSupport;}
    V heroInkPointForCoat() const{return heroInkSupport;}
    bool heroShadowBound() const{return heroShadeBound;}
    int heroStrideIndex() const{return heroStrideCell;}
    bool drewCrewInWorld() const{return crewCelsDrawn;}
    bool drewShipGatesInWorld() const{return shipGatesDrawn;}
    bool drewShipExteriorInWorld() const{return shipExteriorDrawn;}
    bool drewShipStationsInWorld() const{return shipStationsDrawn;}
    bool drewBridgeGuidesInWorld() const{return bridgeGuidesDrawn;}
    bool drewShoreLandmarksInWorld() const{return shoreLandmarksDrawn;}
    bool drewNorthernRecorders() const{return northernRecordersDrawn;}
    bool drewWardBuilding() const{return wardBuildingDrawn;}
    bool drewArchiveMasts() const{return archiveMastsDrawn;}
    bool drewWardReceiving() const{return wardReceivingDrawn;}
    bool drewWardPod() const{return wardPodDrawn;}
    bool drewArchiveCounter() const{return counterDrawn;}
    bool drewArchiveCollector() const{return collectorDrawn;}
    bool drewArchiveKey() const{return archiveKeyDrawn;}
    bool drewSeaHorn() const{return seaHornDrawn;}
    bool drewRecallBuoy() const{return recallBuoyDrawn;}
    bool drewTideLanternsInWorld() const{return lanternsInScene;}
    bool drewShoreSceneryInWorld() const{return shoreCelsDrawn;}
    // Measure the actual submitted ring centres against the original painted
    // fork at eight azimuths. This path only runs during the grove capture.
    void writeGrovePins(std::ostream& log){
        auto& atlas=loadPicture(Picture::Scenery);
        std::vector<Vertex> grovePinVertices;
        grovePinVertices.reserve(groveCapacity);
        size_t views=0,forks=0,lowBark=0,bare=0;
        size_t sidePins=0,ringBreaks=0,taperFaults=0,bowed=0;
        float worstJoint=0.f;
        float forkGap=0.f,rootGap=0.f;
        for(const auto& tree:scenery()){
            if(!tree.tree)continue;
            const int cell=tree.hue<.5f?0:1;
            const auto pins=shoreTreeFrame(cell);
            const auto crop=atlas.cells.at(cell);
            const float surfaceY=shoreSurfaceGrid().height(tree.at.x,tree.at.z);
            for(int step=0;step<8;++step){
                grovePinVertices.clear();
                const float angle=float(step)*PI*.25f;
                const V eyePoint=tree.at+V{std::cos(angle)*11.f,2.f,std::sin(angle)*11.f};
                appendShoreTree(grovePinVertices,atlas,cell,tree,eyePoint,V{},1.f);
                V forkPoint{};
                bool pinned=false,rooted=false;
                size_t stemIndex=0;
                std::array<std::array<V,groveSteps+1>,groveLimbs> centres{};
                std::array<V,6> priorEdge{};
                V ringSum{},tipSum{},initialEdge{},finalEdge{};
                for(const auto& vert:grovePinVertices){
                    if(vert.material==25.f){
                        const float u=(vert.u*atlas.width-crop.left-.5f)/(crop.right-crop.left-1.f);
                        if(vert.color.y==0.f&&std::abs(u-pins.rootU)<.0001f){
                            rootGap=std::max(rootGap,length(vert.pos-V{tree.at.x,surfaceY-.038f,tree.at.z}));
                            rooted=true;
                        }
                        if(vert.color.y==pins.forkHeight&&std::abs(u-pins.forkU)<.0001f){
                            forkPoint=vert.pos;pinned=true;
                        }
                    }
                    if(vert.material!=67.f)continue;
                    if(vert.pos.y<surfaceY+tree.size*.32f)++lowBark;
                    const size_t limbIndex=stemIndex/(groveRingStride*groveSteps);
                    if(limbIndex>=groveLimbs){++bare;break;}
                    const size_t strip=(stemIndex/groveRingStride)%groveSteps;
                    const size_t corner=stemIndex%groveRingStride;
                    if(corner%6u==0u){
                        ringSum=ringSum+vert.pos;
                        if(strip&&length(vert.pos-priorEdge[corner/6u])>.00001f)++ringBreaks;
                        if(strip==0&&corner==0)initialEdge=vert.pos;
                    }
                    if(corner%6u==1u){
                        priorEdge[corner/6u]=vert.pos;tipSum=tipSum+vert.pos;
                        if(corner==1u)finalEdge=vert.pos;
                    }
                    auto& row=centres[limbIndex];
                    if(corner==groveRingStride-1u){
                        if(strip==0){
                            row[0]=ringSum*(1.f/6.f);
                            const bool child=limbIndex>=groveLeaders;
                            const V expected=child?centres[groveParents[limbIndex]][groveKnots[limbIndex]]:forkPoint;
                            const float delta=length(row[0]-expected);
                            forkGap=std::max(forkGap,delta);
                            if(child){worstJoint=std::max(worstJoint,delta);++sidePins;}
                            ++forks;
                        }
                        row[strip+1u]=tipSum*(1.f/6.f);
                        if(strip+1u==groveSteps){
                            if(length(finalEdge-row[groveSteps])>=length(initialEdge-row[0])*.15f)++taperFaults;
                            const V chord=unit(row[groveSteps]-row[0]);
                            float deviation=0.f;
                            for(unsigned n=1;n<groveSteps;++n)
                                deviation=std::max(deviation,length(cross(chord,row[n]-row[0])));
                            if(deviation>tree.size*.004f)++bowed;
                        }
                        ringSum=V{};tipSum=V{};
                    }
                    ++stemIndex;
                }
                if(!pinned||!rooted||stemIndex!=groveLimbs*groveSteps*groveRingStride)++bare;
                ++views;
            }
        }
        log<<"pinViews="<<views<<"\npinForks="<<forks<<"\nlowBark="<<lowBark<<"\nmissingPins="<<bare
           <<"\nforkGap="<<forkGap<<"\nrootGap="<<rootGap<<"\n";
        log<<"sidePins="<<sidePins<<"\nsideGap="<<worstJoint<<"\nringBreaks="<<ringBreaks
           <<"\ntaperFaults="<<taperFaults<<"\nbowed="<<bowed<<"\n";
    }
    bool drewTidePostInWorld() const{return tidePostDrawn;}
    bool drewVaultInlays() const{return inlaysDrawn;}
    bool drewClockGate() const{return lanternsInScene;}
    bool drewShoreRadiosInWorld() const{return shoreRadiosDrawn;}
    void noteShoreFallback(int id){if(id>=0&&id<2)arrivals[id].fallback=true;}
    auto shoreArrival(int id) const{
        auto entry=id>=0&&id<3?arrivals[id]:ArrivalDraw{};
        if(!entry.submitted)return entry;
        entry.projected=project(entry.anchor,entry.screenX,entry.screenY)&&entry.screenX>=0.f&&entry.screenY>=0.f&&
                        entry.screenX<float(width)&&entry.screenY<float(height);
        // This optional observation is an anchor terrain test, not a GPU
        // visibility query. Preserve the actual submission even when hidden.
        const auto& bed=shoreSurfaceGrid();
        const int probes=std::clamp(int(horizontal(cameraEye,entry.anchor)*2.f),2,192);
        for(int j=1;j<probes;++j){
            const V p=mix(cameraEye,entry.anchor,float(j)/float(probes));
            if(bed.height(p.x,p.z)>p.y+.025f){entry.blocked=true;break;}
        }
        return entry;
    }
    float layerDistance(V anchor) const{
        return XMVectorGetW(XMVector4Transform(xm(anchor,1),viewProj));
    }
    bool deckOccludesLayer(V anchor,float rise) const{
        if(!playLayerDepth||cameraChapter!=1)return false;
        const bool nearRamp=std::min(cameraEye.x,anchor.x)<ShipRamp.east&&std::max(cameraEye.x,anchor.x)>ShipRamp.west&&
            std::min(cameraEye.z,anchor.z)<ShipRamp.fore&&std::max(cameraEye.z,anchor.z)>ShipRamp.aft;
        const auto behindSlab=[&](float lift){
            const V point=anchor+V{0,lift,0};
            const float y=ShipLookoutHeight-ShipLookoutSlab*.45f;
            if((point.y-y)*(cameraEye.y-y)<0.f){
                const V cut=mix(cameraEye,point,(y-cameraEye.y)/(point.y-cameraEye.y));
                if(ShipLookout.contains(cut.x,cut.z,.11f))return true;
            }
            if(!nearRamp)return false;
            // Intersect the same piecewise planes as the rendered ramp. A
            // partially visible cel remains until all three probes are hidden.
            constexpr int count=WatchDeckInlays::sections;
            constexpr float step=(ShipRamp.fore-ShipRamp.aft)/count;
            for(int k=0;k<count;++k){
                const float z=ShipRamp.aft+step*k;
                const float base=shipDeckHeight(ShipDeck::Ramp,z);
                const float grade=(shipDeckHeight(ShipDeck::Ramp,z+step)-base)/step;
                const float a=cameraEye.y-base-(cameraEye.z-z)*grade;
                const float b=point.y-base-(point.z-z)*grade;
                if(a*b>=0.f)continue;
                const V hit=mix(cameraEye,point,a/(a-b));
                if(hit.z>=z&&hit.z<=z+step&&hit.x>ShipRamp.west+.04f&&hit.x<ShipRamp.east-.04f)return true;
            }
            return false;
        };
        return behindSlab(.06f)&&behindSlab(rise*.5f)&&behindSlab(rise);
    }
    bool groundOccludes(V anchor,float objectHeight) const{
        const float distance=horizontal(cameraEye,anchor);
        if(!scenicView||distance<22.f)return false;
        const V crest=anchor+V{0,objectHeight*.88f,0};
        const int count=std::clamp(int(distance/6.f),6,18);
        for(int i=1;i<count;i++){
            const V at=mix(cameraEye,crest,float(i)/count);
            if(groundAt(cameraChapter,at.x,at.z)>at.y+.3f)return true;
        }
        return false;
    }
    void transform(const D2D1_MATRIX_3X2_F& m){overlay->SetTransform(m);}
    void resetTransform(){transform(D2D1::Matrix3x2F::Identity());}
    // Retain the intact full-length cel. Cache a second, waist-up channel
    // image with premultiplied edges and a soft dissolve below the clasp.
    void drawLinChannel(float centreX,float topY,float rise,float visibility,
                        int scene107,float age107,float clock107,float second107){
        auto& originalLin=loadPicture(Picture::LinPearl);
        const UINT cropRows=static_cast<UINT>(static_cast<float>(originalLin.height)*.531f);
        const bool standing107=scene107==6;
        if(!standing107&&!linChannelBitmap){
            const UINT pitchBytes=originalLin.width*4u;
            std::vector<BYTE> portraitPixels(size_t(pitchBytes)*cropRows);
            for(UINT rowNo=0;rowNo<cropRows;++rowNo){
                const float rowPart=static_cast<float>(rowNo)/static_cast<float>(cropRows);
                const float falloff=1.f-smooth(std::clamp((rowPart-.755f)/.243f,0.f,1.f));
                const size_t lineStart=size_t(rowNo)*pitchBytes;
                for(UINT ch=0;ch<pitchBytes;++ch){
                    portraitPixels[lineStart+ch]=static_cast<BYTE>(std::lround(float(originalLin.pixels[lineStart+ch])*falloff));
                }
            }
            const auto propertiesLin=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
            must(overlay->CreateBitmap(D2D1::SizeU(originalLin.width,cropRows),portraitPixels.data(),
                 pitchBytes,&propertiesLin,&linChannelBitmap),"Upload channel portrait");
        }
        // Draw the original cel about its clasp, not a floating rectangle.
        // Share both edges exactly at the choker and the waist. The head is
        // rigid; breathing runs out at the belt, leaving both heels fixed.
        const float width107=static_cast<float>(originalLin.width);
        const float height107=static_cast<float>(standing107?originalLin.height:cropRows);
        const float unit107=rise/height107;
        const float left107=centreX-.5f*width107*unit107;
        ID2D1Bitmap* cel107=standing107?prepare(originalLin,worldArtChapter):linChannelBitmap.Get();
        const auto motion107=[](float at107,float in107,float stay107,float out107){
            return smooth(std::clamp(at107/in107,0.f,1.f))*
                (1.f-smooth(std::clamp((at107-in107-stay107)/out107,0.f,1.f)));
        };
        const bool sending107=scene107==2,waiting107=scene107==3,answered107=scene107==4;
        const float count107=sending107?motion107(age107-.065f,.085f,.04f,.21f)+
            1.3f*motion107(age107-second107-.045f,.17f,.08f,.44f):0.f;
        const float listen107=waiting107?motion107(age107-.047f,.32f,.62f,.76f):0.f;
        const float ease107=answered107?motion107(age107-.125f,.36f,.22f,.74f):0.f;
        const float promise107=standing107?motion107(age107-.43f,.34f,.13f,.57f):0.f;
        const float inhale107=std::sin(clock107*1.49f+.17f*std::sin(clock107*.83f));
        const float beat107=4.8f*count107-4.3f*listen107+7.5f*ease107+11.f*promise107;
        const float shift107=3.1f*std::sin(clock107*1.07f)-10.8f*listen107+4.2f*ease107-4.4f*promise107;
        const float lift107=beat107-4.3f*inhale107;
        D2D1_MATRIX_3X2_F was107{};overlay->GetTransform(&was107);
        const auto pose107=[&](float upper107,float lower107,float dx107,float dy107,float endX107,float endY107){
            const float skew107=(endX107-dx107)/(lower107-upper107);
            const float grow107=(endY107-dy107)/(lower107-upper107);
            transform(D2D1::Matrix3x2F(unit107,0.f,skew107*unit107,(1.f+grow107)*unit107,
                left107+(dx107-upper107*skew107)*unit107,topY+(dy107-upper107*grow107)*unit107));
            const auto crop107=D2D1::RectF(0.f,upper107,width107,lower107);
            overlay->DrawBitmap(cel107,crop107,visibility,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,&crop107);
        };
        // Layout below is hand keyed to the original 941 x 1672 Pearl cel.
        // A later replacement portrait must not inherit these facial marks.
        if(originalLin.width!=941u||originalLin.height!=1672u){
            overlay->DrawBitmap(cel107,D2D1::RectF(left107,topY,left107+width107*unit107,topY+rise),
                visibility,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            return;
        }
        pose107(645.f,height107,0.f,0.f,0.f,0.f);
        pose107(294.f,645.f,shift107,lift107,0.f,0.f);
        const float shine107=.82f*count107+.62f*listen107+.93f*ease107+promise107;
        if(shine107>.03f){
            const V glint107=standing107?rgb(255,224,155):rgb(168,247,251);
            ellipse(467.f,366.f,16.f,17.f,glint107,.19f*shine107*visibility);
            line(459.f,366.f,475.f,366.f,glint107,.79f*shine107*visibility,2.1f);
            line(467.f,354.f,467.f,378.f,glint107,.72f*shine107*visibility,1.65f);
        }
        pose107(0.f,294.f,shift107,lift107,shift107,lift107);
        // Separate held cels for a glance, a slow blink and a relieved
        // smile. No speech audio is invented; the two taps drive the beat.
        const float cycle107=std::fmod(std::max(0.f,age107),8.87f);
        const float casual107=std::max(motion107(cycle107-2.94f,.061f,.04f,.101f),
                                        motion107(cycle107-6.392f,.062f,.065f,.114f));
        const float smile107=answered107?motion107(age107-.21f,.21f,.45f,.51f):0.f;
        const float blink107=std::max(casual107,answered107?motion107(age107-.265f,.094f,.252f,.18f):
            standing107?motion107(age107-.636f,.083f,.075f,.15f):0.f);
        const V lash107=rgb(47,33,39),warm107=rgb(239,206,192),skin107=rgb(244,214,202);
        const auto fill107=[&](const char* outline107,V tone107,float density107=1.f){
            shape(outline107,tone107,tone107,0.f,density107*visibility);
        };
        if(blink107>.12f){
            // Shortened far eyelid follows the three-quarter turn. In the
            // intermediate drawing the original lower iris stays visible.
            if(blink107>.64f){
                fill107("M398 196 Q413 188 429 199 L429 211 Q417 216 406 211 Z",warm107);
                fill107("M454 194 Q475 180 502 189 L495 205 Q471 214 454 204 Z",skin107);
                fill107("M398 199 Q412 209 427 204 Q414 213 403 206 L400 206 L403 204 Z",lash107);
                fill107("M456 201 Q476 204 495 193 L501 192 L494 197 L498 197 Q477 209 456 201 Z",lash107);
                fill107("M409 211 Q417 212 421 210 Q417 214 409 211 Z",rgb(205,147,137));
                fill107("M468 207 Q481 206 488 202 Q483 208 468 207 Z",rgb(205,147,137));
            }else{
                fill107("M398 196 Q413 188 429 199 L429 203 Q410 201 402 204 Z",warm107);
                fill107("M454 194 Q474 180 502 189 L496 196 Q476 193 455 201 Z",skin107);
                fill107("M398 198 Q415 197 428 203 Q415 200 403 205 Z",lash107);
                fill107("M455 201 Q467 190 501 191 L495 194 L499 195 Q473 193 455 201 Z",lash107);
            }
        }
        if(smile107>.05f){
            fill107("M436 248 Q448 254 465 246 Q454 265 440 253 Z",rgb(136,68,66),smile107);
            fill107("M443 254 Q451 251 458 253 Q452 259 443 254 Z",rgb(235,143,130),smile107);
            fill107("M440 250 Q451 253 462 248 Q452 255 440 250 Z",rgb(255,242,224),smile107);
        }
        transform(was107);
    }
    // The retired double-sided sheets encoded direction inside the frame number.
    // Dedicated Pearl atlases reserve cell zero for rest and 1..4 for strides.
    static void linFrame(Picture& key,int& cell){
        if(key==Picture::Cast&&(cell==0||cell==1)){
            key=cell==0?Picture::PearlFront:Picture::PearlBack;cell=0;
        }else if(key==Picture::Extra&&cell>=1&&cell<=3){
            key=cell==3?Picture::PearlFront:Picture::PearlRight;
            cell=cell==3?0:(cell==1?1:3);
        }else if(key==Picture::LinAxis){
            key=cell==1?Picture::PearlBack:Picture::PearlFront;cell=0;
        }else if(key==Picture::LinOblique){
            constexpr Picture angles[]={Picture::PearlFrontRight,Picture::PearlBackRight,
                Picture::PearlBackLeft,Picture::PearlFrontLeft};
            key=angles[std::clamp(cell,0,3)];cell=0;
        }else{
            const Picture alias=canonicalLinArt(key);
            if(alias!=key){
                const bool still=key==Picture::LinProfile||key==Picture::LinOpposite||key==Picture::LinFrontRight;
                key=alias;cell=still?0:1+std::clamp(cell,0,3);
            }
        }
    }
    float bridgeCelRatio115(Picture key115){
        const auto frame115=loadPicture(key115).cells.at(0);
        return (frame115.right-frame115.left)/std::max(1.f,frame115.bottom-frame115.top);
    }
    void plantedCel(Picture key,int cell,float x,float foot,float celRise,
                    bool mirror,float heel,float bend,float dip){
        auto& sheet=loadPicture(key);
        const auto src=sheet.cells.at(cell);
        const float w=celRise*(src.right-src.left)/(src.bottom-src.top);
        const float side=mirror?-1.f:1.f;
        const float vertical=1.f-dip;
        const float horizontal=side*(1.f+dip*.32f);
        // Local y=0 is the planted sole, not the bottom of the atlas.
        // A shear transfers weight through the upper body; the planted
        // line stays horizontal, including while changing facing.
        transform(D2D1::Matrix3x2F(horizontal,0.f,-bend*side,vertical,x,foot));
        const auto rect=D2D1::RectF(-.5f*w,-celRise*(1.f-heel),.5f*w,celRise*heel);
        overlay->DrawBitmap(prepare(sheet,worldArtChapter),rect,1.f,
                            D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,&src);
        resetTransform();
    }
    void sprite(Picture key,int cell,float x,float foot,float spriteHeight,bool mirror=false,float sway=0,float opacity=1){
        linFrame(key,cell);
        auto& sheet=loadPicture(key);
        const auto source=sheet.cells.at(cell);
        float spriteWidth=spriteHeight*(source.right-source.left)/(source.bottom-source.top);
        auto pivot=D2D1::Point2F(x,foot);
        const int linAngle=pearlDirection(key);
        if(linAngle>=0&&cell>=0&&cell<5){
            // The dress train changes the crop centre, but not the planted foot.
            const float axis=float(pearlAxis[linAngle][cell])*float(sheet.width)/1774.f;
            const float bias=(axis-source.left)/(source.right-source.left)-.5f;
            x-=bias*spriteWidth;
            foot+=1.5f*spriteHeight/std::max(1.f,source.bottom-source.top-1.f);
        }
        transform(D2D1::Matrix3x2F::Scale(mirror?-1.f:1.f,1,pivot)*D2D1::Matrix3x2F::Rotation(sway,pivot));
        auto bounds=D2D1::RectF(x-spriteWidth*.5f,foot-spriteHeight,x+spriteWidth*.5f,foot);
        overlay->DrawBitmap(prepare(sheet,worldArtChapter),bounds,opacity,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,&source);
        resetTransform();
    }
    // Archive furniture is a hand-painted three-quarter view. Its plinths are at
    // different depths: sample only each load-bearing foot, not the empty span.
    struct JointPrint121 {
        std::array<float,80> heel{};
        float inset=0.f;
        bool known=false;
    };
    std::array<JointPrint121,4> jointPrints121{};
    void archiveObject121(int cell121,V anchor121,float x121,float y121,float h121,float rise121,bool flip121=false,bool scenic131=false){
        if(h121<=0.f)return;
        auto& atlas121=loadPicture(Picture::ArchiveProps);
        const auto rect121=atlas121.cells.at(cell121);
        const float ch121=std::max(1.f,rect121.bottom-rect121.top);
        const float cw121=std::max(1.f,rect121.right-rect121.left),w121=h121*cw121/ch121;
        if(x121+w121*.92f<0.f||x121-w121*.92f>float(width)||y121+h121*.28f<0.f||y121-h121*1.29f>float(height))return;
        float opacity131=1.f;
        if(archiveDepth131){
            const float range131=horizontal(archiveReader131,anchor121);
            if(scenic131)opacity131=1.f-smooth((range131-13.f)/13.f);
            else opacity131=1.f-.57f*smooth((range131-24.f)/30.f);
            // Flat detail painted after a hardware actor has no depth test.
            // Use the actor's current projected column, not the screen centre.
            float tx131,ty131,bx131,by131;
            if(playerCelDrawn&&project(archiveReader131+V{0,1.86f,0},tx131,ty131)&&
               project(archiveReader131,bx131,by131)){
                const float extent131=std::max(10.f,std::abs(by131-ty131));
                const float dx131=std::abs(.5f*(tx131+bx131)-x121)-w121*.50f;
                const float dy131=std::max(ty131-y121,(y121-h121)-by131);
                const float covered131=(1.f-smooth((dx131-extent131*.16f)/(.18f*extent131)))*
                    (1.f-smooth((dy131+extent131*.06f)/(.17f*extent131)));
                const bool behind131=layerDistance(anchor121)>layerDistance(archiveReader131);
                opacity131*=1.f-covered131*(behind131||scenic131?1.f:.83f);
            }
            if(opacity131<.012f)return;
        }
        auto& print121=jointPrints121.at(cell121);
        const int count121=static_cast<int>(print121.heel.size());
        if(!print121.known&&!atlas121.pixels.empty()){
            print121.heel.fill(-1.f);
            float inset121=1.f;
            const int low121=int(rect121.bottom)-1;
            const float band121=cell121==2?.275f:cell121==1?.123f:cell121==0?.237f:.109f;
            for(int i121=0;i121<count121;++i121){
                const float u121=(float(i121)+.5f)/float(count121);
                // Bench: the two rails have open air between them. Maple: three
                // porcelain shoes carry the bowl; do not stamp the round belly.
                if(cell121==2&&!(u121<.09f||(u121>.12f&&u121<.20f)||
                    (u121>.213f&&u121<.316f)||(u121>.783f&&u121<.904f)))continue;
                if(cell121==1&&!((u121>.327f&&u121<.423f)||(u121>.577f&&u121<.668f)||
                    (u121>.67f&&u121<.737f)))continue;
                const int a121=int(rect121.left+cw121*float(i121)/float(count121));
                const int b121=int(rect121.left+cw121*float(i121+1)/float(count121));
                const int high121=std::max(int(rect121.top),low121-int(ch121*band121));
                bool found121=false;
                for(int v121=low121;v121>=high121&&!found121;--v121)for(int j121=a121;j121<b121;++j121){
                    const size_t slot121=(size_t(v121)*atlas121.width+size_t(j121))*4u+3u;
                    if(slot121>=atlas121.pixels.size()||atlas121.pixels[slot121]<188)continue;
                    const float dist121=float(low121-v121)/ch121;
                    if(cell121==2&&u121>.213f&&u121<.316f&&dist121>.072f)break;
                    if(cell121==1&&u121<.668f&&dist121>.069f)break;
                    print121.heel[i121]=dist121;
                    inset121=std::min(inset121,dist121);
                    found121=true;break;
                }
            }
            print121.inset=inset121<.04f?inset121:0.f;
            print121.known=true;
        }
        const float base121=y121+print121.inset*h121;
        if(print121.known&&h121>=12.f){
            // The reading aisle's port-side light is fixed in the world. Its
            // cast turns on the actual triangle floor when the camera swings.
            V toe121=anchor121+V{.255f,0,.498f}*rise121;
            toe121.y=archiveCastGround(toe121.x,toe121.z);
            float sx121,sy121,dx121=0.f,dy121=0.f;
            if(project(toe121,sx121,sy121)){
                const float factor121=std::min(1.f,.41f*h121/std::max(1.f,std::hypot(sx121-x121,sy121-y121)));
                dx121=(sx121-x121)*factor121;dy121=(sy121-y121)*factor121;
            }
            const float step121=w121/float(count121);
            const float side121=flip121?-1.f:1.f;
            const V ink121=rgb(38,31,55),shade121=rgb(47,38,65);
            const float penumbra121=std::clamp(.014f*h121,1.35f,8.f);
            const int stride121=w121<60.f?4:w121<132.f?2:1;
            for(int i121=0;i121<count121;i121+=stride121){
                float d121=print121.heel[i121];
                for(int q121=i121+1;q121<i121+stride121;++q121)d121=std::max(d121,print121.heel[q121]);
                if(d121<0)continue;
                const float radius121=step121*float(stride121)*.53f;
                const float center121=x121+side121*((float(i121)+.5f*float(stride121))*step121-w121*.5f);
                const float contact121=base121-d121*h121;
                if(h121>72.f){
                    const float throw121=cell121==2?.68f:cell121==1?.84f:.97f;
                    const float penX121=dx121*throw121,penY121=dy121*throw121;
                    const float slope121=std::abs(penY121)/std::max(1.f,std::hypot(penX121,penY121));
                    const float opacity121=(.018f+.064f*slope121)*opacity131;
                    line(center121,contact121,center121+penX121,contact121+penY121,shade121,opacity121,
                        std::max(1.f,radius121*2.4f));
                    line(center121,contact121,center121+penX121*.53f,contact121+penY121*.53f,
                        shade121,opacity121*1.27f,std::max(1.f,radius121*2.18f));
                }
                line(center121-radius121,contact121,center121+radius121,contact121,ink121,.26f*opacity131,penumbra121*1.94f);
                line(center121-radius121,contact121,center121+radius121,contact121,ink121,.62f*opacity131,penumbra121*.75f);
            }
        }
        sprite(Picture::ArchiveProps,cell121,x121,base121,h121,flip121,0.f,opacity131);
    }
    bool uprightSprite(Picture key,V foot,float halfWidth,float rise,float opacity){
        float lx,ly,rx,ry,cx,cy,tx,ty;
        if(!project(foot-V{halfWidth,0,0},lx,ly)||!project(foot+V{halfWidth,0,0},rx,ry)||
            !project(foot,cx,cy)||!project(foot+V{0,rise,0},tx,ty))return false;
        auto& sheet=loadPicture(key);
        const float riseX=cx-tx,riseY=cy-ty;
        transform(D2D1::Matrix3x2F(rx-lx,ry-ly,riseX,riseY,lx-riseX,ly-riseY));
        overlay->DrawBitmap(prepare(sheet,worldArtChapter),D2D1::RectF(0,0,1,1),opacity,
            D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,&sheet.cells.front());
        resetTransform();
        return true;
    }
    // The landscape and the two actors have separate camera planes. Sample the
    // unobstructed span of the original harbour, before the old cast starts.
    void pearlVista(Picture vistaKey,bool seaward,float zoom,float slide,float lift,float opacity=1.f){
        // The former cover has the hero painted into the middle of the frame.
        // Use the salt water panorama for the loading cover and portrait backing.
        const bool harbour=vistaKey==Picture::TideEnding;
        auto& sky=loadPicture(harbour?Picture::TideEnding:Picture::Ending);
        const float wv=float(width),hv=float(height);
        const float sw=float(sky.width),sh=float(sky.height);
        const float edge=harbour?.663f:.716f;
        const float right=edge*sw;
        const float distance=std::max(1.f,zoom);
        const float unitScale=std::max(wv/right,hv/sh)*distance;
        const float extentX=wv/unitScale,extentY=hv/unitScale;
        const float marginX=std::max(0.f,right-extentX);
        const float marginY=std::max(0.f,sh-extentY);
        const float skyX=std::clamp(marginX*(harbour?.94f:.76f)-slide/unitScale,0.f,marginX);
        const float skyY=std::clamp(marginY*(harbour?.08f:.51f)-lift/unitScale,0.f,marginY);
        const auto landscape=D2D1::RectF(skyX,skyY,skyX+extentX,skyY+extentY);
        overlay->DrawBitmap(prepare(sky),D2D1::RectF(0,0,wv,hv),opacity,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,&landscape);
        const float move=slide*.38f;
        const float portraitScale=std::min(hv,wv*.80f)*(1.f+(distance-1.f)*.26f);
        const auto layer=[&](Picture art,float centre,float top,float size){
            auto& figure=loadPicture(art);
            const auto src=figure.cells.front();
            const float rise=portraitScale*size;
            const float span=rise*(src.right-src.left)/(src.bottom-src.top);
            const float cx=wv*centre+move;
            // Keep both figures rooted to the bottom even on narrow windows.
            const float y=std::max(hv*top+lift*.45f,hv-rise);
            overlay->DrawBitmap(prepare(figure,seaward?2:0),D2D1::RectF(cx-span*.5f,y,cx+span*.5f,y+rise),
                opacity,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,&src);
        };
        if(seaward){
            layer(Picture::HomewardRest,.596f,.27f,1.24f);
            layer(Picture::PearlBackLeft,.776f,.348f,1.16f);
        }else{
            layer(Picture::HeroFrontRest,.586f,.087f,1.64f);
            layer(Picture::LinPearl,.777f,.198f,1.55f);
        }
    }
    void painting(Picture key,float zoom=1,float slide=0,float lift=0,float opacity=1){
        if(key==Picture::Cover||key==Picture::Ending||key==Picture::TideEnding){
            pearlVista(key,key!=Picture::Cover,zoom,slide,lift,opacity);
            return;
        }
        auto& art=loadPicture(key);
        float s=std::max(float(width)/art.width,float(height)/art.height)*zoom;
        float w=art.width*s,h=art.height*s;
        float x=(width-w)*.5f+slide,y=(height-h)*.5f+lift;
        overlay->DrawBitmap(prepare(art),D2D1::RectF(x,y,x+w,y+h),opacity,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    }
    // The existing painted bridge still carries the actors and the steps.
    // Only the interior of two known outer panes samples a second time.
    // The masks stop short of the painted mullions, portraits and blade.
    void bridgeWindowDepth145(float t,float zoom,float slide,float lift,bool detailed){
        auto& plate=loadPicture(Picture::Bridge);
        if(plate.width!=1672u||plate.height!=941u)return;
        if(!bridgePaneBrush145){
            const auto opts=D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_CLAMP,D2D1_EXTEND_MODE_CLAMP,
                D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            if(FAILED(overlay->CreateBitmapBrush(prepare(plate),&opts,nullptr,bridgePaneBrush145.GetAddressOf())))return;
        }
        const float scale=std::max(float(width)/1672.f,float(height)/941.f)*zoom;
        const float left=.5f*(float(width)-1672.f*scale)+slide;
        const float top=.5f*(float(height)-941.f*scale)+lift;
        D2D1_MATRIX_3X2_F old{};overlay->GetTransform(&old);
        transform(D2D1::Matrix3x2F(scale,0,0,scale,left,top));
        constexpr const char* port145="M 154 103 L 249 149 L 220 210 L 122 177 Z";
        constexpr const char* center145="M 686 435 L 751 461 L 733 506 L 672 493 Z";
        const float advance=smooth(t/5.7f),pass=smooth((t-1.27f)/2.42f);
        const float pulse=smooth((t-2.32f)/.35f)*(1.f-smooth((t-2.67f)/.84f));
        const float finish=smooth((t-3.13f)/1.22f);
        const auto outside=[&](const char* mask,float dx,float dy,float opacity){
            bridgePaneBrush145->SetOpacity(opacity);
            bridgePaneBrush145->SetTransform(D2D1::Matrix3x2F::Translation(dx,dy));
            overlay->FillGeometry(cached(mask),bridgePaneBrush145.Get());
        };
        // Negative deck drift is distinct from the outward motion in the panes.
        // A one-pixel offset can't produce a fast flicker in reduced effects.
        const float drift=detailed?1.f:.34f;
        outside(port145,(-3.f+10.f*advance)*drift,(1.1f-2.6f*pass)*drift,.66f);
        outside(center145,(-2.2f+7.6f*advance)*drift,(.8f-1.9f*pass)*drift,.62f);
        const V glaze=rgb(128,199,240),ember=rgb(255,173,100),warm=rgb(255,207,143);
        // Far pane edges, then existing console housings and stair lips.
        // Keep the light off the people, all captions and the order cassette.
        line(153,105,248,150,glaze,.13f+.15f*pass,1.45f);
        line(685,436,750,462,glaze,.11f+.18f*pass,1.35f);
        line(673,493,732,506,glaze,.12f+.14f*finish,1.25f);
        line(670,517,748,533,ember,.12f+.51f*pulse,2.1f);
        line(752,534,779,540,warm,.14f+.30f*pulse,1.4f);
        line(911,553,941,556,ember,.12f+.22f*finish,1.6f);
        line(1140,708,1220,698,warm,.11f+.19f*finish,1.6f);
        line(1434,693,1487,686,warm,.10f+.22f*finish,1.65f);
        transform(old);
    }
    // Use the original 1672 x 941 hospital illustration and its actual
    // zoom transform. The vehicle beacon, ward windows and quay reflections
    // remain attached to their painted sources even on a cropped display.
    void northHarbor109(float at109,float zoom109,float slide109,float lift109,bool detailed109){
        auto& plate109=loadPicture(Picture::RescueArrival);
        if(plate109.width!=1672u||plate109.height!=941u)return;
        const float scale109=std::max(float(width)/1672.f,float(height)/941.f)*zoom109;
        const float left109=.5f*(float(width)-1672.f*scale109)+slide109;
        const float top109=.5f*(float(height)-941.f*scale109)+lift109;
        transform(D2D1::Matrix3x2F(scale109,0.f,0.f,scale109,left109,top109));
        // From the giver to the receiver. The blanket and both sets of
        // fingers translate as one. Only the near sleeves take up the slack.
        const float pass109=15.5f*smooth(sat((at109-3.96f)/1.87f))-
                           2.3f*smooth(sat((at109-5.83f)/.49f));
        if(pass109>.08f){
            auto* plateImage109=prepare(plate109);
            const auto band109=[&](float upper109,float lower109,float dx109){
                if(dx109<.035f)return;
                const auto slab109=[&](float ax109,float bx109,float a109,float b109){
                    const auto src109=D2D1::RectF(ax109,upper109,bx109,lower109);
                    const auto dst109=D2D1::RectF(a109,upper109,b109,lower109);
                    overlay->DrawBitmap(plateImage109,dst109,1.f,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,&src109);
                };
                slab109(763.f,860.f,763.f,860.f+dx109);
                slab109(860.f,1064.f,860.f+dx109,1064.f+dx109);
                slab109(1064.f,1178.f,1064.f+dx109,1178.f);
            };
            // Blend into the old folds in the jacket and the empty metal
            // above the stretcher; the face and wheels must not move.
            for(int i109=0;i109<14;i109++){
                const float part109=float(i109);
                const float dx109=pass109*smooth((part109+.5f)/14.f);
                band109(384.f+2.f*part109,386.f+2.f*part109,dx109);
                band109(524.f-part109,525.f-part109,dx109);
            }
            band109(412.f,511.f,pass109);
        }
        const V warm109=rgb(255,210,131),cool109=rgb(125,238,250);
        const float roof109=1.f-smooth(sat((at109-.57f)/2.37f));
        ellipse(952.f,111.f,46.f,23.f,warm109,.16f*roof109);
        ellipse(952.f,110.f,12.f,10.f,rgb(255,244,197),.68f*roof109);
        // Light passes from the vehicle to the occupied rooms, then the
        // door. Keep reflections soft, without full-screen flashes.
        for(int room109=0;room109<3;room109++){
            const float x109=room109==0?750.f:room109==1?631.f:181.f;
            const float y109=room109==0?63.f:room109==1?49.f:203.f;
            const float v109=smooth(sat((at109-(1.34f+float(room109)*(60.f/85.f)+(room109==2?.25f:0.f)))/.54f));
            ellipse(x109,y109,56.f,69.f,warm109,.11f*v109);
            ellipse(x109,y109,29.f,39.f,rgb(255,234,178),.18f*v109);
        }
        const float nod109=smooth(sat((at109-8.61f)/.67f));
        ellipse(437.f,235.f,38.f,46.f,cool109,.23f*nod109);
        ellipse(437.f,235.f,11.f,15.f,rgb(221,254,255),.64f*nod109);
        if(detailed109)for(int glint109=0;glint109<27;glint109++){
            const float j109=float(glint109),phase109=at109*1.74f+j109*3.2f;
            const float x109=1524.f+30.f*std::sin(phase109*.72f)+5.f*std::sin(j109*2.9f);
            const float y109=646.f+2.4f*j109+.84f*std::sin(phase109);
            const float width109=12.f+9.f*std::sin(phase109+.3f);
            line(x109-width109,y109,x109+width109,y109,glint109%3?warm109:cool109,
                .12f+.11f*std::sin(j109+at109*2.83f),1.55f);
        }
        resetTransform();
    }
    UINT saltRows91(bool strait) const{return saltRaster91[strait?1:0].complete;}
    // At most one row between ordinary frames. Never ask for harbor
    // pixels until that part of the campaign can display its chart.
    bool prepareSaltStep91(bool harborAvailable){
        for(UINT sheet=0;sheet<(harborAvailable?2u:1u);++sheet){
            auto& reliefRows91=saltRaster91[sheet];
            if(reliefRows91.complete<SaltRaster91::rows){
                reliefRows91.advance(sheet!=0u,1u);
                return false;
            }
        }
        return true;
    }
    // Copy only when the actual pixels differ. A device reset invalidates the
    // texture, irrespective of whether the CPU copy still happens to match.
    bool paintNearby98(const std::array<V,36*36>& grid98,float x,float y,float side,bool resampled114=true){
        if(nearby98&&!resampled114){
            overlay->DrawBitmap(nearby98.Get(),D2D1::RectF(x,y,x+side,y+side),
                1.f,D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
            ++nearbyDraws98;
            return true;
        }
        std::array<BYTE,36*36*4> pixels98{};
        const auto byte98=[](float f){return static_cast<BYTE>(std::lround(255.f*sat(f)));};
        for(size_t i=0;i<grid98.size();++i){
            const auto& c=grid98[i];
            pixels98[i*4+0]=byte98(c.z);pixels98[i*4+1]=byte98(c.y);
            pixels98[i*4+2]=byte98(c.x);pixels98[i*4+3]=255;
        }
        if(!nearby98||pixels98!=nearbyPixels98){
            HRESULT made98=S_OK;
            if(!nearby98){
                const auto props98=D2D1::BitmapProperties(
                    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
                made98=overlay->CreateBitmap(D2D1::SizeU(36,36),pixels98.data(),36*4,&props98,&nearby98);
            }else made98=nearby98->CopyFromMemory(nullptr,pixels98.data(),36*4);
            if(FAILED(made98)||!nearby98){nearby98.Reset();++nearbyFallbacks98;return false;}
            nearbyPixels98=pixels98;++nearbyUploads98;
        }
        overlay->DrawBitmap(nearby98.Get(),D2D1::RectF(x,y,x+side,y+side),
            1.f,D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
        ++nearbyDraws98;
        return true;
    }
    template<class Segments>
    bool prepareContours106(const Segments& segments106,bool linked106){
        const size_t which106=linked106?1u:0u;
        auto& route106=contours106[which106];
        if(route106[0]&&route106[1])return true;
        if(!d2d||deferContours106[which106])return false;
        const float bottom106=linked106?std::min(-56.f,GangwayHatchZ):-56.f;
        const auto chart106=[&](V at106){
            return D2D1::Point2F((at106.x+106.f)*(473.f/212.f),(135.f-at106.z)*(413.f/(135.f-bottom106)));
        };
        for(size_t pen106=0;pen106<2;++pen106){
            if(route106[pen106])continue;
            ComPtr<ID2D1PathGeometry> path106;
            ComPtr<ID2D1GeometrySink> sink106;
            if(FAILED(d2d->CreatePathGeometry(&path106))||FAILED(path106->Open(&sink106))){
                deferContours106[which106]=true;return false;
            }
            for(const auto& item106:segments106){
                if(item106.index!=(pen106!=0u))continue;
                sink106->BeginFigure(chart106(item106.from),D2D1_FIGURE_BEGIN_HOLLOW);
                sink106->AddLine(chart106(item106.to));
                sink106->EndFigure(D2D1_FIGURE_END_OPEN);
            }
            if(FAILED(sink106->Close())){deferContours106[which106]=true;return false;}
            route106[pen106]=std::move(path106);
        }
        return true;
    }
    bool paintContours106(bool linked106,float x106,float y106,float scale106,V tone106){
        const auto& lines106=contours106[linked106?1:0];
        if(!lines106[0]||!lines106[1]||scale106<=0.f)return false;
        D2D1_MATRIX_3X2_F old106{};
        overlay->GetTransform(&old106);
        transform(D2D1::Matrix3x2F(scale106,0.f,0.f,scale106,x106,y106));
        for(size_t part106=0;part106<2;++part106){
            brush->SetColor(D2D1::ColorF(tone106.x,tone106.y,tone106.z,part106?.55f:.31f));
            overlay->DrawGeometry(lines106[part106].Get(),brush.Get(),part106?1.27f:.78f);
        }
        transform(old106);return true;
    }
    void prefetchSaltRelief98(){
        if(reliefDeferred98||saltRelief[0]||saltRows91(false)!=SaltRaster91::rows||!overlay)return;
        // The first regional chart press can now skip its first texture upload.
        // Never sample terrain again here and never bypass a failed visible load.
        constexpr UINT w98=SaltRaster91::columns,h98=SaltRaster91::rows;
        const auto format98=D2D1::BitmapProperties(
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
        ComPtr<ID2D1Bitmap> ready98;
        if(SUCCEEDED(overlay->CreateBitmap(D2D1::SizeU(w98,h98),saltRaster91[0].pixels.data(),
                                    w98*4,&format98,&ready98))&&ready98){
            saltRelief[0]=std::move(ready98);reliefPrepared98=true;
        }else reliefDeferred98=true;
    }
    void writeMapCosts98(const std::filesystem::path& folder) const{
        std::ofstream mapStats98(folder/L"nearby98.csv");
        mapStats98.exceptions(std::ios::badbit|std::ios::failbit);
        mapStats98<<"draws,uploads,fallbacks,region_prewarmed,heading_draws,heading_layouts\n"<<nearbyDraws98<<','
            <<nearbyUploads98<<','<<nearbyFallbacks98<<','<<reliefPrepared98<<','<<crownUses100<<','<<crownBuilds100<<'\n';
    }
    void paintSaltRelief(float x,float y,float w,float h,bool strait=false){
        constexpr UINT columns=SaltRaster91::columns,rows=SaltRaster91::rows;
        auto& relief=saltRelief[strait?1:0];
        if(!relief){
            // Direct load or an immediate Tab must paint a complete chart.
            // Finish only the requested sheet and reuse every completed row.
            auto& reliefRows91=saltRaster91[strait?1:0];
            reliefRows91.advance(strait,rows);
            const auto& pixels=reliefRows91.pixels;
            const auto format=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
            must(overlay->CreateBitmap(D2D1::SizeU(columns,rows),pixels.data(),columns*4,&format,&relief),"Salt relief bitmap");
        }
        overlay->DrawBitmap(relief.Get(),D2D1::RectF(x,y,x+w,y+h),1.f,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    }
    void thumbnail(Picture key,float x,float y,float w,float h,float opacity=1){
        auto& art=loadPicture(key);
        const float sourceWidth=std::min(float(art.width),art.height*w/h);
        const float sourceHeight=std::min(float(art.height),art.width*h/w);
        const float left=(art.width-sourceWidth)*.5f,top=(art.height-sourceHeight)*.47f;
        const auto crop=D2D1::RectF(left,top,left+sourceWidth,top+sourceHeight);
        overlay->DrawBitmap(prepare(art),D2D1::RectF(x,y,x+w,y+h),opacity,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,&crop);
    }
    void ellipse(float x,float y,float rx,float ry,V color,float opacity=1,bool filled=true){
        brush->SetColor(D2D1::ColorF(color.x,color.y,color.z,opacity));
        const auto shape=D2D1::Ellipse(D2D1::Point2F(x,y),rx,ry);
        if(filled)overlay->FillEllipse(shape,brush.Get());
        else overlay->DrawEllipse(shape,brush.Get(),2.2f);
    }
    ID2D1PathGeometry* cached(const char* string){
        if(auto entry=curves.find(string);entry!=curves.end())return entry->second.Get();
        ComPtr<ID2D1PathGeometry> data;ComPtr<ID2D1GeometrySink> ink;
        must(d2d->CreatePathGeometry(&data),"Illustration path");must(data->Open(&ink),"Illustration curve");
        const char* p=string;
        auto spaces=[&](){while(*p==' '||*p==','||*p=='\n')p++;};
        auto number=[&](){spaces();char* end=nullptr;float n=std::strtof(p,&end);if(end==p)throw std::runtime_error("Invalid illustration path");p=end;return n;};
        auto vec=[&](){float a=number(),b=number();return D2D1::Point2F(a,b);};
        bool open=false;
        spaces();
        while(*p){
            char command=*p++;
            if(command=='M'){
                if(open)ink->EndFigure(D2D1_FIGURE_END_OPEN);
                ink->BeginFigure(vec(),D2D1_FIGURE_BEGIN_FILLED);open=true;
            }else if(command=='L')ink->AddLine(vec());
            else if(command=='C'){auto a=vec(),b=vec(),c=vec();ink->AddBezier(D2D1::BezierSegment(a,b,c));}
            else if(command=='Q'){auto a=vec(),b=vec();D2D1_QUADRATIC_BEZIER_SEGMENT seg{a,b};ink->AddQuadraticBezier(seg);}
            else if(command=='Z'){ink->EndFigure(D2D1_FIGURE_END_CLOSED);open=false;}
            else throw std::runtime_error("Unknown illustration curve");
            spaces();
        }
        if(open)ink->EndFigure(D2D1_FIGURE_END_OPEN);
        must(ink->Close(),"Finish illustration curve");
        return curves.emplace(string,data).first->second.Get();
    }
    void shape(const char* path,V fill,V stroke,float border=1.55f,float opacity=1){
        auto geometry=cached(path);
        if(fill.x>=0){
            brush->SetColor(D2D1::ColorF(fill.x,fill.y,fill.z,opacity));overlay->FillGeometry(geometry,brush.Get());
        }
        if(border>0){
            brush->SetColor(D2D1::ColorF(stroke.x,stroke.y,stroke.z,opacity));overlay->DrawGeometry(geometry,brush.Get(),border);
        }
    }
    void beginUI(){worldArtChapter=0;overlay->BeginDraw();overlay->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);overlay->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);}
    void endUI(){HRESULT hr=overlay->EndDraw();if(hr==D2DERR_RECREATE_TARGET){resetPictures();brush.Reset();overlay.Reset();makeOverlay();}else must(hr,"Draw UI");}
    void beginWindowTiming(){
        if(!swap||!hardware)throw std::runtime_error("Voyage window profiling requires a hardware swap chain");
        const D3D11_QUERY_DESC desc{D3D11_QUERY_TIMESTAMP_DISJOINT,0};
        must(device->CreateQuery(&desc,&gpuTimingRange),"Create voyage GPU timing range");
        gpuTimingPairs.reserve(600);
        gpuTimingPresents=0;
        context->Begin(gpuTimingRange.Get());
    }
    void beginWindowTimingFrame(){
        if(gpuTimingPresents!=gpuTimingPairs.size())throw std::runtime_error("The previous voyage frame did not present");
        const D3D11_QUERY_DESC desc{D3D11_QUERY_TIMESTAMP,0};
        auto& pair=gpuTimingPairs.emplace_back();
        must(device->CreateQuery(&desc,&pair.begin),"Create voyage frame start timestamp");
        must(device->CreateQuery(&desc,&pair.end),"Create voyage frame end timestamp");
        context->End(pair.begin.Get());
    }
    std::vector<double> finishWindowTiming(){
        if(gpuTimingPresents!=gpuTimingPairs.size())throw std::runtime_error("The last voyage frame did not present");
        context->End(gpuTimingRange.Get());
        context->Flush();
        const ULONGLONG deadline=GetTickCount64()+8000;
        const auto read=[&](ID3D11Query* query,void* data,UINT bytes){
            HRESULT hr;
            while((hr=context->GetData(query,data,bytes,D3D11_ASYNC_GETDATA_DONOTFLUSH))==S_FALSE){
                if(GetTickCount64()>=deadline)throw std::runtime_error("Voyage GPU timestamp read timed out");
                Sleep(1);
            }
            must(hr,"Read voyage GPU timestamp");
        };
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT range{};
        read(gpuTimingRange.Get(),&range,sizeof(range));
        if(range.Disjoint||!range.Frequency)throw std::runtime_error("The voyage GPU clock did not remain continuous");
        std::vector<double> result;
        result.reserve(gpuTimingPairs.size());
        for(const auto& marker:gpuTimingPairs){
            UINT64 first=0,last=0;
            read(marker.begin.Get(),&first,sizeof(first));
            read(marker.end.Get(),&last,sizeof(last));
            if(last<first)throw std::runtime_error("Nonmonotonic voyage GPU timestamp");
            result.push_back(1000.0*double(last-first)/double(range.Frequency));
        }
        gpuTimingPairs.clear();
        gpuTimingRange.Reset();
        return result;
    }
    void present(){
        if(!swap)return;
        if(gpuTimingRange&&gpuTimingPresents<gpuTimingPairs.size())
            context->End(gpuTimingPairs[gpuTimingPresents++].end.Get());
        const auto begin=gpuTimingRange?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
        const auto traceBegin=windowPlayTraceV99?WindowPlayTraceV99::qpc():0;
        const HRESULT hr=swap->Present(1,0);
        if(windowPlayTraceV99)windowPlayTraceV99->presented(hr,traceBegin,WindowPlayTraceV99::qpc());
        if(gpuTimingRange)lastPresentBlockMs=std::chrono::duration<double,std::milli>(
            std::chrono::steady_clock::now()-begin).count();
        if(gpuTimingRange&&hr==DXGI_STATUS_OCCLUDED)
            throw std::runtime_error("The voyage profiling window was occluded");
        must(hr,"Present");
    }
    void sync(){
        D3D11_QUERY_DESC desc{D3D11_QUERY_EVENT,0};ComPtr<ID3D11Query> q;
        must(device->CreateQuery(&desc,&q),"Render timing");
        context->End(q.Get());context->Flush();
        while(context->GetData(q.Get(),nullptr,0,0)==S_FALSE)Sleep(0);
    }
    void panel(float x,float y,float w,float h,V color,float alpha=1){
        brush->SetColor(D2D1::ColorF(color.x,color.y,color.z,alpha));overlay->FillRectangle(D2D1::RectF(x,y,x+w,y+h),brush.Get());
    }
    void card(float x,float y,float w,float h,float radius,V color,float alpha,V edge,float edgeAlpha=.72f){
        auto rect=D2D1::RoundedRect(D2D1::RectF(x,y,x+w,y+h),radius,radius);
        brush->SetColor(D2D1::ColorF(color.x,color.y,color.z,alpha));overlay->FillRoundedRectangle(rect,brush.Get());
        brush->SetColor(D2D1::ColorF(edge.x,edge.y,edge.z,edgeAlpha));overlay->DrawRoundedRectangle(rect,brush.Get(),1);
    }
    void pill(float x,float y,float w,float h,V start,V finish){
        if(w<=.01f)return;
        const D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(start.x,start.y,start.z)},{1,D2D1::ColorF(finish.x,finish.y,finish.z)}};
        ComPtr<ID2D1GradientStopCollection> list;ComPtr<ID2D1LinearGradientBrush> hue;
        if(FAILED(overlay->CreateGradientStopCollection(stops,2,&list)))return;
        auto p=D2D1::LinearGradientBrushProperties(D2D1::Point2F(x,y),D2D1::Point2F(x+w,y+h*.63f));
        if(SUCCEEDED(overlay->CreateLinearGradientBrush(p,list.Get(),&hue)))
            overlay->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x,y,x+w,y+h),std::min(h*.5f,w*.5f),h*.5f),hue.Get());
    }
    void fade(float x,float y,float w,float h,V color,float a,float b,bool horizontal){
        if(w<=0.f||h<=0.f)return;
        const std::array<float,5> colors{color.x,color.y,color.z,a,b};
        const auto start=D2D1::Point2F(x,y),end=D2D1::Point2F(horizontal?x+w:x,horizontal?y:y+h);
        for(auto& slot:fades){
            if(!slot.stroke||slot.stops!=colors)continue;
            slot.stroke->SetStartPoint(start);slot.stroke->SetEndPoint(end);
            overlay->FillRectangle(D2D1::RectF(x,y,x+w,y+h),slot.stroke.Get());
            return;
        }
        const D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(color.x,color.y,color.z,a)},
            {1,D2D1::ColorF(color.x,color.y,color.z,b)}};
        ComPtr<ID2D1GradientStopCollection> list;
        if(FAILED(overlay->CreateGradientStopCollection(stops,2,&list)))return;
        ComPtr<ID2D1LinearGradientBrush> replacement;
        if(FAILED(overlay->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(start,end),list.Get(),&replacement)))return;
        auto& targetSlot=fades[fadeCursor];
        fadeCursor=(fadeCursor+1u)%fades.size();
        targetSlot.stroke=std::move(replacement);targetSlot.stops=colors;
        overlay->FillRectangle(D2D1::RectF(x,y,x+w,y+h),targetSlot.stroke.Get());
    }
    // Preserve the renderer's Chinese punctuation and font fallback rules.
    // Line boundaries are UTF-16 offsets reported by DirectWrite itself.
    std::vector<std::wstring> dialogueLines(std::wstring_view value,float span,float fontSize,bool bold112=false){
        std::vector<std::wstring> result;
        if(!value.empty()){
            ComPtr<IDWriteTextLayout> readingLayout;
            must(textFactory->CreateTextLayout(value.data(),static_cast<UINT32>(value.size()),
                font(fontSize,bold112),std::max(1.f,span),65535.f,&readingLayout),"Dialogue layout");
            DWRITE_TEXT_METRICS metrics{};
            must(readingLayout->GetMetrics(&metrics),"Dialogue metrics");
            std::vector<DWRITE_LINE_METRICS> rows(metrics.lineCount);
            UINT32 used=0;
            if(!rows.empty())must(readingLayout->GetLineMetrics(rows.data(),metrics.lineCount,&used),"Dialogue wrapping");
            size_t cursor=0;
            for(UINT32 j=0;j<used;++j){
                const auto& row=rows[j];
                result.emplace_back(value.substr(cursor,row.length-row.newlineLength));
                cursor+=row.length;
            }
        }
        if(result.empty())result.emplace_back();
        return result;
    }
    struct ChartView114{
        std::array<float,6> view114;
        std::array<int,8> passage114;
        bool operator==(const ChartView114&) const=default;
    };
    struct DeckGraph114{
        ChartView114 stamp114{};
        ComPtr<ID2D1Factory> owner114;
        ComPtr<ID2D1PathGeometry> deck114,lane114;
        int back114=0,fore114=0;
    } deckGraph114;
    void publishDeckGraph114(DeckGraph114&& graph114){
        graph114.owner114=d2d;
        deckGraph114=std::move(graph114);
    }
    bool chartAvailable114(const ChartView114& view114)const{
        return deckGraph114.owner114&&deckGraph114.owner114.Get()==d2d.Get()&&deckGraph114.stamp114==view114;
    }
    ComPtr<ID2D1PathGeometry> prepareChart114(const std::vector<std::array<D2D1_POINT_2F,4>>& faces){
        if(faces.empty())return {};
        ComPtr<ID2D1PathGeometry> shape;
        ComPtr<ID2D1GeometrySink> pen;
        must(d2d->CreatePathGeometry(&shape),"Chart geometry");
        must(shape->Open(&pen),"Chart fill");
        pen->SetFillMode(D2D1_FILL_MODE_WINDING);
        for(const auto& quad:faces){
            pen->BeginFigure(quad[0],D2D1_FIGURE_BEGIN_FILLED);
            pen->AddLines(quad.data()+1,3);
            pen->EndFigure(D2D1_FIGURE_END_CLOSED);
        }
        must(pen->Close(),"Chart outline");
        return shape;
    }
    void drawDeckGraph114(V floor114,V link114){
        const auto fill114=[&](ID2D1PathGeometry* path114,V color114){
            if(!path114)return;
            brush->SetColor(D2D1::ColorF(color114.x,color114.y,color114.z,1.f));
            overlay->FillGeometry(path114,brush.Get());
        };
        fill114(deckGraph114.deck114.Get(),floor114);
        fill114(deckGraph114.lane114.Get(),link114);
    }
    void line(float x,float y,float toX,float toY,V color,float alpha=1,float thickness=1){
        brush->SetColor(D2D1::ColorF(color.x,color.y,color.z,alpha));overlay->DrawLine(D2D1::Point2F(x,y),D2D1::Point2F(toX,toY),brush.Get(),thickness);
    }
    void circle(float x,float y,float r,V color,float alpha=1,bool fill=true){
        brush->SetColor(D2D1::ColorF(color.x,color.y,color.z,alpha));
        auto shape=D2D1::Ellipse(D2D1::Point2F(x,y),r,r);
        if(fill)overlay->FillEllipse(shape,brush.Get());else overlay->DrawEllipse(shape,brush.Get());
    }
    // Measure with the same DirectWrite face and quantized font as write().
    DWRITE_TEXT_METRICS labelMetrics(std::wstring_view value,float em,bool bold,bool heading){
        ComPtr<IDWriteTextLayout> measuredLabelLayout;
        must(textFactory->CreateTextLayout(value.data(),static_cast<UINT32>(value.size()),font(em,bold,heading),
             65535.f,65535.f,&measuredLabelLayout),"Interface text layout");
        DWRITE_TEXT_METRICS metrics{};
        must(measuredLabelLayout->GetMetrics(&metrics),"Interface text metrics");
        return metrics;
    }
    void write(std::wstring_view text,float x,float y,float w,float h,float size,V color,bool bold=false,bool center=false,float alpha=1,bool heading=false){
        brush->SetColor(D2D1::ColorF(color.x,color.y,color.z,alpha));
        auto f=font(size,bold,heading);f->SetTextAlignment(center?DWRITE_TEXT_ALIGNMENT_CENTER:DWRITE_TEXT_ALIGNMENT_LEADING);
        overlay->DrawText(text.data(),static_cast<UINT32>(text.size()),f,D2D1::RectF(x,y,x+w,y+h),brush.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void writeCached(std::wstring_view text,float x,float y,float w,float h,float size,V color,bool bold,bool center,float alpha=1,bool heading=false){
        // The heading and its shadow share shaping, but never borrow a body font.
        // Position and brush are intentionally independent of the immutable layout.
        if(heading)++crownUses100;
        if(text.empty()||w<=0||h<=0)return;
        const auto found=std::find_if(cachedTextLayouts.begin(),cachedTextLayouts.end(),[&](const CachedTextLayout& entry){
            return entry.layout&&entry.text==text&&entry.width==w&&entry.height==h&&entry.size==size&&
                entry.bold==bold&&entry.center==center&&entry.heading==heading;
        });
        auto* entry=found==cachedTextLayouts.end()?nullptr:&*found;
        if(!entry){
            ComPtr<IDWriteTextLayout> textLayout;
            must(textFactory->CreateTextLayout(text.data(),static_cast<UINT32>(text.size()),font(size,bold,heading),w,h,&textLayout),
                "Cinematic text layout");
            must(textLayout->SetTextAlignment(center?DWRITE_TEXT_ALIGNMENT_CENTER:DWRITE_TEXT_ALIGNMENT_LEADING),
                "Cinematic text alignment");
            entry=&cachedTextLayouts[nextTextLayout];
            *entry={std::wstring(text),w,h,size,bold,center,std::move(textLayout),heading};
            if(heading)++crownBuilds100;
            nextTextLayout=(nextTextLayout+1)%cachedTextLayouts.size();
        }
        brush->SetColor(D2D1::ColorF(color.x,color.y,color.z,alpha));
        overlay->DrawTextLayout(D2D1::Point2F(x,y),entry->layout.Get(),brush.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void snapshot(const wchar_t* filename,bool grayscale=false){
        D3D11_TEXTURE2D_DESC td{};back->GetDesc(&td);
        td.BindFlags=0;td.MiscFlags=0;td.Usage=D3D11_USAGE_STAGING;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> pixels;must(device->CreateTexture2D(&td,nullptr,&pixels),"Capture texture");
        context->CopyResource(pixels.Get(),back.Get());
        D3D11_MAPPED_SUBRESOURCE bits{};must(context->Map(pixels.Get(),0,D3D11_MAP_READ,0,&bits),"Capture pixels");
        std::vector<BYTE> buffer(size_t(width)*height*4);
        for(UINT y=0;y<height;y++){
            memcpy(buffer.data()+size_t(y)*width*4,static_cast<BYTE*>(bits.pData)+size_t(y)*bits.RowPitch,width*4);
            for(UINT x=0;x<width;x++)buffer[(size_t(y)*width+x)*4+3]=255;
        }
        context->Unmap(pixels.Get(),0);
        if(grayscale)for(size_t i=0;i<buffer.size();i+=4){
            const auto luma=BYTE((19u*buffer[i]+183u*buffer[i+1]+54u*buffer[i+2]+128u)>>8);
            buffer[i]=buffer[i+1]=buffer[i+2]=luma;
        }
        ComPtr<IWICImagingFactory> imaging;ComPtr<IWICStream> outputFile;ComPtr<IWICBitmapEncoder> encoder;ComPtr<IWICBitmapFrameEncode> frame;
        must(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&imaging)),"PNG imaging");
        must(imaging->CreateStream(&outputFile),"PNG stream");
        must(outputFile->InitializeFromFilename(filename,GENERIC_WRITE),"PNG path");
        must(imaging->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder),"PNG encoder");
        must(encoder->Initialize(outputFile.Get(),WICBitmapEncoderNoCache),"PNG initialize");
        must(encoder->CreateNewFrame(&frame,nullptr),"PNG frame");must(frame->Initialize(nullptr),"PNG frame init");
        must(frame->SetSize(width,height),"PNG dimensions");WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;
        must(frame->SetPixelFormat(&format),"PNG format");
        if(format!=GUID_WICPixelFormat32bppBGRA)throw std::runtime_error("PNG pixel format");
        must(frame->WritePixels(height,width*4,static_cast<UINT>(buffer.size()),buffer.data()),"PNG data");
        must(frame->Commit(),"PNG frame commit");must(encoder->Commit(),"PNG commit");
    }
};
