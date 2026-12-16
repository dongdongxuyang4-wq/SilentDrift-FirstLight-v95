#pragma once
// Four pitch choices per measure of Borrowed Second, bars 5..44.
// Keep sync thresholds on the gameplay clock, tuning on the current audio sample.
class StationChimes {
    struct Harmony{unsigned end;int inner,upper,top,colour;};
    static constexpr Harmony changes[]={
        {70244u,66,69,74,76},
        {140488u,64,69,73,71},
        {209885u,62,69,73,78},
        {281885u,66,69,73,78},
        {351283u,67,71,74,81},
        {419854u,62,69,74,78},
        {490098u,67,71,74,78},
        {565888u,67,69,73,76},
        {634459u,66,69,74,76},
        {703031u,64,69,73,71},
        {770795u,62,69,73,78},
        {840193u,66,69,73,76},
        {907170u,67,71,74,81},
        {974146u,62,69,74,78},
        {1043544u,67,71,74,78},
        {1116455u,67,69,74,76},
        {1181910u,62,69,73,78},
        {1246629u,67,69,73,76},
        {1310629u,67,71,74,81},
        {1376836u,62,69,74,78},
        {1442291u,66,69,73,76},
        {1507010u,62,69,73,78},
        {1574774u,67,71,74,78},
        {1646774u,67,69,74,76},
        {1710071u,67,71,74,81},
        {1772680u,67,69,73,76},
        {1835288u,66,69,73,76},
        {1899288u,62,69,73,78},
        {1961224u,67,71,74,78},
        {2023159u,62,69,74,78},
        {2087159u,67,71,74,81},
        {2155731u,67,69,74,76},
        {2219731u,66,69,74,76},
        {2283731u,64,69,73,71},
        {2347731u,62,69,73,78},
        {2413938u,66,69,73,76},
        {2480914u,67,71,74,81},
        {2548679u,62,69,74,78},
        {2618923u,67,71,74,78},
        {2697827u,67,69,73,76}
    };
    static const Harmony& harmonyAt(unsigned sample){
        for(const auto& row:changes)if(sample<row.end)return row;
        return changes[sizeof(changes)/sizeof(changes[0])-1];
    }
    struct Voice{
        double phase=0;
        float delta=0,envelope=0,decay=0,pan=0,strength=0;
        int age=0,note=0;
    };
    std::array<Voice,10> voices{};
    unsigned played=0,pressed=0,stage=0,breaks=0;
    bool paired=false;
    int pendingNote=0;
    unsigned remaining=0;
    bool listening=false,complete=false;
    unsigned cooldown[2]{};
    float presence=0.f;
    void strike(int note,float pan,float power,float life,int delay=0){
        Voice* v=&voices[0];
        for(auto& candidate:voices){
            // Damp a ringing glass on re-strike instead of stacking unisons.
            if(candidate.note==note)candidate.decay=std::min(candidate.decay,.9975f);
            if(candidate.strength*candidate.envelope<v->strength*v->envelope)v=&candidate;
        }
        const float frequency=440.f*std::exp2((float(note)-69.f)/12.f);
        *v={0,frequency*(6.28318530718f/32000.f),1.f,std::exp(-1.f/(life*32000.f)),pan,power,-delay,note};
        ++played;
    }
public:
    unsigned interruptions()const{return breaks;}
    unsigned count()const{return played;}
    float activity()const{return presence;}
    void follow(bool close,unsigned mask,float progress,bool opened,unsigned sample){
        if(!close){paired=false;remaining=0;pressed=0;stage=0;listening=false;complete=opened;return;}
        const Harmony* chord=&harmonyAt(sample);
        if(!listening){complete=opened;listening=true;}
        if(!complete){
            if(paired&&progress<=0.f&&!opened){
                ++breaks;
                strike(chord->upper,-.24f,2850.f,.17f);
                pendingNote=chord->inner-12;
                remaining=3360;
            }
            paired=progress>0.f;
            // Recovering the pair cancels the unfinished descending answer.
            if(paired||opened)remaining=0;
            const unsigned down=mask&~pressed;
            if(!opened){
                if((down&1u)&&!cooldown[0]){strike(chord->inner,-.49f,3500.f,.45f);cooldown[0]=5400;}
                if((down&2u)&&!cooldown[1]){strike(chord->upper,.49f,3600.f,.46f);cooldown[1]=5400;}
                if(progress<=0.f)stage=0;
                if(progress>=.66f&&stage<2){strike(chord->colour,.24f,2950.f,.34f);stage=2;}
                else if(progress>=.33f&&stage==0){strike(chord->top,-.24f,3100.f,.32f);stage=1;}
            }
            if(opened){
                // Roll the final octave upward, following any intervening bar line.
                constexpr unsigned delay=2816;
                constexpr unsigned loop=changes[sizeof(changes)/sizeof(changes[0])-1].end;
                strike(chord->inner,-.32f,2450.f,.78f);
                strike(harmonyAt((sample+delay)%loop).top+12,.16f,3650.f,.61f,delay);
                complete=true;
            }
        }
        pressed=mask;
    }
    void reset(){voices={};remaining=0;paired=false;pressed=stage=cooldown[0]=cooldown[1]=0;listening=false;presence=0.f;}
    void add(float& l,float& r,float wet){
        for(auto& wait:cooldown)if(wait)--wait;
        if(remaining&&!--remaining)strike(pendingNote,.24f,3250.f,.28f);
        float peak=0.f;
        for(auto& v:voices){
            if(v.envelope<.0004f)continue;
            if(v.age<0){++v.age;continue;}
            const double t=v.phase;
            // The high modes of the glass decay faster than its singing rim.
            const float e=v.envelope;
            const float signal=float(std::sin(t)+e*(.31*std::sin(2.003*t)+.133*e*std::sin(3.011*t)+
                .068*e*e*std::sin(4.27*t)));
            const float amplitude=v.strength*e*std::min(1.f,float(++v.age)/138.f);
            peak=std::max(peak,amplitude);
            const float level=wet*amplitude*signal;
            l+=level*(.76f-.48f*v.pan);r+=level*(.76f+.48f*v.pan);
            v.phase+=v.delta;v.envelope*=v.decay;
        }
        const float target=peak/3650.f;
        presence+=(target-presence)*(target>presence?.004f:.00024f);
    }
};
