#pragma once

inline constexpr int DawnStationCount=46,DawnEssentialStations=8;
inline constexpr float DawnAllocationSignal=1.16f,DawnAllocationDistrict=4.28f,DawnAllocationLift=10.04f,
    DawnAllocationReturn=13.44f,DawnAllocationDuration=14.72f;

inline const auto& dawnStations(){
    static const auto stations=[]{
        constexpr float points[DawnStationCount][2]={
            {-18,-19},{-15,-14},{-12,-22},{-6,-25},{-25,19},{-17,13},{-23,12},{-29,18},
            {2,-30},{-8,-9},{-5,-3},{-4,3},{-10,9},{-17,27},{-12,35},{-8,42},
            {-7,50},{-2,59},{-1,68},{6,9},{15,12},{23,15},{30,19},{32,30},
            {28,39},{20,44},{11,47},{5,48},{4,73},{-5,76},{-33,-31},{19,-28},
            {32,-20},{44,-13},{-42,-11},{-37,6},{39,3},{46,22},{44,38},{-34,33},
            {-41,46},{-27,51},{-22,71},{-30,81},{13,82},{9,90}
        };
        std::array<V,DawnStationCount> result{};
        for(int index=0;index<DawnStationCount;index++){
            const float x=points[index][0],z=points[index][1];
            result[index]={x,floorAt(3,x,z),z};
        }
        return result;
    }();
    return stations;
}

inline int dawnStationsPowered(int choice){
    return choice==1?DawnEssentialStations:choice==2?DawnStationCount:0;
}
inline V dawnAllocationTint(int choice){
    return choice==1?V{1.f,.79f,.43f}:V{.49f,.86f,1.f};
}
inline float dawnStationLevel(int choice,int station,float age=-1.f){
    const float goal=station<dawnStationsPowered(choice)?(choice==1?1.f:.45f):.12f;
    if(age<0)return goal;
    const float stagger=choice==1?station*.17f:station*.054f;
    return mix(.12f,goal,smooth((age-DawnAllocationSignal-stagger)/.62f));
}
