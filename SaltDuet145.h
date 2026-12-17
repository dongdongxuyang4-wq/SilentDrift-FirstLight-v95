#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

// Original 《一岸两声》: distinct copper and porcelain phrases. Each is
// independently articulated on one timeline. One shared output, no new bank.
namespace SaltDuet145 {
inline constexpr float poleX=-7.f,poleZ=-24.f,range=4.25f,duration=40.45f;
// Bank-facing crossbar axis, from the real receiver housing.
inline float blend(float x,float z)noexcept{
    return std::clamp((-.926f*(x-poleX)-.378f*(z-poleZ))/1.34f,-1.f,1.f);
}
struct Run {uint32_t number=0; float started=0.f; bool active=false;};
struct MixFrame {uint32_t number=0; float pan=0.f; bool play=false,quiet=false;};
inline constexpr int step=26667,beats=48; // 16 bars of three at 72 BPM, 32 kHz.
// These are original performances, not transposed duplicates of one stem.
inline constexpr std::array<int,beats> copper{
    50,57,-1, 53,-1,57, 48,55,-1, 50,-1,57,
    50,-1,57, 53,60,57, 48,-1,55, 45,52,-1,
    50,57,62, 53,-1,60, 55,62,58, 57,-1,57,
    55,58,-1, 53,57,60, 48,55,-1, 50,-1,-1
};
inline constexpr std::array<int,beats> porcelain{
    -1,-1,69, -1,72,74, -1,67,69, 65,69,-1,
    74,76,77, -1,76,72, 74,-1,67, 69,64,-1,
    -1,74,77, 76,72,-1, -1,74,70, 69,72,76,
    -1,74,70, 69,-1,72, 67,72,69, 74,-1,-1
};
inline constexpr std::array<int16_t,256> copperWave{0,855,1707,2553,3391,4217,5028,5822,6597,7350,8079,8781,9456,10101,10716,11298,11847,12362,12842,13288,13699,14075,14417,14725,15000,15242,15454,15635,15787,15912,16012,16087,16139,16170,16182,16176,16154,16118,16069,16008,15938,15860,15774,15682,15585,15484,15381,15275,15167,15058,14948,14838,14727,14616,14506,14395,14283,14172,14059,13946,13832,13716,13598,13478,13356,13231,13103,12971,12836,12697,12554,12408,12257,12102,11943,11779,11612,11441,11267,11088,10907,10722,10535,10345,10153,9959,9763,9565,9366,9165,8964,8762,8558,8355,8150,7945,7739,7532,7324,7116,6906,6695,6482,6267,6051,5833,5612,5388,5162,4933,4701,4466,4227,3985,3739,3490,3237,2981,2722,2460,2195,1927,1656,1384,1109,833,556,278,0,-278,-556,-833,-1109,-1384,-1656,-1927,-2195,-2460,-2722,-2981,-3237,-3490,-3739,-3985,-4227,-4466,-4701,-4933,-5162,-5388,-5612,-5833,-6051,-6267,-6482,-6695,-6906,-7116,-7324,-7532,-7739,-7945,-8150,-8355,-8558,-8762,-8964,-9165,-9366,-9565,-9763,-9959,-10153,-10345,-10535,-10722,-10907,-11088,-11267,-11441,-11612,-11779,-11943,-12102,-12257,-12408,-12554,-12697,-12836,-12971,-13103,-13231,-13356,-13478,-13598,-13716,-13832,-13946,-14059,-14172,-14283,-14395,-14506,-14616,-14727,-14838,-14948,-15058,-15167,-15275,-15381,-15484,-15585,-15682,-15774,-15860,-15938,-16008,-16069,-16118,-16154,-16176,-16182,-16170,-16139,-16087,-16012,-15912,-15787,-15635,-15454,-15242,-15000,-14725,-14417,-14075,-13699,-13288,-12842,-12362,-11847,-11298,-10716,-10101,-9456,-8781,-8079,-7350,-6597,-5822,-5028,-4217,-3391,-2553,-1707,-855};
inline constexpr std::array<int16_t,256> porcelainWave{0,1222,2430,3613,4756,5849,6880,7841,8721,9516,10220,10828,11340,11754,12074,12301,12440,12497,12479,12394,12252,12060,11829,11569,11288,10997,10705,10418,10145,9892,9664,9466,9299,9166,9068,9004,8972,8972,8998,9049,9119,9204,9299,9400,9502,9601,9693,9774,9841,9892,9926,9940,9936,9913,9871,9814,9741,9656,9560,9458,9350,9241,9132,9026,8925,8831,8745,8667,8600,8542,8494,8456,8425,8401,8384,8371,8361,8353,8346,8339,8331,8322,8311,8300,8289,8278,8270,8265,8265,8273,8290,8318,8358,8413,8483,8568,8669,8785,8915,9058,9210,9369,9530,9689,9841,9980,10101,10197,10262,10289,10274,10209,10089,9911,9670,9363,8988,8545,8033,7455,6811,6108,5348,4538,3684,2795,1879,944,0,-944,-1879,-2795,-3684,-4538,-5348,-6108,-6811,-7455,-8033,-8545,-8988,-9363,-9670,-9911,-10089,-10209,-10274,-10289,-10262,-10197,-10101,-9980,-9841,-9689,-9530,-9369,-9210,-9058,-8915,-8785,-8669,-8568,-8483,-8413,-8358,-8318,-8290,-8273,-8265,-8265,-8270,-8278,-8289,-8300,-8311,-8322,-8331,-8339,-8346,-8353,-8361,-8371,-8384,-8401,-8425,-8456,-8494,-8542,-8600,-8667,-8745,-8831,-8925,-9026,-9132,-9241,-9350,-9458,-9560,-9656,-9741,-9814,-9871,-9913,-9936,-9940,-9926,-9892,-9841,-9774,-9693,-9601,-9502,-9400,-9299,-9204,-9119,-9049,-8998,-8972,-8972,-9004,-9068,-9166,-9299,-9466,-9664,-9892,-10145,-10418,-10705,-10997,-11288,-11569,-11829,-12060,-12252,-12394,-12479,-12497,-12440,-12301,-12074,-11754,-11340,-10828,-10220,-9516,-8721,-7841,-6880,-5849,-4756,-3613,-2430,-1222};
inline constexpr std::array<uint32_t,33> increments{14763950,15641860,16571974,17557394,18601411,19707509,20879378,22120931,23436310,24829905,26306368,27870626,29527900,31283720,33143947,35114789,37202823,39415018,41758757,44241862,46872620,49659811,52612737,55741253,59055800,62567441,66287895,70229578,74405646,78830036,83517514,88483724,93745240};
static_assert(copper.size()==porcelain.size()&&copperWave.size()==porcelainWave.size());
inline float rendered(uint32_t phase,const std::array<int16_t,256>& wave)noexcept{
    const unsigned index=phase>>24;
    const float segment=float((phase>>12)&4095u)/4096.f;
    const float a=wave[index],b=wave[(index+1u)&255u];
    return a+(b-a)*segment;
}
class Bus {
    uint32_t number=0,lower=0,upper=0;
    unsigned age=0;
    float wantedPan=0.f,currentPan=0.f,gain=0.f;
    bool wanted=false,quiet=false;
public:
    void set(const MixFrame& value)noexcept{
        if(value.play&&(value.number!=number||!wanted)){
            number=value.number;age=0;lower=upper=0;currentPan=std::clamp(value.pan,-1.f,1.f);
        }
        wanted=value.play;quiet=value.quiet;wantedPan=std::clamp(value.pan,-1.f,1.f);
    }
    bool active()const noexcept{return wanted||gain>.00002f;}
    void mix(float& left,float& right)noexcept{
        const bool inScore=age<unsigned(step*beats);
        const float aim=wanted&&inScore?(quiet?.27f:1.f):0.f;
        gain+=(aim-gain)*.00019f;
        currentPan+=(wantedPan-currentPan)*.00028f;
        if(!inScore||gain<.00001f)return;
        const unsigned beat=age/step,in=age%step;
        if(in==0)lower=upper=0;
        const float frame=float(in);
        const float soft=std::min(1.f,frame/1320.f)*std::min(1.f,float(step-in)/5800.f);
        const float pluck=std::min(1.f,frame/730.f)*std::min(1.f,float(step-in)/3100.f);
        const float glassDecay=1.f/(1.f+frame*.000095f);
        const int noteA=copper[beat],noteB=porcelain[beat];
        float a=0.f,b=0.f;
        const float nearLeft=.60f-.36f*currentPan,nearRight=.60f+.36f*currentPan;
        if(noteA>=45&&noteA<=77){
            // Gentle bowed copper tail, independent of the porcelain rhythm.
            a=rendered(lower,copperWave)*soft*(.118f+.033f*(1.f-frame/float(step)))*nearLeft;
            lower+=increments[unsigned(noteA-45)];
        }
        if(noteB>=45&&noteB<=77){
            b=rendered(upper,porcelainWave)*pluck*(.293f*glassDecay+.028f)*nearRight;
            upper+=increments[unsigned(noteB-45)];
        }
        // Correlated peak stays below existing output limiter headroom.
        // Never mute the background score just to make the example louder.
        left+=(a*.88f+b*.54f)*gain;
        right+=(a*.54f+b*.88f)*gain;
        ++age;
    }
};
}
