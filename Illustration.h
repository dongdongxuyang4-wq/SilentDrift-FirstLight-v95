#pragma once
#include "Render.h"
#include "Climax.h"

const V sketch=rgb(41,34,58),clear{-1,0,0};
class Cutout {
public:
    Renderer& surface;
    D2D1::Matrix3x2F root;
    Cutout(Renderer& renderer,float x,float y,float size,bool mirror=false)
        :surface(renderer),root(D2D1::Matrix3x2F::Scale(mirror?-size:size,size)*D2D1::Matrix3x2F::Translation(x,y)){base();}
    ~Cutout(){surface.resetTransform();}
    void base(){surface.transform(root);}
    void p(const char* path,V fill,float edge=1.52f,V color=sketch,float alpha=1){
        surface.shape(path,fill,color,edge*.71f,alpha);
    }
    void e(float x,float y,float w,float h,V fill,float a=1){surface.ellipse(x,y,w,h,fill,a);}
};
// A physical record at the bridge, not a new choice or a second HUD.
// On air, the spools take up tape. Under seal only the receipt moves.
inline void drawOrderCassette(Renderer& r,float w,float h,float t,bool onAir,V spark){
    if(t<=2.86f||t>=6.24f)return;
    const float lift=smooth((t-2.86f)/.50f),out=smooth((t-5.70f)/.54f),a=lift*(1.f-out);
    const float catchUp=smooth((t-3.25f)/.61f),size=std::min(w*.00124f,h*.00214f);
    const V ink=rgb(23,27,43),steel=rgb(108,147,158),paper=rgb(246,222,173),blank{-1.f,0,0};
    Cutout tape(r,w*.178f,h*(.585f+.060f*(1.f-a)),size);
    tape.root=D2D1::Matrix3x2F::Rotation(-8.f+3.f*lift-2.f*out)*tape.root;
    tape.base();
    tape.e(0,32,82,7,ink,.37f*a);
    tape.p("M -73 -33 L 69 -33 L 75 -26 L 75 28 L 69 35 L -70 35 L -76 29 L -76 -26 Z",ink,2,ink,a);
    tape.p("M -72 -33 L 68 -33 L 73 -27 L 73 24 L 67 30 L -71 30 L -75 24 L -75 -27 Z",steel,1.8f,ink,a);
    tape.p("M -70 -29 L 65 -29 L 69 -25 L -70 -24 Z",paper,0,ink,.64f*a);
    tape.p("M -58 -20 L 57 -20 L 62 -14 L 62 13 L 56 18 L -57 18 L -62 12 L -62 -15 Z",ink,1.5f,paper,a);
    tape.p("M -49 30 L -44 22 L 43 22 L 48 30 Z",ink,1,ink,a);
    for(float cx:{-67.f,66.f})for(float cy:{-24.f,22.f}){
        tape.e(cx,cy,2.5f,2.5f,ink,a);tape.e(cx,cy,1.15f,1.15f,steel,a);
    }
    const float run=onAir?std::max(0.f,t-3.25f)*catchUp:0.f;
    for(int j=0;j<2;++j){
        const float cx=j?35.f:-35.f;
        tape.e(cx,-1,16,16,steel,a);
        tape.e(cx,-1,13+(j?1.f:-1.f)*run,13+(j?1.f:-1.f)*run,ink,a);
        tape.e(cx,-1,8,8,paper,a);
        tape.e(cx,-1,3,3,ink,a);
        for(int k=0;k<3;++k){
            const float ang=run*(j?4.2f:4.7f)+k*(2.f*PI/3.f);
            tape.e(cx+5.7f*std::cos(ang),-1+5.7f*std::sin(ang),1.5f,1.5f,ink,a);
        }
    }
    if(onAir){
        for(int n=0;n<9;++n){
            const float rise=(2.f+9.f*std::abs(std::sin(run*7.f+.87f*n)))*catchUp;
            r.line(-16.f+4.f*n,-1-rise,-16.f+4.f*n,-1+rise,spark,a*catchUp,2.f);
        }
    }else{
        r.transform(D2D1::Matrix3x2F::Translation(0,-15.f*(1.f-catchUp))*tape.root);
        tape.p("M -15 -34 L 15 -34 L 15 32 L -15 32 Z",paper,1.3f,ink,a);
        tape.p("M -12 -27 L 12 -27 M -12 24 L 12 24 M -10 -20 L 5 -20 M -10 -16 L 10 -16",blank,1.4f,steel,a);
        tape.p("M -10 5 Q -1 -8 -4 1 Q -13 17 6 -2 Q 2 10 11 4 M -9 11 L 10 8",blank,2.3f,rgb(153,61,49),a*smooth((t-3.86f)/.27f));
    }
}
inline void drawArchiveKey(Renderer& r,float x,float y,float radius,float angle,V tint,float alpha=1.f){
    const float dx=std::cos(angle)*radius,dy=std::sin(angle)*radius;
    const float edge=std::max(1.3f,radius*.16f);
    const V ink=rgb(40,31,52);
    r.ellipse(x-dx*.52f,y-dy*.52f,radius*.42f,radius*.42f,tint,alpha*.19f);
    r.circle(x-dx*.52f,y-dy*.52f,radius*.34f,ink,alpha);
    r.circle(x-dx*.52f,y-dy*.52f,radius*.26f,tint,alpha,false);
    const float fromX=x-dx*.21f,fromY=y-dy*.21f,toX=x+dx*.82f,toY=y+dy*.82f;
    r.line(fromX,fromY,toX,toY,ink,alpha,edge*2.3f);
    r.line(fromX,fromY,toX,toY,tint,alpha,edge);
    for(float tooth:{.49f,.80f}){
        const float tipX=x+dx*tooth,tipY=y+dy*tooth;
        r.line(tipX,tipY,tipX-dy*.25f,tipY+dx*.25f,tint,alpha,edge);
    }
}
inline void drawBladeMotion(Renderer& r,float x,float foot,float height,const BladeMotion& blade,bool mirror){
    const float contact=blade.contact(),length=blade.length();
    const float settle=contact+(length-contact)*.43f;
    const float anticipation=smooth(blade.age/contact),recovery=smooth((blade.age-contact)/(length-contact));
    const int frame=blade.age<contact?0:blade.age<settle?blade.phase:4;
    // The three authored strikes have distinct weight. The blade carries
    // through contact while the boot stays centred over the contact shadow.
    const float swing=smooth((blade.age-contact+.028f)/.068f);
    const float force=blade.phase==3?1.18f:blade.phase==2?.86f:1.f;
    const float snap=smooth(recovery/.31f)*(1.f-smooth((recovery-.31f)/.69f));
    const float bend=force*mix(-.058f*anticipation,.078f*(1.f-recovery),swing)-.011f*snap;
    const float dip=force*mix(.023f*anticipation,.031f*snap-.012f*(1.f-recovery),swing);
    r.plantedCel(Picture::BladePoses,frame,x,foot,height*1.018f,mirror,.016f,bend,dip);
}
inline void drawDefenseMotion(Renderer& r,const Game& g,int frame,float x,float foot,float height,bool fullFx){
    const bool counter111=g.riposte>0.f;
    const float heading111=counter111?g.defense.bearing:g.facing;
    const V travel111=g.s.at-g.defense.dashOrigin;
    const V approach111=frame>=3?V{travel111.x,0.f,travel111.z}:
        V{std::sin(heading111),0.f,std::cos(heading111)};
    const float span111=height*1.11f;
    V plant111=g.s.at;
    float footX111=x,footY111=foot;
    if(g.grounded&&!g.swimming){
        const float deck111=g.contactDeckHeight(plant111,-1);
        if(std::abs(deck111-plant111.y)<.42f){
            plant111.y=deck111;
            float px111,py111;
            if(r.project(plant111,px111,py111)){footX111=px111;footY111=py111;}
        }
    }
    float toward111=std::sin(heading111-g.yaw);
    if(length(approach111)>.075f){
        float ax111,ay111,bx111,by111;
        const V chest111=plant111+V{0,1.35f,0};
        if(r.project(chest111,ax111,ay111)&&r.project(chest111+unit(approach111)*.75f,bx111,by111)&&
           std::abs(bx111-ax111)>1.7f)
            toward111=std::clamp((bx111-ax111)/std::max(9.f,span111*.23f),-1.f,1.f);
    }
    const bool mirror111=toward111<0.f;
    if(frame<=2){
        float bend111=0.f,dip111=0.f;
        if(counter111){
            const float age111=std::max(0.f,g.time-g.defense.parryAt);
            const float catch111=smooth(age111/.029f),drive111=smooth((age111-.055f)/.073f);
            const float settle111=smooth((age111-.149f)/.127f);
            const float gather111=mix(.018f-.113f*catch111,.089f,drive111);
            bend111=gather111*(1.f-settle111)*mix(.66f,1.f,std::abs(toward111));
            dip111=mix(.014f+.050f*catch111,.004f,drive111)*(1.f-settle111)
                +.015f*std::sin(PI*settle111);
        }else{
            const float raise111=smooth((1.f-g.guardDelay)/.069f);
            const float hold111=raise111*smooth(g.guard/.079f);
            bend111=.030f*hold111;
            dip111=.024f*hold111+.009f*std::sin(PI*raise111);
        }
        r.plantedCel(Picture::DefensePoses,frame,footX111,footY111,span111,mirror111,.048f,bend111,dip111);
        return;
    }
    const float age111=std::max(0.f,g.time-g.defense.dashStarted);
    const float gather111=smooth(age111/.037f);
    const float land111=smooth((age111-.147f)/.050f)*(1.f-smooth((age111-.20f)/.030f));
    if(fullFx&&frame==4&&age111>.052f&&age111<.146f){
        V trail111=mix(g.defense.dashOrigin,plant111,.41f);
        const float behind111=horizontal(trail111,plant111);
        const float surface111=g.contactDeckHeight(trail111);
        if(behind111>.48f&&std::abs(trail111.y-surface111)<.34f&&g.clearPath(trail111,plant111)){
            trail111.y=surface111;
            float tx111,ty111;
            if(!r.groundOccludes(trail111,.8f)&&r.project(trail111,tx111,ty111)&&
               std::hypot(tx111-footX111,ty111-footY111)>span111*.26f){
                const float fade111=smooth((age111-.052f)/.026f)*(1.f-smooth((age111-.118f)/.028f));
                r.sprite(Picture::DefensePoses,4,tx111,ty111+span111*.100f,span111*.96f,mirror111,0.f,.12f*fade111);
            }
        }
    }
    const float lean111=(frame==3?-.038f:frame==4?.071f:.022f)*gather111*(1.f-.67f*land111);
    r.plantedCel(Picture::DefensePoses,frame,footX111,footY111,span111,mirror111,.103f,lean111,.037f*land111);
}
inline void drawDefenseContact(Renderer& r,const Game& g,bool fullFx){
    const bool parried=g.defense.parryAt>=g.defense.evadeAt;
    const float elapsed=g.time-(parried?g.defense.parryAt:g.defense.evadeAt);
    if(elapsed<0||elapsed>.22f)return;
    // Live parries have a directional contact below. Keep the original pose
    // accent for authored scenes and separate movement-aligned dodge marks.
    if(parried&&std::any_of(g.combatContacts.begin(),g.combatContacts.end(),[&](const CombatContact& mark){
        return mark.kind==CombatKind::Parry&&mark.time==g.defense.parryAt;
    }))return;
    float x,y;
    if(!r.project(g.defense.contact,x,y))return;
    const float age=sat(elapsed/.22f),alpha=(1-age)*(1-age);
    const V tint=parried?rgb(255,209,138):rgb(137,243,225);
    const float size=std::max(12.f,r.height*.031f);
    if(parried)r.ellipse(x,y,size*mix(.34f,1.25f,age),size*mix(.34f,1.25f,age),tint,alpha*.31f);
    const float radius=size*mix(.34f,1.05f,age);
    if(parried){
        const float edge=std::max(1.6f,size*.075f);
        for(int pass=0;pass<2;pass++){
            const V ink=pass?tint:rgb(24,28,36);
            const float width=pass?edge:edge*2.f;
            const float opacity=alpha*(pass?.96f:.58f);
            r.line(x,y-radius,x+radius,y,ink,opacity,width);
            r.line(x+radius,y,x,y+radius,ink,opacity,width);
            r.line(x,y+radius,x-radius,y,ink,opacity,width);
            r.line(x-radius,y,x,y-radius,ink,opacity,width);
        }
    }else{
        float dx111=1.f,dy111=0.f,ex111,ey111;
        const V travel111=g.s.at-g.defense.dashOrigin;
        if(length(travel111)>.06f&&r.project(g.defense.contact+unit(travel111)*.50f,ex111,ey111)){
            const float n111=std::hypot(ex111-x,ey111-y);
            if(n111>1.f){dx111=(ex111-x)/n111;dy111=(ey111-y)/n111;}
        }
        const float peel111=.38f+.61f*age;
        for(float s111:{-1.f,1.f}){
            const float seam111=s111*size*(.24f+.29f*age);
            const float ax111=x-dx111*size*peel111-dy111*seam111;
            const float ay111=y-dy111*size*peel111+dx111*seam111;
            r.line(ax111,ay111,ax111+dx111*size*.66f,ay111+dy111*size*.66f,tint,alpha*.77f,1.85f);
        }
    }
    if(parried&&fullFx)for(int i=0;i<7;i++){
        const float angle=i*2*PI/7.f+(parried?.22f:PI*.2f);
        const float dx=std::cos(angle),dy=std::sin(angle);
        const float start=size*mix(.28f,.85f,age),end=start+size*(i%2?.60f:1.22f);
        r.line(x+dx*start,y+dy*start,x+dx*end,y+dy*end,tint,alpha*.89f,i%2?1.4f:2.7f);
    }
}
inline void drawClimaxMotion(Renderer& r,float time,bool fullFx){
    const float width=float(r.width),height=float(r.height);
    const auto shot=climaxShot(time);
    const V warm=rgb(255,212,140),pale=rgb(224,223,250),cold=rgb(24,30,64);
    const float strikeAge=time-ArchiveClashTime;
    const float shock=strikeAge>=0?std::exp(-strikeAge*12.f):0.f;
    const float shake=std::sin(strikeAge*90.f)*shock*width*.014f;
    if(shot==ClimaxShot::Approach){
        const float move=smooth((time-.47f)/1.61f);
        r.painting(Picture::ClimaxApproach,1.035f+move*.061f,width*(.018f-move*.036f),height*.012f*move);
        const float left=width*mix(.255f,.463f,move),right=width*mix(.76f,.569f,move);
        const int frame=time<.65f?0:time<.92f?3:time<1.53f?4:2;
        const float step=std::sin(time*16.f)*height*.012f*std::sin(move*PI);
        const float base=height*.862f+step;
        r.ellipse(left,base,height*.099f,height*.024f,cold,.50f);
        r.ellipse(right,base,height*.105f,height*.024f,cold,.48f);
        if(fullFx&&frame==4){
            r.sprite(Picture::DefensePoses,4,left-width*.047f,base+height*.07f,height*.68f,false,-2.0f,.18f);
            r.sprite(Picture::DefensePoses,4,left-width*.082f,base+height*.07f,height*.68f,false,-2.0f,.10f);
        }
        r.sprite(Picture::DefensePoses,frame,left,base+height*(frame>=3?.071f:.033f),height*.69f,false,0);
        r.sprite(time<1.14f?Picture::ArchiveCaptain:Picture::ArchiveStrike,0,right,base,height*.69f,true,-3.f*move);
    }else if(shot==ClimaxShot::Clash){
        const float p=sat(strikeAge/(ArchiveRecoilTime-ArchiveClashTime));
        r.painting(Picture::ClimaxClash,1.032f+.092f*smooth(p),shake+width*.017f*p,-height*.018f*p);
    }else{
        const float p=smooth((time-ArchiveRecoilTime)/(ArchiveClimaxDuration-ArchiveRecoilTime));
        r.painting(Picture::ClimaxRecoil,1.042f+.063f*p,-width*.020f*p,height*.012f*(1-p));
    }
    const float centerX=width*.476f+shake,centerY=height*.350f;
    if(strikeAge>=0&&strikeAge<1.56f){
        const float stage=sat(strikeAge/1.56f),spread=smooth(stage);
        const float rx=width*mix(.04f,.67f,spread),ry=height*mix(.064f,.51f,spread);
        r.ellipse(centerX,centerY,rx,ry,warm,(1-stage)*.55f,false);
        r.panel(0,0,width,height,warm,shock*.43f);
        const int streaks=fullFx?19:7;
        for(int i=0;i<streaks;i++){
            const float a=i*2*PI/streaks+rand01(i+17)*.19f;
            const float dx=std::cos(a),dy=std::sin(a);
            const float size=height*mix(.039f,.33f,rand01(i*17+14));
            const float next=1-stage;
            r.line(centerX+dx*rx*.70f,centerY+dy*ry*.70f,
                centerX+dx*(rx+size),centerY+dy*(ry+size*.62f),i%3==0?pale:warm,next*next*.83f,i%3==0?2.2f:1.1f);
        }
    }
    const float age=std::max(0.f,time-ArchiveClashTime);
    if(age>0.04f){
        const int chips=fullFx?32:12;
        for(int i=0;i<chips;i++){
            const float a=rand01(i*19+86)*PI*2,speed=mix(.23f,.77f,rand01(i*31+71));
            const float x=centerX+std::cos(a)*age*speed*width*.56f;
            const float y=centerY+std::sin(a)*age*speed*height*.68f+age*age*height*.062f;
            const float radius=mix(3.f,10.f,rand01(i+61))*height/760.f;
            const float alpha=sat(1-age/(1.4f+rand01(i*7+19)*1.6f));
            const float slant=std::cos(time*5.3f+i*.81f);
            r.line(x-radius,y-slant*radius,x+radius,y+slant*radius,i%4==0?warm:pale,alpha*.78f,std::max(1.f,radius*.32f));
        }
    }
    r.fade(0,height*.68f,width,height*.32f,rgb(12,17,34),0,.94f,false);
    r.panel(0,0,width,height*.054f,rgb(10,13,28),.97f);
    r.panel(0,height*.96f,width,height*.04f,rgb(10,13,28),.97f);
    // Carry the contact light through the recoil cut while existing debris fades.
    const float recoilAge=time-ArchiveRecoilTime;
    if(strikeAge>=0){
        const float afterglow=(1-smooth(recoilAge/.61f))*smooth(strikeAge/.08f);
        r.ellipse(centerX,centerY,width*.055f,height*.021f,warm,afterglow*.14f);
    }
    const float opening=1-smooth(time/.32f),ending=smooth((time-(ArchiveClimaxDuration-.33f))/.33f);
    if(opening+ending>0)r.panel(0,0,width,height,rgb(15,18,34),std::max(opening,ending));
}
inline V finishAxis(const ArchiveFinish& beat){
    V axis=beat.captain-beat.origin;
    axis.y=0;
    return length(axis)>.05f?unit(axis):V{0,0,1};
}
struct ArchiveDecoration{float x,z,height;int cell;};
inline constexpr ArchiveDecoration archiveDecorations[]={
    // A single sheltered maple marks the entrance. The hall's profile and
    // open water, not a string of identical pots, lead around the bend.
    {-8.64f,-19.48f,4.31f,1},{7.53f,-18.3f,2.4f,2},{-8.15f,-6.7f,2.4f,2},
    {16.8f,1.9f,2.7f,2},{-10.1f,6.8f,3.5f,3},
    {-20.6f,15.4f,4.2f,0},{17.3f,16.2f,2.4f,2},
    {21.7f,33.7f,4.4f,0},{-21.2f,32.9f,5.1f,1},{10.2f,36.5f,4.4f,3},{-13.2f,41.4f,3.4f,2},
    {8.6f,46.6f,4.2f,0},{-7.8f,53.8f,4.7f,1},{-8.1f,64.6f,2.1f,2},
    {12.3f,66.3f,5.6f,1},{-13.9f,73.8f,5.3f,1},{14.9f,75.3f,4.7f,3},
    {-12.5f,82.1f,2.3f,2},{10.5f,84.7f,4.9f,1},{-7.2f,89.1f,3.1f,3}
};
inline void drawArchiveProp(Renderer& r,const ArchiveDecoration& prop,float x,float y,float size,float){
    const V anchor121{prop.x,archiveCastGround(prop.x,prop.z),prop.z};
    r.archiveObject121(prop.cell,anchor121,x,y,size,prop.height,prop.x>0,true);
}
inline void renderFinishArena(Renderer& r,const Game& game,const ArchiveFinish& beat,float time){
    const V axis=finishAxis(beat),side{axis.z,0,-axis.x};
    const float distance=horizontal(beat.origin,beat.captain);
    const float lock=smooth((time-.69f)/1.83f);
    const float strike=time-ArchiveFinishContact;
    const float kick=strike>=0?std::sin(strike*68)*std::exp(-strike*11):0;
    const float span=mix(std::max(6.15f,distance*.73f+2.1f),5.65f,lock);
    const V target=mix(beat.origin,beat.captain,mix(.50f,.76f,lock))+V{0,1.65f,0};
    const V camera=target+side*(span*1.48f)-axis*mix(1.f,2.2f,lock)+V{0,.29f+kick*.23f,0};
    r.render(game,camera,target,game.time+time*.22f,false,false,true);
}
inline void drawFinishArena(Renderer& r,const ArchiveFinish& beat,float time,bool fullFx){
    const float w=float(r.width),h=float(r.height);
    const V axis=finishAxis(beat);
    const float age=time-ArchiveFinishContact;
    const float attack=smooth((time-.19f)/.30f),recoil=smooth(age/.47f);
    const float rest=smooth((age-.39f)/1.38f);
    const bool echo=beat.source==FinishSource::Echo;
    const bool sword=echo||beat.source==FinishSource::Blade;
    const bool parry=beat.source==FinishSource::Parry;
    const bool glyph=beat.source==FinishSource::Spell;
    const V amber=rgb(255,201,118),cyan=rgb(141,239,250),lilac=rgb(196,171,255);
    const V tint=echo||glyph?lilac:sword||parry?amber:cyan;
    const float gap=horizontal(beat.origin,beat.captain);
    const V attacker=beat.origin+axis*(sword?std::min(.49f,gap*.22f)*attack*(1.f-rest*.35f):0);
    const V defender=beat.captain+axis*(recoil*.86f-rest*.24f);
    const auto heightAt=[&](V pos,float& x,float& foot,float height=2.9f){
        if(!r.project(pos,x,foot))return 0.f;
        float topX,topY;
        return r.project(pos+V{0,height,0},topX,topY)?std::max(0.f,foot-topY):0.f;
    };
    const V side{axis.z,0,-axis.x},focus=mix(beat.origin,beat.captain,.5f);
    std::array<const ArchiveDecoration*,std::size(archiveDecorations)> backdrop{};
    size_t visible=0;
    for(const auto& prop:archiveDecorations){
        const float depth=dot(V{prop.x,0,prop.z}-focus,side);
        if(depth<-2.7f)backdrop[visible++]=&prop;
    }
    std::sort(backdrop.begin(),backdrop.begin()+visible,[&](const auto* a,const auto* b){
        return a->x*side.x+a->z*side.z<b->x*side.x+b->z*side.z;
    });
    for(size_t i=0;i<visible;i++){
        const auto& prop=*backdrop[i];
        float x=0,y=0;
        const float size=heightAt({prop.x,archiveCastGround(prop.x,prop.z),prop.z},x,y,prop.height);
        if(size>0)drawArchiveProp(r,prop,x,y,size,time);
    }
    float ax=0,ay=0,bx=0,by=0;
    const float aSize=heightAt(attacker,ax,ay),bSize=heightAt(defender,bx,by);
    r.panel(0,0,w,h,rgb(17,31,64),.19f+rest*.12f);
    float alongX122=0.f,alongY122=0.f,fromX122=0.f,fromY122=0.f;
    const V aim122=attacker+V{0,1.50f,0};
    const bool projected122=r.project(aim122,fromX122,fromY122)&&
        r.project(aim122+axis,alongX122,alongY122);
    const bool facesLeft122=projected122?alongX122<fromX122:bx<ax;
    if(aSize>0&&bSize>0&&age>-.22f&&age<.72f){
        const float startY=ay-aSize*.57f,endY=by-bSize*.53f;
        const float bloom=age>=0?std::exp(-age*9.f):0;
        const float outgoing=smooth((age+.20f)/.20f);
        const float decay=1-smooth(std::max(0.f,age)/.55f);
        const float size=h*.069f;
        if(!sword&&!parry){
            const float endX=mix(ax,bx,outgoing),travelY=mix(startY,endY,outgoing);
            if(glyph)for(int ring=0;ring<3;ring++){
                const float reach=size*(.65f+ring*.45f)*(1+outgoing*.45f);
                r.ellipse(endX,travelY,reach,reach*.51f,tint,decay*.71f,false);
            }
            r.line(ax,startY,endX,travelY,tint,decay*.80f,h*(glyph?.003f:.006f));
            r.line(ax,startY,endX,travelY,rgb(239,254,255),decay*.85f,h*.002f);
        }else if(sword||age>=0){
            const float x=mix(ax,bx,.79f),y=mix(startY,endY,.76f);
            const float swing=smooth((age+.14f)/.48f);
            const float slant=beat.combo==1?.72f:beat.combo==2?-.64f:-1.21f;
            float lastX=0,lastY=0;
            const int segments=parry?23:17;
            for(int i=0;i<=segments;i++){
                const float arc=parry?i*2*PI/segments:-1.98f+i*2.56f/segments+swing*.91f;
                const float dx=std::cos(arc)*size*(parry?1.33f:2.4f);
                const float dy=std::sin(arc)*size*(parry?1.33f:1.04f);
                const float px=x+dx*std::cos(slant)-dy*std::sin(slant),py=y+dx*std::sin(slant)+dy*std::cos(slant);
                if(i)r.line(lastX,lastY,px,py,tint,decay*.78f,h*(parry?.0035f:.005f));
                lastX=px;lastY=py;
            }
        }
        r.ellipse(bx,endY,size*(.45f+recoil),size*(.45f+recoil),tint,bloom*.34f,false);
        if(age>=0)for(int i=0;i<(fullFx?20:7);i++){
            const float angle=rand01(i*13+52)*2*PI;
            const float speed=mix(1.4f,5.6f,rand01(i*11+28))*size;
            const float x=bx+std::cos(angle)*age*speed,y=endY+std::sin(angle)*age*speed+age*age*size*2.2f;
            const float tail=size*.20f*(1-recoil*.6f);
            r.line(x-std::cos(angle)*tail,y-std::sin(angle)*tail,x,y,tint,decay*.94f,h*.0026f);
        }
        r.panel(0,0,w,h,tint,bloom*(fullFx?.12f:.055f));
    }
    // The single bright, directional crease belongs in the empty space
    // between the figures; the large five-source shapes never cover them.
    if(aSize>0.f&&bSize>0.f&&age>=-.06f&&age<.27f){
        const float fromY=ay-aSize*.55f,toY=by-bSize*.53f;
        const float dx=bx-ax,dy=toY-fromY,span=std::abs(dx);
        const float aClear=.25f*aSize,bClear=.26f*bSize;
        if(span>aClear+bClear+5.f){
            const float end=1.f-bClear/span,begin=aClear/span;
            const float u=mix(begin,end,.55f+.45f*smooth((age+.06f)/.12f));
            const float tail=std::max(begin,u-.15f);
            const float strength=smooth((age+.06f)/.045f)*(1.f-smooth(age/.27f));
            const float x=ax+dx*u,y=fromY+dy*u;
            const float spread=std::clamp(h*.007f,2.f,7.f);
            for(float side122:{-1.f,1.f})
                r.line(ax+dx*tail,fromY+dy*tail+side122*spread,x,y,tint,strength,
                       std::clamp(h*.002f,1.f,2.2f));
        }
    }

    if(bSize>0.f)r.ellipse(bx,by,bSize*.31f,bSize*.071f,rgb(14,16,35),.55f);
    if(aSize>0.f)r.ellipse(ax,ay,aSize*.29f,aSize*.065f,rgb(14,16,35),echo?(1.f-rest)*.23f:.50f);
    float hx122=0.f,hy122=0.f;
    const float hSize122=echo?heightAt(beat.hero,hx122,hy122):0.f;
    struct FinishActor122{int slot;float depth;};
    std::array<FinishActor122,3> cast122{{{0,r.layerDistance(attacker)},{1,r.layerDistance(defender)},
                                         {2,echo?r.layerDistance(beat.hero):-1.f}}};
    std::stable_sort(cast122.begin(),cast122.end(),[](const FinishActor122& a,const FinishActor122& b){
        return a.depth>b.depth;
    });
    for(const auto& actor122:cast122){
        if(actor122.slot==0&&aSize>0.f){
            if(sword&&age<.67f){
                BladeMotion motion{beat.combo,0,false};
                motion.age=age<0?motion.contact()*attack:mix(motion.contact(),motion.length(),smooth(age/.66f));
                if(echo){
                    const int frame=age<0?0:age<.31f?beat.combo:4;
                    r.sprite(Picture::BladePoses,frame,ax,ay+aSize*.025f,aSize,facesLeft122,
                        (facesLeft122?-1.f:1.f)*(age<0?-4.f:4.f),.60f);
                }else drawBladeMotion(r,ax,ay,aSize,motion,facesLeft122);
            }else if(parry&&age<.53f){
                const int frame=age<0?0:age<.17f?1:2;
                r.sprite(Picture::DefensePoses,frame,ax,ay+aSize*.058f,aSize*1.05f,facesLeft122,
                         (facesLeft122?1.f:-1.f)*recoil*3.f);
            }else{
                r.sprite(Picture::Hero,!sword&&!parry&&age<.46f?4:0,ax,ay,aSize,facesLeft122,
                         (facesLeft122?1.f:-1.f)*rest*3.f,echo?(1.f-rest)*.54f:1.f);
            }
        }else if(actor122.slot==1&&bSize>0.f){
            if(age<.52f)r.sprite(age<0?Picture::ArchiveStrike:Picture::ArchiveCaptain,0,bx,
                by+std::sin(recoil*PI)*bSize*.045f,bSize,!facesLeft122,
                (facesLeft122?-1.f:1.f)*mix(-attack*5.f,14.f*recoil,smooth((age+.07f)/.13f)));
            else{
                const float settle122=smooth((age-.52f)/.34f);
                const float knee122=std::sin(settle122*PI);
                r.plantedCel(Picture::LastWatchLowered,0,bx,by,bSize*(.93f+std::sin(age*3.4f)*.008f),
                             !facesLeft122,0.f,-.078f*(1.f-rest),.035f*knee122);
            }
        }else if(actor122.slot==2&&hSize122>0.f){
            // A translucent echo may cross behind the living hero; don't
            // hide the hero merely because they share the same screen x.
            r.sprite(Picture::Hero,0,hx122,hy122,hSize122,hx122>bx,0,.90f);
        }
    }
}
inline void contactShadow(Renderer& r,float x,float foot,float height,float strength=1.f,float lift=0.f){
    const V tone=rgb(24,29,48);
    const float width=height*(.154f+.042f*lift),depth=height*(.044f+.017f*lift);
    const float fade=strength*(1-.61f*lift);
    r.ellipse(x,foot+height*.007f,width*1.27f,depth*1.31f,tone,fade*.23f);
    r.ellipse(x,foot+height*.006f,width,depth,tone,fade*.39f);
}
inline void person2D(Renderer& r,float x,float foot,float pixelsPerUnit,int style,float clock,float gait,float pose,
                     bool reverse,bool mirror,bool glide,bool climb,float opacity=1.f,bool shadow=true){
    float height=castHeight(pixelsPerUnit,style);
    if(shadow&&!glide&&!climb)contactShadow(r,x,foot,height,opacity);
    float stride=std::sin(gait);
    const bool walking=gait!=0;
    float breathing=std::sin(clock*2*PI/2.5f)*.0077f;
    float swing=walking?stride*1.9f:breathing*29;
    float y=foot-(walking?std::abs(stride)*height*.021f:0.f);
    height*=1+breathing;
    if(style==0){
        if(!glide&&(climb||(walking&&!reverse&&pose<=0))){
            r.sprite(Picture::ExpeditionHero,climb?2:0,x,y,height*(climb?1.09f:.94f),mirror,swing,opacity);
            return;
        }
        int frame=reverse?1:0;
        if(walking)frame=reverse?(stride>0?2:3):0;
        if(climb){frame=stride>=0?2:3;swing=reverse?2.f:-3.f;}
        if(pose>0) {frame=4;swing=-5.f+(1-pose/.30f)*10;}
        if(glide){frame=5; height*=1.12f; y+=height*.03f;swing=stride*3.3f;}
        r.sprite(Picture::Hero,frame,x,y,height,mirror,swing,opacity);
        return;
    }
    if(style==1){
        // Shore encounters, station previews, map cast and archive companion.
        const Picture linSheet=reverse?(mirror?Picture::PearlBackLeft:Picture::PearlBackRight):
            (mirror?Picture::PearlFrontRight:Picture::PearlFront);
        const int linStep=walking?1+(int(std::floor(std::abs(gait)*2.f/PI))%4):0;
        r.sprite(linSheet,linStep,x,foot,height,false,walking?0.f:swing,opacity);
        return;
    }
    const float castFoot=(glide||climb)?y:foot;
    if(style==8){r.sprite(Picture::Extra,0,x,castFoot,height,mirror,swing,opacity);return;}
    const int cell=style==9?8:style;
    r.sprite(Picture::Cast,cell,x,castFoot,height,mirror,swing,opacity);
}
inline void station2D(Renderer& r,float x,float y,float size,V signal,bool gate){
    if(gate){
        Cutout d(r,x,y-95*size,size);
        d.p("M -64 99 L -64 26 L -52 15 L 54 15 L 65 26 L 65 100 L 52 108 L -53 107 Z",rgb(73,99,121),2.25f);
        d.p("M -50 97 L -50 29 L -12 31 L -4 42 L -4 92 L -14 100 Z M 7 42 L 14 31 L 49 30 L 49 96 L 11 102 L 7 95 Z",rgb(108,135,144),1.7f);
        d.p("M 0 28 L 0 96 M -38 51 L -19 64 M 22 64 L 38 51",clear,3.1f,signal);
        d.e(0,55,14,9,signal,.15f);
    }else{
        r.sprite(Picture::Scenery,7,x,y,size*48);
        r.ellipse(x,y-size*30,size*13,size*6,signal,.32f);
    }
}
inline void drawDawnWatchPavilion(Renderer& r,float x,float y,float pix,int choice,float clock){
    const V ink=rgb(27,35,60),steel=rgb(87,109,143),light=rgb(157,180,201);
    const V tint=choice==2?dawnAllocationTint(choice):rgb(226,166,113);
    const float glow=choice==2?.85f+.13f*std::sin(clock*2.1f):.30f;
    r.ellipse(x,y,pix*3.04f,pix*.45f,ink,.47f);
    Cutout d(r,x,y,pix*.060f);
    d.p("M -43 -4 L 40 -4 L 47 4 L -49 4 Z",rgb(55,66,94),1.5f,ink);
    d.p("M -38 -5 L -38 -45 L 33 -52 L 39 -42 L 38 -5 Z",rgb(52,65,96),2.1f,ink);
    d.p("M -29 -8 L -29 -39 L 25 -44 L 27 -8 Z",rgb(28,45,73),1.65f,ink);
    d.p("M -12 -7 L -12 -33 L 20 -36 L 22 -9 Z",rgb(12,30,52),1.2f,steel);
    d.p("M -41 -48 L -34 -58 L 31 -63 L 47 -50 L 37 -43 Z",rgb(107,124,160),2.3f,ink);
    d.p("M -41 -48 L 47 -50 L 37 -43 L -41 -43 Z",rgb(56,73,104),1.65f,ink);
    d.p("M -36 -52 L 29 -58 L 39 -52",clear,1.25f,light);
    d.p("M -36 -43 L -31 -43 L -31 -4 L -36 -4 Z M 31 -44 L 36 -44 L 36 -4 L 31 -4 Z",steel,1.5f,ink);
    d.p("M -41 -17 L -22 -18 L -22 -13 L -41 -12 Z",steel,1.3f,ink);
    d.p("M -23 -34 L -23 -27 L -16 -28 L -16 -35 Z",light,1.2f,ink);
    d.p("M 16 -62 L 16 -76 L 22 -79 M 11 -73 L 20 -73",clear,1.8f,ink);
    // The lee side is for the watchkeeper's oiled cape and punch cards;
    // leave the receiver, speech curve and antenna on the right uncovered.
    d.p("M -38 -42 L -34 -48 L 32 -51 L 37 -45 L 33 -42 L -31 -40 Z",rgb(126,83,65),1.2f,ink);
    d.p("M -36 -44 L 34 -47 M -36 -41 L 34 -44",clear,1.34f,rgb(213,164,102));
    d.p("M -33 -39 L -29 -40 L -28 -10 L -33 -7 Z M 27 -41 L 31 -42 L 32 -8 L 28 -9 Z",rgb(119,88,74),1.f,ink);
    d.p("M -27 -37 L -14 -38 L -14 -27 L -27 -26 Z",rgb(76,57,54),1.4f,ink);
    d.p("M -25 -35 L -22 -35 L -22 -29 L -25 -28 Z M -20 -36 L -16 -36 L -16 -31 L -20 -30 Z",rgb(209,189,148),.65f,ink);
    d.p("M -24 -25 L -20 -26 L -15 -21 L -13 -12 L -17 -13 L -17 -7 L -27 -7 L -26 -13 L -30 -11 L -29 -19 Z",rgb(173,111,67),1.12f,ink);
    d.p("M -25 -24 L -21 -21 L -18 -24 M -21 -21 L -22 -10 M -27 -14 L -24 -15 M -18 -14 L -15 -15",clear,1.02f,rgb(236,178,108));
    d.e(22,-79,7,4,tint,glow*.29f);
    d.e(22,-79,2,1.6f,tint,glow);
    for(int row=0;row<2;row++)for(int n=0;n<9;n++){
        d.e(-8+n*3.f,-30+row*4.f-n*.20f,1.f,.81f,tint,glow);
    }
    d.p("M -9 -21 L -4 -21 L -1 -23 L 4 -21 L 8 -19 L 11 -22 L 17 -22",clear,1.55f,tint,glow);
}
inline bool canvasPoint(Renderer& r,V at,float& x,float& y,float& pixels){
    float x2,y2;
    if(!r.project(at,x,y)||!r.project(at+V{0,1,0},x2,y2))return false;
    pixels=std::max(.5f,y-y2);
    return true;
}
inline void spellStroke(Renderer& r,V origin,float radius,int count,V shade,float opacity,bool ticks,int groundChapter=0){
    float prevX=0,prevY=0;bool prev=false;
    for(int i=0;i<=count;i++){
        float a=2*PI*i/count;
        float x,y;
        const V radial{std::sin(a),0,std::cos(a)};
        auto point=[&](float distance,float lift){
            V p=origin+radial*distance;
            p.y=(groundChapter?floorAt(groundChapter,p.x,p.z):origin.y)+lift;
            return p;
        };
        bool found=r.project(point(radius,.055f),x,y);
        if(prev&&found){
            r.line(prevX,prevY,x,y,shade,opacity*.17f,8);
            r.line(prevX,prevY,x,y,shade,opacity,2.1f);
        }
        if(ticks&&found&&i%3==0){
            float tx,ty;
            if(r.project(point(radius*.86f,.06f),tx,ty))
                r.line(x,y,tx,ty,shade,opacity,1.45f);
        }
        prev=found;
        if(found){prevX=x;prevY=y;}
    }
}
// Open brass brackets on the ground mark the usable span, not a second
// objective. They follow the local floor and remain broken when out of reach.
inline void rescueBrackets106(Renderer& r,V center106,float rad106,V tint106,bool held106){
    constexpr int count106=24;
    std::array<D2D1_POINT_2F,count106> ring106{};
    std::array<bool,count106> clear106{};
    for(int n106=0;n106<count106;++n106){
        const float angle106=(2.f*PI/count106)*float(n106);
        V p106=center106+V{std::sin(angle106)*rad106,0,std::cos(angle106)*rad106};
        p106.y=floorAt(3,p106.x,p106.z)+.085f;
        auto& spot106=ring106[n106];
        clear106[n106]=r.project(p106,spot106.x,spot106.y)&&!r.groundOccludes(p106,.09f);
    }
    for(int n106=0;n106<count106;++n106){
        const int next106=(n106+1)%count106;
        if(!clear106[n106]||!clear106[next106])continue;
        const auto a106=ring106[n106],b106=ring106[next106];
        const float end106=held106?.94f:.52f;
        const bool accent106=n106%3==0;
        r.line(a106.x,a106.y,mix(a106.x,b106.x,end106),mix(a106.y,b106.y,end106),
               tint106,held106?.73f:.52f,accent106?2.45f:1.25f);
        if(accent106)r.circle(a106.x,a106.y,held106?2.55f:1.88f,tint106,.91f,held106);
    }
}
inline void prismBeam(Renderer& r,V origin,float bearing,V tint,float opacity,bool fired,bool dashed){
    const V aim{std::sin(bearing),0,std::cos(bearing)},right{aim.z,0,-aim.x};
    auto mark=[&](float forward,float crosswise,float& x,float& y){
        const V p=origin+aim*forward+right*crosswise;
        return r.project({p.x,floorAt(3,p.x,p.z)+.10f,p.z},x,y);
    };
    const int steps=int(std::ceil(DawnScanReach));
    const float edgeWidth=fired?6.f:2.4f;
    for(float flank:{-DawnScanHalfWidth,DawnScanHalfWidth}){
        float lastX=0,lastY=0;bool previous=false;
        for(int i=0;i<=steps;i++){
            const float forward=i==steps?DawnScanReach:float(i);
            float x,y;bool visible=mark(forward,flank,x,y);
            if(visible&&previous&&(!dashed||fired||i%2||i==steps))
                r.line(lastX,lastY,x,y,tint,opacity,edgeWidth);
            previous=visible;if(visible){lastX=x;lastY=y;}
        }
    }
    for(int i=0;i<=steps;i++){
        const bool edge=i==0||i==steps;
        if(!edge&&dashed&&!fired&&i%3!=1)continue;
        const float forward=i==steps?DawnScanReach:float(i);
        float a,b,c,d;
        if(mark(forward,-DawnScanHalfWidth,a,b)&&mark(forward,DawnScanHalfWidth,c,d))
            r.line(a,b,c,d,tint,edge?opacity:opacity*(fired?.42f:.29f),edge?edgeWidth:(fired?11.f:2.f));
    }
}
inline void regulatorMarks(Renderer& r,V at,float angle,int pattern,V tint,float alpha,bool fired){
    if(pattern==DawnRing){
        spellStroke(r,at,DawnRingOuter,56,tint,alpha,true,3);
        spellStroke(r,at,DawnRingInner,26,rgb(116,236,219),alpha,false,3);
        return;
    }
    const auto lanes=dawnScanLayout(pattern);
    for(int lane=0;lane<lanes.count;lane++)
        prismBeam(r,at,angle+lanes.headings[lane],tint,alpha,fired,pattern==DawnReturnScan);
}

enum class RegulatorIris152{Unchanged,Closed,Exposed};

inline void drawRegulatorIris152(Renderer& r,float x,float foot,float pix,float sway,RegulatorIris152 iris,float opacity){
    // DawnProps cel 5 is trimmed to (1033,493)-(1510,991). The amber core
    // is at about (1266,704); use the cel's pivot, bob and sway, not the HUD.
    const float scale=pix*.01f;
    const auto body=D2D1::Matrix3x2F::Rotation(sway)*D2D1::Matrix3x2F::Translation(x,foot);
    static constexpr char leaf[]="M -69 -35 Q -52 -44 -35 -43 L -12 -39 L 9 -22 L 9 19 L -12 37 L -36 40 Q -55 41 -69 34 Z";
    static constexpr char bevel[]="M -56 -15 Q -49 -26 -34 -31 L -12 -30 L 1 -20 L -7 -12 L -32 -14 L -56 -4 Z";
    static constexpr char groove[]="M -50 12 L -31 21 L -14 19 L -6 13";
    for(float side:{-1.f,1.f}){
        // Same two pieces in both states. The hinge stays bolted; the leaf
        // folds down and out so the actual core is clear on the first open frame.
        r.transform(D2D1::Matrix3x2F::Rotation(iris==RegulatorIris152::Exposed?-102.f:0.f)*
            D2D1::Matrix3x2F::Scale(side*scale,scale)*
            D2D1::Matrix3x2F::Translation((side*.64f-.05f)*pix,-2.59f*pix)*body);
        r.shape(leaf,rgb(43,52,69),rgb(163,129,92),2.1f,opacity);
        r.shape(bevel,rgb(105,119,132),rgb(189,158,113),.95f,opacity*.90f);
        r.shape(groove,{-1,0,0},rgb(137,115,86),1.35f,opacity*.91f);
        r.circle(0,0,6.2f,rgb(83,63,52),opacity);
        r.circle(0,0,3.2f,rgb(197,167,116),opacity*.91f);
    }
    r.resetTransform();
}

inline void drawRegulatorBody(Renderer& r,float x,float y,float pix,float clock,bool overload,float charge,float opacity=1.f,
                              RegulatorIris152 iris=RegulatorIris152::Unchanged){
    const float height=pix*(overload?4.77f:4.50f),bob=std::sin(clock*3.1f)*pix*.11f;
    r.ellipse(x,y,pix*1.22f,pix*.34f,rgb(24,26,62),.55f*opacity);
    const float sway=std::sin(clock*(overload?3.15f:2.f))*(overload?3.f:2.f);
    const float foot=y-pix*.44f+bob;
    r.sprite(overload?Picture::RegulatorOverload:Picture::DawnProps,overload?0:5,x,foot,
        height,false,sway,opacity);
    if(!overload&&iris!=RegulatorIris152::Unchanged)drawRegulatorIris152(r,x,foot,pix,sway,iris,opacity);
    if(charge>0)r.ellipse(x,y-height*.66f,pix*.95f,pix*.52f,rgb(255,170,141),.27f*opacity);
}
inline void captainMarks(Renderer& r,V at,float angle,int pattern,V tint,float alpha,bool fired){
    const float outside=pattern==4?5.7f:pattern==5?10.5f:8.8f;
    const float inside=pattern==6?2.5f:0.f;
    auto point=[&](float a,float radius,float& x,float& y){
        V p=at+V{std::sin(angle+a)*radius,0,std::cos(angle+a)*radius};
        return r.project({p.x,floorAt(4,p.x,p.z)+.10f,p.z},x,y);
    };
    auto sector=[&](float start,float end){
        const int count=26;
        for(int i=1;i<=count;i++){
            const float a=mix(start,end,float(i-1)/count),b=mix(start,end,float(i)/count);
            for(float radius:{inside,outside}){
                if(radius==0)continue;
                float x,y,xx,yy;
                if(point(a,radius,x,y)&&point(b,radius,xx,yy)){
                    r.line(x,y,xx,yy,tint,alpha*.24f,fired?17.f:8.f);
                    r.line(x,y,xx,yy,tint,alpha,fired?5.f:2.f);
                }
            }
        }
        if(pattern!=4)for(float a:{start,end}){
            float x,y,xx,yy;
            if(point(a,inside,x,y)&&point(a,outside,xx,yy))r.line(x,y,xx,yy,tint,alpha,fired?7.f:2.4f);
        }
    };
    if(pattern==4)sector(-PI,PI);
    else if(pattern==5)sector(-.37f,.37f);
    else {sector(-2.74f,-.31f);sector(.31f,2.74f);}
}
inline void bridgeMarks(Renderer& r,V origin,float bearing,int pattern,bool echo,V tint,float alpha){
    const V north{std::sin(bearing),0,std::cos(bearing)},east{north.z,0,-north.x};
    const auto edge=[&](V from,V to,float opacity){
        float x,y,xx,yy;
        if(r.project(from+V{0,.12f,0},x,y)&&r.project(to+V{0,.12f,0},xx,yy)){
            r.line(x,y,xx,yy,tint,alpha*opacity*.19f,4.8f);
            r.line(x,y,xx,yy,tint,alpha*opacity,2.0f);
        }
    };
    if(pattern==BridgeLunge){
        // bridgeThreat includes a short strip behind the attack origin.
        const V start=origin-north*.30f,endpoint=origin+north*BridgeLungeRange;
        for(float side:{-BridgeLungeWidth,BridgeLungeWidth})edge(start+east*side,endpoint+east*side,1);
        edge(start-east*BridgeLungeWidth,start+east*BridgeLungeWidth,.92f);
        edge(endpoint-east*BridgeLungeWidth,endpoint+east*BridgeLungeWidth,.92f);
        for(float gap:{2.25f,4.75f,7.25f}){
            const V tip=origin+north*gap;
            for(float side:{-.65f,.65f})edge(tip-north*.54f+east*side,tip,.78f);
        }
        return;
    }
    const float radius=echo?BridgeEchoRange:BridgeSweepRange,angle=echo?BridgeEchoArc:BridgeSweepArc;
    const auto point=[&](float offset,float distance){
        return origin+V{std::sin(bearing+offset)*distance,0,std::cos(bearing+offset)*distance};
    };
    // The inner disk in bridgeThreat applies at every bearing.
    constexpr float inner=.25f;
    for(float side:{-angle,angle})edge(point(side,inner),point(side,radius),.66f);
    for(int i=0;i<12;i++){
        const float a=mix(angle,2*PI-angle,i/12.f),b=mix(angle,2*PI-angle,(i+1)/12.f);
        edge(point(a,inner),point(b,inner),.66f);
    }
    for(int i=0;i<18;i++){
        if(echo&&i%3==1)continue;
        const V from=point(mix(-angle,angle,i/18.f),radius),to=point(mix(-angle,angle,(i+1)/18.f),radius);
        edge(from,to,.96f);
    }
}
enum class WarningShape{Thrust,Sweep,Echo};

inline void warningSymbol(Renderer& r,float x,float y,float size,WarningShape shape,float alpha=1){
    const V light=rgb(251,249,230),dark=rgb(16,24,43);
    const V rim=shape==WarningShape::Echo?rgb(151,216,255):
        (shape==WarningShape::Thrust?rgb(255,146,132):rgb(226,193,255));
    r.ellipse(x,y,size*1.13f,size*1.13f,dark,alpha*.98f);
    r.ellipse(x,y,size*1.08f,size*1.08f,rim,alpha*.90f,false);
    const float weight=std::max(2.f,size*.15f);
    const auto stroke=[&](float ax,float ay,float bx,float by){
        r.line(x+ax*size,y+ay*size,x+bx*size,y+by*size,light,alpha,weight);
    };
    if(shape==WarningShape::Thrust){
        stroke(0,-.69f,-.59f,.48f);
        stroke(-.59f,.48f,.59f,.48f);
        stroke(.59f,.48f,0,-.69f);
    }else if(shape==WarningShape::Echo){
        r.ellipse(x,y,size*.65f,size*.65f,light,alpha,false);
        stroke(0,0,0,-.42f);
        stroke(0,0,.36f,.16f);
    }else{
        for(float base:{.03f,.49f})for(int i=0;i<8;i++){
            const float a=mix(-.98f,.98f,i/8.f),b=mix(-.98f,.98f,(i+1)/8.f);
            stroke(.86f*std::sin(a),base-.53f*std::cos(a),.86f*std::sin(b),base-.53f*std::cos(b));
        }
    }
}
inline void warningAt(Renderer& r,V origin,float bearing,float advance,WarningShape shape,float alpha){
    const V point=origin+V{std::sin(bearing)*advance,.16f,std::cos(bearing)*advance};
    float x,y;
    if(r.project(point,x,y))warningSymbol(r,x,y,std::clamp(r.height*.017f,10.f,20.f),shape,alpha);
}
inline void drawCombatContacts(Renderer& r,const Game& g,bool fullFx){
    for(const auto& mark:g.combatContacts){
        const float left=mark.remaining(g.time);
        if(!mark.serial||left<=0.f||g.time<mark.time)continue;
        float x,y,pixels;
        if(!canvasPoint(r,mark.at,x,y,pixels)||x<0.f||y<0.f||x>=float(r.width)||y>=float(r.height))continue;
        float tipX,tipY;
        float dx=0.f,dy=0.f;
        if(r.project(mark.at+mark.direction*.45f,tipX,tipY)){dx=tipX-x;dy=tipY-y;}
        const float projected=std::hypot(dx,dy);
        if(projected>.5f){dx/=projected;dy/=projected;}
        else{
            dx=mark.direction.x*std::cos(g.yaw)-mark.direction.z*std::sin(g.yaw);
            dy=-mark.direction.x*std::sin(g.yaw)-mark.direction.z*std::cos(g.yaw);
        }
        const float age=sat(1.f-left/mark.duration);
        const float spread=1.f-(1.f-age)*(1.f-age);
        const bool return111=mark.kind==CombatKind::Hit&&mark.source==CombatSource::Parry&&mark.damage>0.f;
        const float send111=return111?mix(.27f,1.f,smooth((g.time-mark.time-.032f)/.055f)):1.f;
        const float opacity=(1.f-smooth((age-.16f)/.84f))*send111;
        const bool ally=mark.source==CombatSource::Support;
        const float radius=std::clamp(pixels*.28f,8.f,std::max(9.f,float(r.height)*.039f))*(ally?.76f:1.f);
        const float weight=std::clamp(radius*.105f,1.35f,3.15f);
        const V shieldTint=rgb(132,247,212),amber=rgb(255,210,121),ice=rgb(194,181,255);
        // Local u follows the projected strike. Local v crosses the contact plane.
        const auto stroke=[&](float u,float v,float endU,float endV,V tone,float width=1.f){
            const float ax=x+radius*(u*dx-v*dy),ay=y+radius*(u*dy+v*dx);
            const float bx=x+radius*(endU*dx-endV*dy),by=y+radius*(endU*dy+endV*dx);
            const float lineWeight=weight*width;
            r.line(ax,ay,bx,by,rgb(22,30,47),opacity*.64f,lineWeight+1.7f);
            r.line(ax,ay,bx,by,tone,opacity,lineWeight);
        };
        const float reach=.54f+.56f*spread;
        switch(mark.kind){
        case CombatKind::Miss:{
            // Two separating wisps stay at the blade tip. No impact star or flash.
            const float lead=.51f*spread;
            for(float side:{-1.f,1.f}){
                const float gap=side*(.14f+.21f*spread);
                stroke(lead-.67f,gap*1.38f,lead,gap,rgb(158,187,201),.65f);
            }
            break;
        }
        case CombatKind::Hit:{
            const V accent=ally?shieldTint:mark.source==CombatSource::Echo?ice:
                mark.source==CombatSource::Pulse?rgb(126,224,255):amber;
            if(mark.source==CombatSource::Parry&&mark.damage>0.f){
                // Unlike the warm catch at the wrist, the returned stroke
                // blooms on the actual target. It opens with the counter cel.
                const float beat=smooth((age-.29f)/.42f);
                const float push=.22f+beat*.71f;
                const V glass=rgb(137,238,217),core=rgb(252,244,204);
                stroke(-.55f+beat*.29f,.05f,push,.05f,core,1.14f);
                for(float side:{-1.f,1.f}){
                    stroke(push-.44f,side*(.16f+.34f*beat),push,.05f,glass,1.12f);
                    if(fullFx&&beat>.015f){
                        const float tail=.48f+.72f*beat;
                        stroke(-.18f,side*tail*.53f,.14f+beat*.16f,side*tail,core,.69f);
                    }
                }
            }else if(ally){
                for(float side:{-1.f,1.f})stroke(-reach,side*.23f,.28f,side*.08f,accent);
            }else{
                stroke(-.53f,.19f,reach,-.43f,accent,1.19f);
                stroke(-.14f,-reach*.64f,.19f,reach*.77f,rgb(255,245,198),.93f);
                if(fullFx)stroke(.21f,.10f,reach*.72f,.42f,accent,.73f);
            }
            break;
        }
        case CombatKind::Blocked:
            for(float side:{-1.f,1.f}){
                stroke(-.14f,0.f,-.07f,side*.56f,ice,1.25f);
                stroke(-.07f,side*.56f,.27f,side*.92f,ice);
                stroke(-.33f-.22f*spread,side*.22f,-reach,side*.6f,rgb(165,203,255),.82f);
            }
            break;
        case CombatKind::Parry:{
            // A compact gold diamond buckles, then opens toward the attacker.
            // The two halves remain legible without sparks in reduced FX.
            const float pinch=smooth(age/.15f),open=smooth((age-.19f)/.53f);
            const float spreadAcross=(.45f+.24f*pinch+.36f*open);
            const float mid=.13f*pinch-.34f*open;
            for(float side:{-1.f,1.f}){
                const float v=side*spreadAcross,cut=side*open*.31f;
                stroke(mid-reach*.93f,cut,mid,v,amber,1.23f);
                stroke(mid,v,mid+reach*.78f,cut,amber,1.23f);
                if(fullFx){
                    const float lift=.29f+open*.68f;
                    stroke(mid-.18f-open*.40f,side*lift,mid-.72f-open*.64f,
                           side*(lift+.29f),rgb(255,228,154),.69f);
                }
            }
            stroke(mid-.52f-.82f*open,0.f,mid+.20f,0.f,rgb(255,248,205),1.27f);
            break;
        }
        case CombatKind::Absorb:{
            const float flex=.18f*std::sin(age*PI);
            for(float side:{-1.f,1.f}){
                stroke(flex,0.f,.13f+flex*.44f,side*.55f,shieldTint,1.21f);
                stroke(.13f+flex*.44f,side*.55f,.56f,side*.94f,shieldTint);
                stroke(-.36f+flex,0.f,-.17f,side*.62f,rgb(164,224,249),.81f);
            }
            break;
        }
        case CombatKind::Wound:{
            const V coral=rgb(255,117,97);
            stroke(-.64f+.43f*spread,.14f,.22f,-.14f,coral,1.32f);
            stroke(.22f,-.14f,.13f,.17f,coral,1.32f);
            stroke(.13f,.17f,reach,-.04f,coral,1.32f);
            for(float side:{-1.f,1.f}){
                stroke(reach-.44f,side*.29f,reach,-.04f,rgb(255,189,139),.91f);
                if(mark.shield>0.f)stroke(-.19f,side*reach*.57f,.16f,side*reach,shieldTint,.94f);
            }
            break;
        }
        }
        mark.drawPass=g.combatDrawPass;mark.drawSerial=mark.serial;
        mark.drawX=x;mark.drawY=y;mark.drawDX=dx;mark.drawDY=dy;
    }
}
inline void combat2D(Renderer& r,const Game& g,bool fullFx){
    if(g.bridge.echoTimer>0&&g.clearPath(g.bridge.echoOrigin,g.s.at)){
        const float beat=sat(1-g.bridge.echoTimer/BridgeEchoTime);
        bridgeMarks(r,g.bridge.echoOrigin,g.bridge.echoBearing,BridgeSweep,true,rgb(151,216,255),.47f+beat*.43f);
        warningAt(r,g.bridge.echoOrigin,g.bridge.echoBearing,BridgeEchoRange*.79f,WarningShape::Echo,.72f+beat*.28f);
    }
    for(const auto& e:g.enemies)if(e.hp>0&&e.charge>0&&e.stun<=0.f&&!g.shipGuardBehindDoor(e)&&
                                  g.clearPath(e.at,g.s.at)){
        if(e.echoWindup)warningAt(r,e.at,e.yaw,1.75f,WarningShape::Echo,.94f);
        if(e.id==BridgeGuardId){
            const bool ready=e.charge<=.20f;
            bridgeMarks(r,e.at,e.attackBearing,e.pattern,false,ready?rgb(255,226,134):rgb(248,129,119),ready?1.f:.71f);
            const bool thrust=e.pattern==BridgeLunge;
            warningAt(r,e.at,e.attackBearing,thrust?BridgeLungeRange*.64f:BridgeSweepRange*.65f,
                thrust?WarningShape::Thrust:WarningShape::Sweep,.96f);
        }else if(e.id==RiftKeeperId&&!e.clockRing){
            const V tint=e.charge<.23f?rgb(255,210,112):rgb(239,143,126);
            float px=0,py=0;bool prior=false;
            for(int i=0;i<=24;i++){
                const float a=e.attackBearing+mix(-.95f,.95f,i/24.f);
                const float x=e.at.x+std::sin(a)*RiftSweepReach,z=e.at.z+std::cos(a)*RiftSweepReach;
                float sx,sy;const bool visible=r.project({x,surface(x,z)+.15f,z},sx,sy);
                if(visible&&prior)r.line(px,py,sx,sy,tint,.87f,2.3f);
                if(visible&&(i==0||i==24)){
                    float cx,cy;if(r.project(e.at+V{0,.12f,0},cx,cy))r.line(cx,cy,sx,sy,tint,.67f,1.6f);
                }
                if(visible){px=sx;py=sy;}prior=visible;
            }
        }else if(e.id==DefenseDummyId){
            const bool ready=e.charge<=(e.clockRing?.145f:.26f);
            const V tint=ready?rgb(255,219,133):rgb(213,140,244);
            const float outer=e.clockRing?8.25f:3.23f;
            const float inner=e.clockRing?1.84f:.92f;
            spellStroke(r,e.at,outer,40,tint,ready?.97f:.64f,true);
            spellStroke(r,e.at,mix(inner,outer,sat(e.charge/e.warning)),32,tint,ready?.97f:.58f,false);
            if(e.clockRing)spellStroke(r,e.at,inner,22,rgb(133,231,212),.60f,true);
        }else if(e.id==CaptainId){
            const bool parry=e.pattern==4&&e.charge<=.23f;
            captainMarks(r,e.at,e.attackBearing,e.pattern,parry?rgb(255,225,138):rgb(247,130,171),parry?1.f:.68f,false);
            warningAt(r,e.at,e.attackBearing,3.f,e.pattern==5?WarningShape::Thrust:WarningShape::Sweep,.93f);
        }else if(e.id==RegulatorId){
            const float glow=.52f+.40f*(1-sat(e.charge/e.warning));
            regulatorMarks(r,e.at,e.attackBearing,e.pattern,rgb(255,168,112),glow,false);
            warningAt(r,e.at,e.attackBearing,e.pattern==DawnRing?5.f:7.f,
                e.pattern==DawnRing?WarningShape::Sweep:WarningShape::Thrust,.92f);
            if(e.pattern==DawnTripleScan)
                regulatorMarks(r,e.at,e.attackBearing,DawnReturnScan,rgb(131,214,255),.51f,false);
        }else if(e.clockRing){
            spellStroke(r,e.at,8.25f,64,rgb(249,117,133),.91f,true);
            spellStroke(r,e.at,2.05f,32,rgb(132,231,207),.95f,false);
            spellStroke(r,e.at,mix(8.25f,2.05f,sat(e.charge/1.24f)),48,rgb(239,128,146),.68f,false);
        }else if(e.echoWindup){
            // Echo lures lock the facing, but point-blank contact still hits from behind.
            constexpr float halfArc=1.12f, contact=.24f, reach=2.73f+.5f;
            const V tint=rgb(235,123,124);
            float px=0,py=0;bool prior=false;
            const auto mark=[&](float offset,float radius){
                const float a=e.yaw+offset;
                float x,y;
                const bool visible=r.project(e.at+V{std::sin(a)*radius,.055f,std::cos(a)*radius},x,y);
                if(visible&&prior){
                    r.line(px,py,x,y,tint,.15f,8);
                    r.line(px,py,x,y,tint,.89f,2.1f);
                }
                if(visible){px=x;py=y;}
                prior=visible;
            };
            mark(-halfArc,contact);
            for(int i=0;i<=20;i++)mark(mix(-halfArc,halfArc,i/20.f),reach);
            for(int i=0;i<=10;i++)mark(mix(halfArc,2*PI-halfArc,i/10.f),contact);
        }else spellStroke(r,e.at,e.boss?4.55f:3.23f,32,rgb(235,123,124),.89f,false);
    }
    if(g.s.chapter==3&&g.regulator.echoTimer>0&&g.clearPath(g.regulator.echoOrigin,g.s.at)){
        regulatorMarks(r,g.regulator.echoOrigin,g.regulator.echoBearing,DawnReturnScan,rgb(131,214,255),
            .89f+.11f*std::sin(g.regulator.echoTimer*27.f),false);
        spellStroke(r,g.regulator.echoOrigin,.82f,18,rgb(152,227,255),.81f,true);
        warningAt(r,g.regulator.echoOrigin,g.regulator.echoBearing,5.f,WarningShape::Echo,.96f);
    }
    for(auto c:g.slashes){
        if(c.phase==21||c.phase==22||c.phase==24){
            const bool echo=c.phase==24;
            bridgeMarks(r,c.at,c.yaw,c.phase==22?BridgeLunge:BridgeSweep,echo,
                echo?rgb(156,226,255):rgb(254,213,145),sat(c.life/.42f));
            continue;
        }
        if(c.phase>=17){
            captainMarks(r,c.at,c.yaw,c.phase-13,rgb(255,189,127),sat(c.life/.49f),true);
            continue;
        }
        if(c.phase>=10){
            regulatorMarks(r,c.at,c.yaw,c.phase-9,c.phase==9+DawnReturnScan?rgb(155,233,255):rgb(255,182,141),
                sat(c.life/.55f),true);
            continue;
        }
        if(c.phase==6){
            float phase=1-c.life/.85f,radius=1.0f+7.8f*smooth(phase*1.4f);
            V gold=rgb(247,184,93);float visible=sat(c.life*2.35f);
            spellStroke(r,c.at,radius,54,gold,visible,true);
            spellStroke(r,c.at,radius*.73f,36,rgb(255,231,149),visible*.9f,false);
            continue;
        }
        if(c.phase==5){spellStroke(r,c.at+V{0,.52f,0},1.55f,26,rgb(126,226,198),c.life/.30f,false);continue;}
        if(c.phase==8||c.phase==9){
            const bool hostile=c.phase==8;
            float elapsed=1.f-c.life/(hostile?.62f:.43f);
            const V tint=hostile?rgb(255,114,138):rgb(137,248,222);
            const float radius=mix(hostile?2.05f:.6f,hostile?8.25f:4.7f,smooth(elapsed));
            spellStroke(r,c.at+V{0,.15f,0},radius,48,tint,1-elapsed,true);
            if(fullFx){
                spellStroke(r,c.at+V{0,.24f,0},radius*.88f,40,tint,(1-elapsed)*.48f,false);
            }
            continue;
        }
        float phase=1-c.life/.30f;
        float angle=c.yaw+(c.phase==2?-1.f:1.f)*(phase-.48f)*1.77f;
        const float rad=c.phase==3?3.7f:2.75f;
        V glow=c.phase==7?rgb(188,158,255):c.phase==4?rgb(249,121,111):c.phase==3?rgb(245,191,111):rgb(131,234,222);
        float oldX=0,oldY=0;bool prior=false;
        for(int i=0;i<=20;i++){
            float t=i/20.f,a=angle+(t-.5f)*2.48f,localRad=rad+std::sin(t*PI)*.26f;
            float x,y;
            bool visible=r.project(c.at+V{std::sin(a)*localRad,1.02f+std::sin(a-angle)*.66f,std::cos(a)*localRad},x,y);
            float fade=sat(c.life*4.7f)*std::sin(t*PI);
            if(c.missed)fade*=.43f*sat(1.f-phase*1.46f);
            if(prior&&visible){
                if(fullFx&&!c.missed)r.line(oldX,oldY,x,y,glow,fade*.34f,std::max(1.f,25*fade));
                r.line(oldX,oldY,x,y,glow,fade,std::max(1.f,11*fade));
                r.line(oldX,oldY,x,y,rgb(253,251,232),fade,std::max(1.f,3.2f*fade));
            }
            prior=visible;if(visible){oldX=x;oldY=y;}
        }
    }
    if(!fullFx)return;
    for(auto p:g.effects){
        float x,y,pix;
        if(!canvasPoint(r,p.at,x,y,pix))continue;
        float strength=sat(p.life/p.maxLife),size=std::clamp(pix*p.size,1.15f,10.f);
        r.ellipse(x,y,size*2.1f,size*2.1f,p.color,strength*.19f);
        Cutout d(r,x,y,size*.16f);
        d.p("M 0 -8 L 4 0 L 0 8 L -4 0 Z",mix(p.color,rgb(255,253,216),.37f),0,sketch,strength);
    }
}
template<class Circuit>
inline void drawCircuitArcs(Renderer& r,const Circuit& circuit,float clock,int echoIndex){
    for(int index=1;index<int(circuit.from.size());index++){
        const int from=circuit.from[index];
        if(from<0)continue;
        const V a=circuit.points[from]+V{0,.77f,0},b=circuit.points[index]+V{0,.77f,0};
        const V rayColor=from==echoIndex||index==echoIndex?rgb(215,175,255):rgb(140,248,216);
        float px=0,py=0;bool had=false;
        for(int i=0;i<=12;i++){
            const float t=i/12.f;
            V at=mix(a,b,t);
            at.y+=std::sin(PI*t)*(.23f+.11f*std::sin(clock*15+t*31+index));
            float x,y;
            const bool found=r.project(at,x,y);
            if(found&&had){
                r.line(px,py,x,y,rayColor,.25f,9);
                r.line(px,py,x,y,rayColor,.94f,2.4f);
            }
            if(found){px=x;py=y;}had=found;
        }
        const float offset=std::fmod(clock*1.45f+index*.19f,1.f);
        float x,y;
        if(r.project(mix(a,b,offset)+V{0,.24f,0},x,y))r.ellipse(x,y,6,4,rayColor,.71f);
    }
}
inline void drawArchiveDial(Renderer& r,float x,float y,float radius,float phase,float holdLeft){
    const V ring=rgb(47,58,95),edge=rgb(183,163,193),gold=rgb(255,211,127);
    const bool held=holdLeft>0;
    r.circle(x,y,radius,ring,.91f);r.circle(x,y,radius,edge,.72f,false);
    // Keep the exact gold interval visible between the coarse hour ticks.
    const float start=held?0.f:ArchiveDialOpen;
    const float finish=held?sat(holdLeft/ArchiveDialHold):ArchiveDialClose;
    for(int j=0;j<32;++j){
        const float a=2.f*PI*mix(start,finish,j/32.f),b=2.f*PI*mix(start,finish,(j+1)/32.f);
        const float rim=radius*1.08f;
        r.line(x+rim*std::sin(a),y-rim*std::cos(a),x+rim*std::sin(b),y-rim*std::cos(b),
               gold,.95f,std::max(1.8f,radius*.091f));
    }
    for(int i=0;i<24;i++){
        const float step=i/24.f,a=step*2.f*PI;
        const bool window=step>=ArchiveDialOpen&&step<ArchiveDialClose;
        const float inner=radius*(window?.77f:.87f),outer=radius*.96f;
        r.line(x+inner*std::sin(a),y-inner*std::cos(a),x+outer*std::sin(a),y-outer*std::cos(a),
            window?gold:edge,.94f,std::max(1.f,radius*(window?.069f:.035f)));
    }
    const float a=phase*2.f*PI,dx=std::sin(a),dy=-std::cos(a);
    r.line(x,y,x+dx*radius*.73f,y+dy*radius*.73f,held?gold:rgb(229,241,255),.97f,std::max(2.f,radius*.091f));
    r.circle(x,y,radius*.115f,held?gold:edge);
}
inline void drawArchiveMastPuzzles(Renderer& r,const Game& g){
    if(g.archiveMastActive(0)){
        const auto& posts=archiveEchoPosts();
        int recorded=0;
        if(g.trace.state==TraceState::Recording)for(const auto& footprint:g.trace.frames){
            if(onArchivePad(footprint.at,posts[recorded])&&++recorded==2)break;
        }
        for(int i=0;i<2;i++){
            const bool taken=(g.archiveMastReady(0)||g.trace.state==TraceState::Playing)&&g.archiveMast.echoSamples>i;
            const V hue=taken?rgb(139,248,210):recorded>i?rgb(250,197,116):ArchiveMastColors[0];
            const float alpha=taken?.97f:.60f;
            if(!r.drewArchiveMasts())spellStroke(r,posts[i]+V{0,.10f,0},1.18f,22,hue,alpha,true);
            if(r.groundOccludes(posts[i],.52f))continue;
            float x,y,pix;
            if(canvasPoint(r,posts[i]+V{0,.52f,0},x,y,pix)&&x>0&&x<r.width&&y>0&&y<r.height){
                const float size=std::clamp(pix*.31f,9.f,24.f);
                r.circle(x,y,size,rgb(28,52,82),.86f);
                r.circle(x,y,size,hue,alpha,false);
                r.write(i?L"2":L"1",x-size,y-size*.74f,2*size,2*size,1.04f*size,hue,true,true);
            }
        }
        float ax,ay,bx,by;
        if(!r.drewArchiveMasts()&&r.project(posts[0]+V{0,.15f,0},ax,ay)&&r.project(posts[1]+V{0,.15f,0},bx,by))
            for(int i=0;i<6;i++){
                const float t=i/6.f;
                r.line(mix(ax,bx,t),mix(ay,by,t),mix(ax,bx,t+.096f),mix(ay,by,t+.096f),ArchiveMastColors[0],.67f,2.f);
            }
    }
    if(!r.drewArchiveMasts()&&g.archiveMastActive(1)){
        const V pad=archiveClockPad();
        const bool ready=g.archiveMast.window(g.time);
        const V tint=ready?rgb(255,211,127):ArchiveMastColors[1];
        spellStroke(r,pad+V{0,.12f,0},1.55f,25,tint,ready?.95f:.65f,true);
    }
}
inline void drawArchiveConduits(Renderer& r,const Game& g,float clock,float latestProgress,int latestMast){
    const bool guide=(g.s.finalArc&ArchiveMasts)==ArchiveMasts&&!(g.s.finalArc&ArchiveDuel)&&latestProgress>=1.f;
    for(int branch=0;branch<2;branch++){
        if(!(g.s.finalArc&(branch?ArchiveEast:ArchiveWest)))continue;
        const V hue=ArchiveMastColors[branch];
        const float visible=branch==latestMast?latestProgress:1.f;
        V previous=archiveConduitPoint(branch,0.f)+V{0,.24f,0};
        if(!r.drewArchiveMasts())for(int i=1;i<=20;i++){
            const float end=std::min(i*.05f,visible);
            if(end<=(i-1)*.05f)break;
            const V point=archiveConduitPoint(branch,end)+V{0,.24f,0};
            float ax,ay,bx,by;
            if(r.project(previous,ax,ay)&&r.project(point,bx,by)&&
                std::max(ax,bx)>-25&&std::min(ax,bx)<r.width+25&&std::max(ay,by)>-25&&std::min(ay,by)<r.height+25){
                const float wave=.50f+.26f*std::sin(clock*4.f-i*.60f);
                r.line(ax,ay,bx,by,hue,.19f,5.f);
                r.line(ax,ay,bx,by,hue,wave,1.9f);
            }
            previous=point;
        }
        if(guide)for(float progress:{.1f,.29f,.48f,.64f,.8f}){
            const V base=archiveConduitPoint(branch,progress)+V{0,.31f,0};
            const V tip=archiveConduitPoint(branch,progress+.027f)+V{0,.31f,0};
            if(r.groundOccludes(base,.15f))continue;
            float ax,ay,bx,by;
            if(!r.project(base,ax,ay)||!r.project(tip,bx,by)||bx<0||bx>r.width||by<0||by>r.height)continue;
            const float length=std::hypot(bx-ax,by-ay);
            if(length<3.f)continue;
            const float size=std::clamp(length*.48f,3.f,7.f);
            const float dx=(bx-ax)*size/length,dy=(by-ay)*size/length;
            const float pulse=.67f+.27f*std::sin(clock*4.6f-progress*15.f);
            r.line(bx-dx-dy*.76f,by-dy+dx*.76f,bx,by,hue,pulse,2.1f);
            r.line(bx-dx+dy*.76f,by-dy-dx*.76f,bx,by,hue,pulse,2.1f);
        }
    }
}
inline void sideMarkers(Renderer& r,const Game& g,float clock,float allocationAge,float confluenceAge,int latestMast){
    if(g.inRift()&&g.riftStormActive()){
        const V center=riftField(g.time);
        const V teal=rgb(121,230,218),whiteGlass=rgb(212,249,239);
        for(int ring=0;ring<2;ring++){
            const float rad=ring==0?RiftFieldRadius:2.65f+.70f*std::sin(clock*2.f);
            float ox=0,oy=0;bool prior=false;
            for(int i=0;i<=36;i++){
                const float a=i*(2*PI/36)+clock*.54f;
                const float x=center.x+std::cos(a)*rad,z=center.z+std::sin(a)*rad;
                float sx,sy;const bool visible=r.project({x,surface(x,z)+.23f+ring*.32f,z},sx,sy);
                if(i%6!=0&&visible&&prior)r.line(ox,oy,sx,sy,ring?whiteGlass:teal,ring?.29f:.80f,ring?1.6f:2.7f);
                if(visible){ox=sx;oy=sy;}prior=visible;
            }
        }
    }
    if(g.drill.active){
        const V center=defenseFloor();
        spellStroke(r,center+V{0,.16f,0},5.25f,34,rgb(188,200,160),.29f,true);
    }
    if(g.nearHarbor()&&g.s.harborAccepted){
        if(!(g.s.harborMarks&HarborWindRead)){
            const V base=harborVent(),eye=harborWindEye();
            for(int i=0;i<3;i++){
                const float phase=std::fmod(clock*.36f+i/3.f,1.f);
                const V center=base+V{0,.32f+phase*10.7f,0};
                spellStroke(r,center,2.7f+phase*.7f,22,rgb(142,231,233),.37f*std::sin(phase*PI),true);
            }
            spellStroke(r,eye,2.26f,28,rgb(175,250,224),.81f,true);
            float x,y;
            if(r.project(eye,x,y))r.circle(x,y,5,rgb(191,249,235),.86f);
        }
        if(g.s.harborMarks&HarborLampLit){
            const V lamp=g.locate(harborStops()[1])+V{0,3.3f,0};
            const float direction=clock*.65f;
            const V target=lamp+V{std::cos(direction)*11.f,-1.4f,std::sin(direction)*11.f};
            float x,y,tx,ty;
            if(r.project(lamp,x,y)&&r.project(target,tx,ty)){
                r.line(x,y,tx,ty,rgb(255,205,113),.16f,15.f);
                r.line(x,y,tx,ty,rgb(255,221,156),.47f,3.2f);
            }
        }
    }
    if(g.s.chapter==4&&g.s.dispatchStage==DispatchFight){
        const auto& station=dispatchStops()[1];
        const V field{station.x,floorAt(4,station.x,station.z+4),station.z+4};
        const V shade=g.dispatchShielded()?rgb(194,150,251):rgb(255,211,140);
        spellStroke(r,field,7.3f,44,shade,.43f,true);
        spellStroke(r,field,6.9f+.12f*std::sin(clock*2.1f),40,shade,.24f,false);
    }
    if(g.s.chapter==4&&g.s.dispatchStage==DispatchDecode){
        const bool west=g.s.rescueRoute==1;
        const V receiver=dispatchPad(g.s.rescueRoute,1);
        const V violet=rgb(199,166,255),golden=rgb(255,211,140);
        if(west){
            const V origin=dispatchPad(1,0);
            const bool echo=g.dispatchEchoReady();
            spellStroke(r,origin,1.31f,28,violet,echo?.98f:.61f,true);
            spellStroke(r,receiver,1.31f,28,rgb(138,249,213),echo?.93f:.53f,true);
            if(echo){
                float x,y,tx,ty;
                if(r.project(origin+V{0,.24f,0},x,y)&&r.project(receiver+V{0,.24f,0},tx,ty)){
                    r.line(x,y,tx,ty,violet,.68f,2.8f);
                    const float seek=std::fmod(clock*1.4f,1.f);
                    r.circle(mix(x,tx,seek),mix(y,ty,seek),4,golden,.96f);
                }
            }
        }else{
            const bool lit=g.dispatch.clockReady();
            const V tint=lit?golden:rgb(133,172,255);
            spellStroke(r,receiver,1.29f,28,tint,lit?.96f:.65f,true);
            spellStroke(r,receiver,1.63f,28,tint,lit?.71f:.31f,false);
        }
    }
    if(g.rescue.active){
        const int route=g.s.rescueRoute;
        const V tint=route==1?rgb(144,235,208):rgb(246,198,128);
        const int firstLeg=g.s.rescueStage==1?std::max(0,g.rescue.leg-1):1;
        for(int leg=firstLeg;leg<4;leg++){
            const V start=rescuePoint(route,leg),end=rescuePoint(route,leg+1);
            for(int i=0;i<7;i++){
                V a=mix(start,end,i/7.f),b=mix(start,end,(i+.72f)/7.f);
                a.y=floorAt(3,a.x,a.z)+.20f;b.y=floorAt(3,b.x,b.z)+.20f;
                float x,y,xx,yy;
                if(r.project(a,x,y)&&r.project(b,xx,yy)){
                    const float pulse=.43f+.21f*std::sin(i*.85f+leg*1.9f-clock*3.25f);
                    r.line(x,y,xx,yy,tint,pulse,2.4f);
                }
            }
        }
        if(g.s.rescueStage==2){
            if(route==1)spellStroke(r,rescueEchoPlate(),1.61f,28,rgb(191,160,248),g.rescueEchoReady()?1.f:.54f,true);
            else{
                const V lamp=g.rescueClockReady()?rgb(255,222,143):rgb(139,180,238);
                spellStroke(r,rescueTerminal(route),1.65f,28,lamp,g.rescueClockReady()?.98f:.55f,true);
                const bool close106=g.rescueGateNearby();
                rescueBrackets106(r,rescueTerminal(route),RescueGateRange106,
                    close106?lamp:rgb(178,196,214),close106);
            }
        }
        if(g.rescue.ambush){
            const float age106=g.time-g.rescue.sharedAt106;
            const V hull106=g.rescue.at+V{0,1.72f,0};
            const bool within106=horizontal(g.s.at,g.rescue.at)<RescueLinkRange106;
            const V stream106=rgb(134,247,215);
            if(g.rescue.integrity<97.f&&horizontal(g.rescue.at,g.s.at)<22.f){
                const V shade106=g.shieldDelay>0.f?rgb(135,168,219):within106?stream106:rgb(255,205,139);
                rescueBrackets106(r,g.rescue.at,RescueLinkRange106,shade106,within106);
            }
            if(age106>=0.f&&age106<.72f&&g.rescue.gained106>0.f){
                const V start106=g.rescue.donor106+V{0,1.42f,0};
                // A short, tapering pulse from the launch point. The transfer
                // is never shown for a self-only shield or a denied input.
                for(int spark106=0;spark106<7;++spark106){
                    const float u106=(age106-.018f*float(spark106))/.46f;
                    if(u106<0.f||u106>1.f)continue;
                    const V p106=mix(start106,hull106,u106)+V{0,3.12f*u106*(1.f-u106),0};
                    float px106,py106;
                    if(!r.project(p106,px106,py106)||r.groundOccludes(p106,.09f))continue;
                    const float tail106=1.f-.126f*float(spark106);
                    r.circle(px106,py106,tail106*5.7f,stream106,tail106*.91f);
                }
            }
        }
    }
    if(g.s.chapter==2&&g.s.wellSeen&&horizontal(g.s.at,g.locate(wellStops()[0]))<43.f){
        const auto circuit=g.wellGrid();
        drawCircuitArcs(r,circuit,clock,4);
        if(g.s.wellMethod){
            const V at=g.locate(wellStops()[2]);
            const V tint=g.s.wellChoice==2?rgb(184,182,255):rgb(127,248,213);
            spellStroke(r,at,2.12f,34,tint,.45f+.18f*std::sin(clock*2.8f),true);
            if(g.s.wellChoice==1)spellStroke(r,at,3.2f+std::fmod(clock*.8f,1.1f),36,tint,.32f,false);
            if(g.s.wellChoice){
                float ax=0,ay=0;bool was=false;
                const int count=g.s.wellChoice==1?20:10;
                for(int i=0;i<=count;i++){
                    const float t=float(i)/count;
                    const float x=at.x+(g.s.wellChoice==1?t*12.f:-t*6.f);
                    const float z=at.z+std::sin(t*2.4f)*(g.s.wellChoice==1?4.2f:8.7f);
                    float bx,by;
                    const bool shown=r.project({x,surface(x,z)+.12f,z},bx,by);
                    if(shown&&was){
                        const float wave=.51f+.31f*std::sin(t*17-clock*4.2f);
                        r.line(ax,ay,bx,by,tint,wave*.39f,g.s.wellChoice==1?8.f:3.f);
                        r.line(ax,ay,bx,by,tint,wave*.63f,1.6f);
                    }
                    if(shown){ax=bx;ay=by;}was=shown;
                }
            }
        }
    }
    if(!g.rescue.active&&g.nearRegionalRelay(44.f)&&bit(g.s.relaySeen,g.s.chapter-3)){
        const bool dawn=g.s.chapter==3;
        drawCircuitArcs(r,g.regionalGrid(),clock,dawn?-1:2);
        if(dawn){
            const V tint=rgb(122,163,193);
            for(int i=0;i<18;i++){
                const float z=-19.f+i;
                float x,y,a,b;
                if(r.project(relayPoint(3,-14.2f,z)+V{0,.08f,0},x,y)&&
                   r.project(relayPoint(3,-14.2f,z+.85f)+V{0,.08f,0},a,b))
                    r.line(x,y,a,b,tint,.74f,3);
            }
            const V route=relayPoint(3,-14.2f,-10);
            spellStroke(r,route,1.35f,23,rgb(193,223,238),.72f,false);
        }
    }
    if(g.s.chapter==2&&g.tide.flight){
        for(int gate=g.tide.gate;gate<3;gate++){
            const V center=tideWind(gate);
            const bool active=gate==g.tide.gate;
            const V hue=active?rgb(101,246,223):rgb(118,169,213);
            const float amplitude=.89f+.10f*std::sin(clock*3.3f+gate);
            float px=0,py=0;bool drawn=false;
            for(int j=0;j<=40;j++){
                const float a=2*PI*j/40;
                float x,y;
                const bool point=r.project(center+V{0,2.65f*std::sin(a),2.61f*std::cos(a)},x,y);
                if(point&&drawn&&j%11!=0){
                    r.line(px,py,x,y,hue,active?.27f:.15f,active?9.f:5.f);
                    r.line(px,py,x,y,hue,amplitude*(active?1.f:.65f),active?2.6f:1.3f);
                }
                if(point){px=x;py=y;}drawn=point;
            }
            float x,y;
            if(r.project(center+V{0,3.3f,0},x,y)){
                r.circle(x,y,10,hue,.85f,false);
                r.write(std::to_wstring(gate+1),x-10,y-9,20,19,13,rgb(40,93,105),true,true);
            }
        }
    }
    if(g.s.chapter==4){
        const bool lit=(g.s.finalArc&ArchiveMasts)==ArchiveMasts&&(confluenceAge<0||confluenceAge>=ArchiveConfluenceOpen);
        drawArchiveConduits(r,g,clock,confluenceAge<0?1.f:archiveConfluenceFlow(confluenceAge),latestMast);
        drawArchiveMastPuzzles(r,g);
        for(float side:{-1.f,1.f}){
            for(int i=0;i<19;i++){
                const float z=-23.f+6.25f*i,x=side*4.25f;
                float px,py,scale;
                if(!canvasPoint(r,{x,floorAt(4,x,z),z},px,py,scale)||px<-25||px>r.width+25||py<-25||py>r.height+25)continue;
                const V hue=lit?rgb(249,204,137):rgb(150,165,223);
                r.line(px,py,px,py-scale*1.35f,rgb(62,55,89),1.f,std::max(2.f,scale*.09f));
                r.ellipse(px,py-scale*1.39f,scale*.31f,scale*.26f,hue,.24f+.10f*std::sin(clock*2.f-i*.39f));
                r.circle(px,py-scale*1.39f,scale*.093f,hue,1);
            }
        }
        const float gateAlpha=confluenceAge<0?(lit?0.f:1.f):1-smooth((confluenceAge-ArchiveConfluenceOpen)/.75f);
        if(gateAlpha>.001f){
            for(int i=-5;i<=5;i++){
                const float x=i*1.75f,z=ArchiveGateZ;
                float a,b,c,d;
                const V at{x,floorAt(4,x,z),z};
                if(r.project(at,a,b)&&r.project(at+V{0,2.85f,0},c,d)){
                    r.line(a,b,c,d,rgb(142,157,232),.18f*gateAlpha,9.f);
                    r.line(a,b,c,d,rgb(193,197,250),.64f*gateAlpha,1.5f);
                }
            }
        }
        return;
    }
    if(g.s.chapter==3){
        const auto& stations=dawnStations();
        const bool live=(g.s.dawn&DawnBothPumps)==DawnBothPumps;
        const int count=g.s.dawnChoice?DawnStationCount:30;
        for(int index=0;index<count;index++){
            const V at=stations[index];
            float x,y,pix;
            if(!canvasPoint(r,at,x,y,pix)||x< -32||x>float(r.width)+32||y< -32||y>float(r.height)+32)continue;
            const bool feed=at.z>4&&at.z<35&&((at.x<-9&&(g.s.dawn&DawnWest))||
                (at.x>6&&(g.s.dawn&DawnEast)));
            const float level=g.s.dawnChoice?dawnStationLevel(g.s.dawnChoice,index,allocationAge):1.f;
            const V tint=g.s.dawnChoice?(level>.17f?dawnAllocationTint(g.s.dawnChoice):rgb(229,142,89)):
                live||feed?rgb(116,226,246):rgb(255,200,145);
            const float undulate=.78f+.12f*std::sin(clock*1.5f+at.x*.37f);
            r.ellipse(x,y,pix*.57f,pix*.31f,tint,.20f*undulate*level);
            r.line(x,y,x,y-pix*.72f,rgb(53,58,92),.91f,std::max(1.3f,pix*.077f));
            r.ellipse(x,y-pix*.72f,pix*.24f,pix*.22f,tint,.25f*undulate*level);
            r.circle(x,y-pix*.72f,pix*.082f,tint,.42f+.55f*level);
        }
        for(int branch=0;branch<2;branch++){
            const bool powered=(g.s.dawn&(branch?DawnEast:DawnWest))!=0;
            if(!powered)continue;
            const V tint=dawnFeedTint(branch);
            const auto& trail=dawnFeedTrails()[branch];
            // The first west link is recessed in the terrain mesh.
            for(int step=branch==0?4:0;step<20;step++){
                float x=0,y=0,xx=0,yy=0;
                if(!r.project(trail[step],x,y)||!r.project(trail[step+1],xx,yy))continue;
                r.line(x,y,xx,yy,rgb(29,57,81),.60f,4.1f);
                r.line(x,y,xx,yy,tint,.78f,1.7f);
                const float flow=std::fmod(clock*.86f+1.f+(step/4)*.18f-(step%4)*.21f,1.f);
                r.ellipse(mix(x,xx,flow),mix(y,yy,flow),3.5f,1.7f,tint,.87f*std::sin(flow*PI));
            }
        }
        if(g.s.dawn&DawnLinked){
            const V plate{0,floorAt(3,0,86),86};
            spellStroke(r,plate,9.4f,50,rgb(145,126,201),.31f,true);
        }
        for(int i=0;i<2;i++){
            if(!(g.s.dawn&DawnPhase))break;
            const V p=dawnPrism(i);
            const bool lit=(g.s.dawn&(i?DawnPrismRight:DawnPrismLeft))!=0;
            const V tone=lit?rgb(95,246,210):rgb(213,170,255);
            spellStroke(r,p,1.50f,24,tone,lit?.95f:.75f,true);
            float x,y,pix;
            if(canvasPoint(r,p,x,y,pix)){
                r.line(x,y,x,y-pix*2.4f,tone,.47f,pix*.14f);
                r.ellipse(x,y-pix*2.3f,pix*.54f,pix*.51f,tone,.17f);
                r.circle(x,y-pix*2.3f,pix*.28f,tone,.93f);
            }
        }
        if(g.s.dawn&DawnLinked){
            const std::array<V,5> nodes={g.locate(dawnStops()[4]),V{-6,floorAt(3,-6,53),53},
                V{-3,floorAt(3,-3,62),62},V{0,floorAt(3,0,71),71},g.locate(dawnStops()[5])};
            for(size_t i=1;i<nodes.size();i++){
                float x,y,a,b;
                if(r.project(nodes[i-1]+V{0,.14f,0},x,y)&&r.project(nodes[i]+V{0,.14f,0},a,b)){
                    r.line(x,y,a,b,rgb(39,103,147),.70f,6);
                    r.line(x,y,a,b,rgb(136,232,250),.91f,2.3f);
                    const float t=std::fmod(clock*.68f+float(i)*.27f,1.f);
                    r.ellipse(mix(x,a,t),mix(y,b,t),5,3,rgb(206,249,253),.79f);
                }
            }
        }
        return;
    }
    if(g.s.chapter!=2)return;
    if(g.arena.active){
        const V center=g.locate(sideStops()[4]);
        spellStroke(r,center,15.5f,74,rgb(233,141,184),.69f,true);
    }
    if(!r.drewVaultInlays()&&!(g.s.side&VaultOpened))for(int i=0;i<2;i++){
        const V p=vaultPlate(i);
        const bool underfoot=g.onPlate(g.s.at,i);
        const bool echoContact=g.trace.state==TraceState::Playing&&g.onPlate(g.trace.at,i);
        const bool lit=underfoot||echoContact;
        const V color=underfoot?rgb(237,211,255):echoContact?rgb(92,209,251):rgb(120,96,184);
        spellStroke(r,p,1.35f,24,color,lit?.98f:.76f,true);
        spellStroke(r,p,.88f,16,mix(color,rgb(101,255,221),sat(g.plateSync/VaultHold)),lit?.93f:.59f,false);
        float x,y,pix;
        if(canvasPoint(r,p+V{0,.35f,0},x,y,pix)){
            r.ellipse(x,y,pix*.30f,pix*.18f,color,.85f);
            r.write(i?L"Ⅱ":L"Ⅰ",x-pix,y-pix*.52f,pix*2,pix,pix*.55f,lit?rgb(51,37,96):rgb(255,247,255),true,true);
        }
    }
    if(!g.trial.active)return;
    for(int i=g.trial.next;i<std::min(5,g.trial.next+2);i++){
        const bool current=i==g.trial.next;
        const V p=courseRing(i),color=current?rgb(84,246,222):rgb(137,191,178);
        spellStroke(r,p,2.65f,32,color,current?.91f:.42f,current);
        float x,y,pix;
        if(!canvasPoint(r,p,x,y,pix))continue;
        float lift=y-pix*2.3f;
        r.line(x,y,x,lift,color,current?.75f:.38f,pix*.086f);
        r.ellipse(x,lift,pix*.66f,pix*.64f,rgb(25,77,96),current?.81f:.50f);
        r.circle(x,lift,pix*.56f,color,current?.9f:.59f,false);
        const float pulse=(std::sin(clock*4.f)*.08f+.84f)*pix;
        if(current)r.circle(x,lift,pulse,color,.44f,false);
        r.write(std::to_wstring(i+1),x-pix,lift-pix*.37f,pix*2,pix,pix*.61f,rgb(231,251,248),true,true);
    }
}
inline void witnessRing(Renderer& r,V at,float radius,V color,float alpha,bool ticks){
    float x,y,x1,y1,x2,y2;
    if(!r.project(at,x,y)||!r.project(at+V{radius,0,0},x1,y1)||!r.project(at+V{0,0,radius},x2,y2)){
        spellStroke(r,at,radius,20,color,alpha,ticks);
        return;
    }
    const float rx=std::hypot(x1-x,x2-x),ry=std::hypot(y1-y,y2-y);
    r.ellipse(x,y,rx+1.7f,ry+1.4f,color,alpha*.26f,false);
    r.ellipse(x,y,rx,ry,color,alpha,false);
    if(ticks)for(int i=0;i<10;i++){
        const float angle=i*2*PI/10;
        const float dx=rx*std::cos(angle),dy=ry*std::sin(angle);
        r.line(x+dx*.88f,y+dy*.88f,x+dx,y+dy,color,alpha,1.4f);
    }
}
inline void drawWitnessCorridor(Renderer& r,const Game& g,float clock,bool fullFx){
    if(g.s.chapter!=4||!g.witness.active())return;
    const int branch=g.witness.branch;
    const V violet=rgb(188,131,255),cyan=rgb(118,249,229);
    for(int i=0;i<3;i++){
        const auto field=witnessField(branch,i,g.time);
        if(horizontal(field.at,g.s.at)>28.f)continue;
        if(fullFx){
            witnessRing(r,field.at+V{0,.11f,0},field.radius,violet,.82f,true);
            witnessRing(r,field.at+V{0,.14f,0},field.radius*(.66f+.06f*std::sin(clock*3.7f+i)),violet,.46f,false);
        }else witnessRing(r,field.at+V{0,.11f,0},field.radius,violet,.76f,true);
        float x,y,pix;
        if(!canvasPoint(r,field.at,x,y,pix))continue;
        float fromX=x,fromY=y-pix*1.15f;
        for(int j=1;j<=7;j++){
            const float t=j/7.f;
            const float toX=x+std::sin(clock*5.f+j*1.28f+i)*pix*.47f*std::sin(t*PI);
            const float toY=y-pix*(1.15f+t*1.9f);
            r.line(fromX,fromY,toX,toY,violet,.51f*(1-t),pix*.043f);
            fromX=toX;fromY=toY;
        }
    }
    for(int i=0;i<2;i++){
        const V post=witnessShelter(branch,i);
        witnessRing(r,post+V{0,.12f,0},WitnessShelterRadius,cyan,.90f,true);
        float x,y,pix;
        if(!canvasPoint(r,post,x,y,pix))continue;
        const float sway=std::sin(clock*2.4f+i)*pix*.124f,head=y-pix*1.74f;
        r.line(x,y,x+sway,head,rgb(33,74,90),.93f,pix*.14f);
        r.ellipse(x+sway,head,pix*.30f,pix*.45f,cyan,.24f);
        r.ellipse(x+sway,head,pix*.11f,pix*.21f,cyan,.96f);
    }
}
struct WorldDressing {
    const V* center=nullptr;
    float beaconAge=-1.f;
    const V* movingFerry=nullptr;
    bool hideRegulator=false;
    float dawnAllocationAge=-1.f;
    const V* archiveCompanion=nullptr;
    float archiveCompanionGait=0;
    float archiveConfluenceAge=-1.f;
    int archiveLatestMast=-1;
    float archiveDuelAge=-1.f;
    float mailBeat118=-99.f;
    bool castingOff123=false;
    int arrival126=0; // Only the dock and walk shots override the hero's view axis.
    bool reading127=false;
    bool regulatorShutters152=false;
};

// The two routes used to share the illustration of a tower-sized transit
// ring. The rope cleat and the dispatch lantern belong to the actual shore.
inline void quay123(Renderer& r,const Game& g,const Stop& port,float x,float y,float pix,float clock){
    if(pix<2.f)return;
    const bool letters123=port.kind==Kind::ReturnBoat;
    const bool selected123=g.target==&port;
    const float h123=pix*(letters123?1.32f:.90f);
    const V iron123=rgb(43,57,78),cap123=rgb(134,156,161),stone123=rgb(128,129,133);
    const V patina123=rgb(73,99,110),ivory123=rgb(218,209,178),brass123=rgb(192,144,83);
    const V amber123=selected123?rgb(255,219,136):letters123?rgb(164,232,237):rgb(196,193,232);
    float shade123=1.f;
    float px123,py123;
    if(r.project(g.s.at,px123,py123)&&r.layerDistance(g.s.at)>r.layerDistance(g.locate(port))&&
       std::abs(py123-y)<pix*2.9f)
        shade123=mix(.34f,1.f,smooth((std::abs(px123-x)/pix-.42f)/.88f));
    r.line(x-pix*.46f,y,x+pix*.47f,y,rgb(27,34,59),shade123*.56f,std::max(1.3f,pix*.13f));
    r.line(x+pix*.27f,y,x+pix*.68f,y-pix*.17f,rgb(40,40,63),shade123*.30f,pix*.17f);
    Cutout post123(r,x,y,h123*.01f);
    const float span123=letters123?1.f:1.38f;
    post123.root=D2D1::Matrix3x2F::Scale(span123,1.f)*post123.root;
    post123.base();
    post123.p("M -44 -6 L -42 -14 L -19 -22 L 39 -19 L 45 -8 L 33 -1 L -30 0 Z",stone123,1.4f,iron123,shade123);
    post123.p("M -42 -14 L -22 -21 L 40 -19 L 22 -11 L -26 -10 Z",ivory123,.9f,iron123,shade123);
    post123.p("M -22 -13 L -18 -56 L 19 -56 L 22 -15 L 9 -10 Z",patina123,1.5f,iron123,shade123);
    post123.p("M 7 -12 L 7 -55 L 19 -56 L 22 -15 Z",iron123,.9f,iron123,shade123);
    post123.p("M -23 -23 L 22 -25 L 21 -19 L -23 -16 Z",brass123,1.f,iron123,shade123);
    if(!letters123){
        post123.p("M -35 -68 L -32 -78 L 31 -79 L 37 -71 L 34 -58 L 15 -58 L 13 -36 L -15 -36 L -16 -57 L -35 -57 Z",iron123,1.5f,iron123,shade123);
        post123.p("M -32 -77 L -25 -83 L 33 -82 L 37 -71 L -34 -68 Z",cap123,1.4f,iron123,shade123);
        post123.p("M -27 -54 Q 0 -47 21 -55 L 24 -42 Q 1 -34 -28 -42 Z",brass123,1.1f,iron123,shade123);
        post123.p("M -24 -51 Q -3 -44 21 -52 M -20 -45 Q -2 -38 21 -46",clear,2.5f,ivory123,shade123);
        post123.p("M -12 -69 L 13 -70 L 13 -62 L -12 -61 Z",amber123,1.f,iron123,shade123);
    }else{
        post123.p("M -22 -57 L -24 -79 L -8 -94 L 11 -94 L 23 -79 L 21 -57 L 12 -50 L -15 -50 Z",iron123,1.5f,iron123,shade123);
        post123.p("M -27 -79 L -18 -93 L -4 -99 L 16 -95 L 26 -82 L 26 -78 Z",cap123,1.6f,iron123,shade123);
        post123.p("M -16 -77 L 15 -77 L 15 -58 L -16 -58 Z",amber123,1.5f,brass123,shade123);
        post123.p("M -15 -76 L -1 -66 L 14 -76 M -15 -59 L -6 -68 M 13 -59 L 4 -68",clear,1.9f,patina123,shade123);
        post123.p("M -20 -56 L 20 -56 L 24 -49 L -24 -49 Z",brass123,1.f,iron123,shade123);
        post123.e(0,-67,32,21,amber123,shade123*(.091f+.024f*std::sin(clock*2.6f)));
    }
}
// The maintenance craft has a raised bow and a transparent strip below the
// keel. Use the ink contour, not the bottom of its atlas, on the two saddles.
inline void restFerry123(Renderer& r,const Game& g,V at,float x,float y,float pix,float clock){
    const float h123=pix*2.53f;
    if(h123<3.f)return;
    const V ahead123=r.contactCameraForward();
    const V side123=unit(V{ahead123.z,0.f,-ahead123.x});
    const V plinth123=rgb(49,61,77),cap123=rgb(132,149,149),brace123=rgb(152,112,79);
    const V seal123=rgb(41,40,64),rope123=rgb(203,169,116);
    V base123{at.x,wardGround(at.x,at.z),at.z};
    float cx123,cy123;
    if(!r.project(base123,cx123,cy123)){cx123=x;cy123=y;}
    struct Rest123{float side,keel,footX=0.f,footY=0.f;};
    std::array<Rest123,2> pair123{{{-.45f,.118f},{.47f,.172f}}};
    float imageY123=cy123+h123*.118f-pix*.19f;
    for(auto& strut123:pair123){
        V place123=base123+side123*(strut123.side*2.53f);
        place123.y=wardGround(place123.x,place123.z);
        if(!r.project(place123,strut123.footX,strut123.footY)){
            strut123.footX=cx123+h123*strut123.side;strut123.footY=cy123;
        }
        imageY123=std::min(imageY123,strut123.footY+strut123.keel*h123-pix*.135f);
    }
    float opacity123=1.f,hx123,hy123;
    if(r.layerDistance(g.s.at)>r.layerDistance(at)&&r.project(g.s.at,hx123,hy123)){
        const float horizontal123=smooth((1.20f-std::abs(hx123-cx123)/h123)/.42f);
        const float vertical123=smooth((hy123-imageY123+h123)/(.41f*h123))*
            smooth((imageY123+h123*.78f-hy123)/(.29f*h123));
        opacity123-=.70f*horizontal123*vertical123;
    }
    const float alpha123=opacity123;
    const float half123=pix*.277f;
    const auto& a123=pair123[0];const auto& b123=pair123[1];
    r.line(a123.footX,a123.footY,b123.footX,b123.footY,seal123,.18f*alpha123,pix*.235f);
    r.line(a123.footX,a123.footY-pix*.048f,b123.footX,b123.footY-pix*.048f,plinth123,.90f*alpha123,pix*.075f);
    for(const auto& rod123:pair123){
        const float sx123=rod123.footX,sy123=rod123.footY;
        const float tx123=cx123+rod123.side*h123,ty123=imageY123-rod123.keel*h123;
        r.line(sx123-half123,sy123,sx123+half123,sy123,seal123,.68f*alpha123,pix*.105f);
        r.line(sx123-half123,sy123-pix*.052f,sx123+half123,sy123-pix*.052f,cap123,.96f*alpha123,pix*.082f);
        for(float edge123:{-1.f,1.f}){
            r.line(sx123+edge123*half123*.80f,sy123-pix*.07f,tx123+edge123*half123*.28f,
                ty123-pix*.034f,plinth123,alpha123,pix*.106f);
            r.line(sx123+edge123*half123*.81f,sy123-pix*.07f,tx123+edge123*half123*.30f,
                ty123-pix*.021f,brace123,alpha123,pix*.054f);
        }
        r.line(tx123-half123,ty123-pix*.012f,tx123+half123,ty123-pix*.012f,seal123,alpha123,pix*.123f);
        r.line(tx123-half123,ty123+pix*.018f,tx123+half123,ty123+pix*.018f,rope123,.82f*alpha123,pix*.044f);
    }
    r.sprite(Picture::MaintenanceFerry,0,cx123,imageY123,h123,true,0,alpha123);
    const float light123=.135f+.035f*std::sin(clock*1.42f);
    r.ellipse(cx123-pix*.92f,imageY123-pix*1.32f,pix*.22f,pix*.19f,dawnFerryTint(g.s.ending),light123*alpha123);
}
// Keep the painted pump body. The two local fittings differ even when
// the lamp colour is lost against the sky at a shallow camera angle.
inline void drawCanalPump(Renderer& r,const Game& g,const Stop& pump,float x,float y,float pix,float clock,bool title){
    const bool east=pump.index!=0,live=g.visited(pump);
    const bool release=east&&!live&&(g.s.dawn&DawnEastAligned);
    const bool primed=!east&&!live&&g.westCharge>0;
    const V iron=rgb(39,54,77),metal=rgb(167,182,201),brass=rgb(225,170,104);
    const bool amber=release||(primed&&g.westCharge<3.f);
    const V tint=live?rgb(103,231,185):amber?rgb(255,181,74):dawnFeedTint(pump.index);
    const float cx=x,cy=y-pix*1.66f;
    const float distance=horizontal(g.s.at,g.locate(pump));
    const float opacity=mix(.45f,1.f,smooth((distance-.46f)/1.45f));
    r.ellipse(x,y-.14f*pix,.84f*pix,.19f*pix,iron,.44f*opacity);
    r.sprite(Picture::DawnProps,1,x,y-.14f*pix,3.5f*pix,false,0,opacity);
    const float glow=live?.94f:release?.79f+.19f*std::sin(clock*4.8f):primed?.91f:.39f;
    r.ellipse(cx,cy,pix*.75f,pix*.67f,tint,.27f*glow*opacity);
    if(pix<8.f)return;
    const float radius=pix*.41f;
    r.circle(cx,cy,radius*1.21f,iron,.96f*opacity);
    r.circle(cx,cy,radius*1.11f,metal,.84f*opacity);
    r.circle(cx,cy,radius,iron,opacity);
    if(east){
        // Paired latch jaws only part after accepting the valve prompt.
        const float jaw=live?.61f:.15f;
        for(int s:{-1,1}){
            const float latch=cx+s*radius*jaw;
            r.line(latch,cy-radius*.57f,latch,cy+radius*.57f,release?brass:metal,opacity,radius*.21f);
        }
        const float angle=live?PI*.5f:0.f;
        const float dx=std::cos(angle)*radius*.91f,dy=std::sin(angle)*radius*.91f;
        r.line(cx-dx,cy-dy,cx+dx,cy+dy,brass,opacity,radius*.20f);
        r.circle(cx+dx,cy+dy,radius*.24f,tint,glow*opacity);
        r.circle(cx,cy,radius*.19f,tint,opacity);
        // Repeat both floor contacts above the handwheel for grazing views.
        for(int j=0;j<2;++j){
            const bool echo=g.trace.state==TraceState::Playing&&g.onDawnPlate(g.trace.at,j);
            const bool player=g.onDawnPlate(g.s.at,j);
            const V contact=player&&echo?rgb(255,196,204):player?rgb(255,189,94):echo?rgb(94,227,255):iron;
            const float sx=cx+(j?1.f:-1.f)*radius*.64f,sy=cy-radius*1.42f;
            r.circle(sx,sy,radius*.24f,metal,opacity);
            r.circle(sx,sy,radius*.18f,live||release?tint:(g.s.dawn&DawnWardOpen)?contact:iron,opacity);
        }
        if(release&&!title&&g.talk.title.empty()&&distance<8.f&&pix>13.f){
            const float top=y-pix*3.67f-24.f;
            r.card(x-56.f,top,112.f,24.f,5.f,iron,.91f,brass);
            r.write(g.target==&pump?L"交互 · 手动开阀":L"回到双闸开阀",x-56.f,top,112.f,24.f,14.f,tint,true,true);
        }
    }else{
        const float fraction=live?1.f:sat(g.westCharge/DawnWestChargeTime);
        for(int j=0;j<=8;++j){
            const float a=PI*(-.75f+j*.1875f);
            const V tick=j*.125f<=fraction&&fraction>0?tint:metal;
            r.circle(cx+std::sin(a)*radius*.81f,cy-std::cos(a)*radius*.81f,radius*.073f,tick,opacity);
        }
        const float a=PI*(-.75f+fraction*1.5f);
        r.line(cx,cy,cx+std::sin(a)*radius*.71f,cy-std::cos(a)*radius*.71f,brass,opacity,radius*.11f);
        r.circle(cx,cy,radius*.18f,tint,glow*opacity);
    }
}
// The same two emblems travel from a waterproof satchel to a signed page.
// All poses are drawn from existing letters, never inferred from the order
// in which the player may have reached the two stations.
inline void drawLettersFurniture(Renderer& r,const Game& g,int site,float x,float y,float pix,float clock,float mailBeat118=-99.f){
    const V ink=rgb(35,37,62),deep=rgb(48,50,78),casework=rgb(77,78,109),
        steel=rgb(119,138,162),patina=rgb(64,116,131),brass=rgb(203,153,95),
        trim=rgb(241,196,122),paper=rgb(230,215,187),fold=rgb(147,113,93),
        redWax=rgb(169,69,55),blue=rgb(151,217,226),violet=rgb(206,175,232);
    const uint32_t state=g.s.finalArc;
    const bool taken=(state&ArchiveLettersTaken)!=0, sealed=(state&ArchiveLettersSealed)!=0;
    const bool ward=(state&ArchiveWardReply)!=0, watch=(state&ArchiveWatchReply)!=0;
    if(site==0){
        // Same hand-painted ivory, cinnabar and bronze as the bench and the maple.
        // Register the new fold mechanism in the perspective of the notice recess.
        const float rise118=pix*3.54f;
        const float closing118=mailBeat118>-20.f?1.f:0.f;
        const float seal118=sealed&&!g.saveFailed?
            (closing118>0.f?smooth((mailBeat118-.116f)/.143f):1.f):0.f;
        const float brush118=closing118>0.f?smooth((mailBeat118+.08f)/.24f):1.f;
        const V gold118=rgb(205,155,82);
        const auto& post121=archiveLetterStops()[0];
        const V desk121{post121.x,archiveCastGround(post121.x,post121.z),post121.z};
        r.archiveObject121(0,desk121,x,y,rise118,3.54f);
        for(float side118:{-1.f,1.f}){
            const float sx118=x+rise118*side118*.32f;
            const float sy118=y-rise118*(side118<0.f?.52f:.60f);
            r.ellipse(sx118,sy118,rise118*.104f,rise118*.103f,trim,.095f);
            r.ellipse(sx118,sy118,rise118*.063f,rise118*.070f,trim,.12f);
        }
        Cutout desk118(r,x,y,rise118*.01f);
        const V empty118{-1,0,0};
        r.transform(D2D1::Matrix3x2F(1.f,-.25f,0.f,1.f,3.75f,-45.1f)*desk118.root);
        desk118.p("M -10 -10 L 10 -10 L 10 10 L -10 10 Z",ink,.38f,gold118);
        desk118.p("M -9.5 -9 L 9.5 -9 L 9.5 8.7 L -9.5 8.7 Z",casework,.32f,fold);
        desk118.p("M -9 -8 L 9 -8 L 9 8 L -9 8 Z",deep,.34f,steel);
        for(int lane118=0;lane118<2;++lane118){
            const bool medical118=lane118==0;
            const bool arrived118=medical118?ward:watch;
            const V tint118=medical118?blue:violet;
            const float cx118=(medical118?-4.35f:4.35f)*(1.f-.16f*brush118*seal118);
            const float dy118=arrived118&&closing118>0.f?
                3.15f*(1.f-smooth((mailBeat118-.043f*float(lane118)+.041f)/.138f)):0.f;
            r.transform(D2D1::Matrix3x2F(1.f,-.25f,0.f,1.f,3.75f+cx118,-45.1f-.25f*cx118-dy118)*desk118.root);
            if(!taken||arrived118||sealed){
                desk118.p("M -3.82 -6.8 L 2.85 -6.8 L 3.82 -5.57 L 3.82 5.04 L -3.82 5.04 Z",
                    arrived118||sealed?paper:patina,.43f,fold);
                if(arrived118||sealed){
                    desk118.p("M -2.6 -4.4 L 1.65 -4.4 M -2.6 -3.15 L 2.4 -3.15 M -2.6 -1.9 L .7 -1.9 M -2.6 -.4 L 2.4 -.4",
                        empty118,.34f,fold);
                    desk118.p("M -2.7 2.46 Q -.75 .45 -.25 2 L 1.83 1.10 L .78 2.77",empty118,.43f,patina);
                }else desk118.p("M -3.6 -5.55 L 0 -.98 L 3.55 -5.55",empty118,.38f,tint118);
            }
            desk118.p("M -3.98 4 L 3.98 4 L 3.98 7.65 L -3.98 7.65 Z",ink,.38f,gold118);
            if(medical118)desk118.p("M -1.25 5.83 L 1.25 5.83 M 0 4.51 L 0 7.15",empty118,.81f,tint118);
            else desk118.p("M -3 5.85 L -1.52 5.85 L -.69 4.86 L .26 6.89 L 1.1 5.13 L 1.74 5.85 L 3 5.85",empty118,.56f,tint118);
        }
        if(seal118>0.f){
            r.transform(D2D1::Matrix3x2F(1.f,-.25f,0.f,1.f,3.75f,-45.1f-2.7f*(1.f-seal118))*desk118.root);
            desk118.p("M -9 .5 L 9 .5 L 9 2.35 L -9 2.35 Z",gold118,.4f,fold,seal118);
            desk118.p("M -1.78 1 L 1.56 1 L 1.56 11 L 0 9.97 L -1.78 11 Z",paper,.35f,fold,seal118);
            desk118.e(0,1.6f,2.46f*seal118,2.54f*seal118,redWax);
            desk118.p("M -1.46 1.67 L -.3 2.55 L 1.34 .54",empty118,.47f,trim,seal118);
        }
        return;
    }
    const float span=pix*4.4f;
    r.ellipse(x,y,span*.245f,span*.044f,ink,.41f);
    Cutout a(r,x,y,span*.01f);
    const V empty{-1,0,0};
    const auto accent=[&](bool medical,float ox,float oy,float scale){
        const V col=medical?blue:violet;
        r.transform(D2D1::Matrix3x2F::Scale(scale,scale)*
                    D2D1::Matrix3x2F::Translation(ox,oy)*a.root);
        if(medical)a.p("M -7 -2 L -2 -2 L -2 -7 L 2 -7 L 2 -2 L 7 -2 L 7 2 L 2 2 L 2 7 L -2 7 L -2 2 L -7 2 Z",col,0);
        else a.p("M -9 1 L -6 1 L -4 -3 L -1 5 L 2 -6 L 5 2 L 9 2",empty,2.2f,col);
        a.base();
    };
    // A common plinth holds a treatment ledger or a listening horn.
    a.p("M -19 0 L -16 -7 L -9 -10 L -9 -48 L 9 -48 L 9 -10 L 16 -7 L 19 0 Z",deep,1.4f,ink);
    a.p("M -9 -45 L -5 -45 L -5 -9 L -9 -9 Z",steel,.6f,ink);
    a.p("M 5 -45 L 8 -45 L 8 -10 L 5 -10 Z",brass,.7f,ink);
    a.p("M -16 -7 L 16 -7 M -10 -15 L 10 -15",empty,1.4f,brass);
    accent(site==1,0,-28,.60f);
    if(site==1){
        a.p("M -25 -48 L -19 -68 L 19 -68 L 25 -48 L 23 -42 L -23 -42 Z",patina,1.6f,ink);
        a.p("M -21 -49 L -17 -68 Q -9 -71 0 -66 Q 10 -71 17 -68 L 21 -49 Q 10 -52 0 -47 Q -9 -52 -21 -49 Z",paper,1.05f,fold);
        a.p("M 0 -66 L 0 -48 M -15 -63 L -3 -62 M -16 -59 L -4 -58 M -17 -55 L -4 -54 M 4 -62 L 15 -63 M 4 -58 L 16 -59",empty,.95f,fold);
        a.p("M -17 -61 L -5 -60",empty,1.6f,redWax);
        if(ward){
            // Do not erase the original crossed-out minute.
            a.p("M 3 -53 Q 10 -59 7 -53 Q 4 -49 13 -55 L 16 -54 M 5 -51 L 16 -52",empty,1.24f,patina);
            a.p("M 11 -50 L 16 -50 L 19 -40 L 15 -42 L 13 -39 Z",blue,1.1f,ink);
            a.e(17,-47,2.9f,2.8f,redWax);
        }
        a.p("M -22 -71 L -22 -81 Q -22 -86 -16 -86 L -10 -86",empty,2.5f,steel);
        a.p("M -18 -82 L -15 -88 L -5 -88 L -2 -82 Z",patina,1.1f,ink);
        a.p("M -17 -82 L -3 -82",empty,1.35f,blue);
    }else{
        a.p("M -21 -49 L -17 -57 L 16 -57 L 21 -49 L 19 -43 L -19 -43 Z",casework,1.3f,ink);
        a.p("M -19 -48 L 19 -48 M -11 -55 L -6 -55",empty,1.4f,trim);
        a.p("M -11 -57 Q -3 -72 5 -65 Q 12 -60 15 -74",empty,6.5f,ink);
        a.p("M -11 -57 Q -3 -72 5 -65 Q 12 -60 15 -74",empty,4.2f,brass);
        a.p("M 16 -70 Q 2 -74 -9 -67 L -18 -90 Q 1 -84 18 -76 Z",brass,1.5f,ink);
        a.p("M -16 -86 L 13 -75",empty,1.35f,trim);
        a.p("M -20 -91 Q -9 -95 -5 -76 Q -1 -61 -11 -64 Q -19 -66 -22 -78 Q -24 -87 -20 -91 Z",ink,2.2f,trim);
        a.p("M -18 -87 Q -12 -85 -10 -74 Q -9 -69 -14 -71",empty,1.3f,patina);
        if(watch){
            // The name stays on display on every later visit.
            const float lean=1.7f*std::sin(clock*2.1f);
            r.transform(D2D1::Matrix3x2F::Rotation(lean,D2D1::Point2F(16,-71))*a.root);
            a.p("M 16 -71 L 20 -62",empty,1.22f,ink);
            a.p("M 14 -62 L 25 -62 L 26 -42 L 14 -42 Z",paper,1.05f,fold);
            a.e(19.5f,-60,1,1,redWax);
            a.p("M 17 -57 L 22 -57 M 17 -53 L 22 -55 M 20 -56 L 19 -49 M 17 -48 L 22 -49",empty,1.12f,ink);
            a.base();
        }
    }
}
// The standing and extended guard cels have very different widths.
// Place each between its painted soles, not by the midpoint of its sword.
// Only a live physical slash can switch the guard into the attack cel.
inline void drawBridgeKeeper115(Renderer& r,const Game& g,const Enemy& foe115,
                                float x115,float y115,float pix115,float clock115,bool full115){
    const float height115=pix115*BodyUnitsPerMetre*BridgeProxyHeightMetres;
    if(height115<=0.f)return;
    const Slash* hit115=nullptr;
    if(foe115.stun<=0.f&&foe115.charge<=0.f){
        for(auto it115=g.slashes.rbegin();it115!=g.slashes.rend();++it115)
            if((it115->phase==21||it115->phase==22)&&it115->life>0.f){
                hit115=&*it115;break;
            }
    }
    const bool charging115=foe115.charge>0.f&&foe115.stun<=0.f;
    const bool thrust115=hit115?hit115->phase==22:foe115.pattern==BridgeLunge;
    const float age115=hit115?std::max(0.f,.44f-hit115->life):1.f;
    const float hold115=thrust115?.253f:.189f;
    const bool reaching115=hit115&&age115<hold115;
    // A live blade is not proof of contact. An echo arrives later from
    // the same origin; only use records belonging to this physical stroke.
    bool caught120=false,cut120=false;
    if(reaching115){
        for(const auto& mark120:g.combatContacts){
            if(!mark120.serial||mark120.source!=CombatSource::Enemy||mark120.enemyId!=foe115.id||
               mark120.time>g.time||g.time-mark120.time>age115+.006f||
               mark120.remaining(g.time)<=0.f||horizontal(mark120.origin,hit115->at)>.01f)continue;
            caught120=mark120.kind==CombatKind::Absorb&&mark120.shield>0.f;
            cut120=mark120.kind==CombatKind::Wound&&mark120.damage>0.f;
            if(caught120||cut120)break;
        }
    }
    const float bearing115=hit115?hit115->yaw:charging115?foe115.attackBearing:foe115.yaw;
    const V axis115{std::sin(bearing115),0.f,std::cos(bearing115)};
    const V spine115=foe115.at+V{0,1.53f,0};
    float bx115,by115,ax115,ay115;
    float side115=std::sin(bearing115-g.yaw);
    if(r.project(spine115,bx115,by115)&&r.project(spine115+axis115,ax115,ay115)&&std::abs(ax115-bx115)>1.5f)
        side115=std::clamp((ax115-bx115)/std::max(2.f,pix115),-1.f,1.f);
    const bool flip115=side115<0.f;
    const float face115=flip115?-1.f:1.f;
    const float coil115=charging115?smooth(1.f-foe115.charge/std::max(.01f,foe115.warning)):0.f;
    const float seize115=charging115?smooth((.20f-foe115.charge)/.16f):0.f;
    float bend115=.009f*std::sin(clock115*1.91f),dip115=.004f*std::sin(clock115*2.52f);
    if(foe115.stun>0.f){
        const float recoil115=smooth(foe115.stun/.17f);
        bend115=-.12f*recoil115;
        dip115=.065f*recoil115;
    }else if(charging115){
        // A thrust compresses low, a sweep winds back high. Neither
        // animation shortens the original late-gold defensive window.
        bend115=thrust115?-.035f*coil115+.097f*seize115:-.149f*coil115+.051f*seize115;
        dip115=thrust115?.107f*coil115-.039f*seize115:-.026f*coil115+.066f*seize115;
    }else if(reaching115){
        const float send115=smooth(age115/(thrust115?.071f:.115f));
        const float brake115=smooth((age115-hold115*.59f)/(hold115*.41f));
        bend115=(thrust115?mix(.014f,.104f,send115):mix(-.113f,.106f,send115))-.062f*brake115;
        dip115=thrust115?.054f*(1.f-send115)+.035f*brake115:mix(-.051f,.041f,send115);
        // Shield recoil, checked bite, or a longer empty follow-through.
        const float load120=smooth(age115/.047f)*(1.f-smooth((age115-.055f)/(hold115-.055f)));
        bend115+=load120*(caught120?-.109f:cut120?-.036f:.045f);
        dip115+=load120*(caught120?-.047f:cut120?.024f:.058f);
    }else if(hit115){
        // Begin where the extended cel left its shoulders. Keep the sole
        // fixed through the small settling beat and blend back to breathing.
        const float u120=sat((age115-hold115)/(.44f-hold115));
        const float settle120=smooth(u120);
        const float weight120=smooth(u120/.31f)*(1.f-smooth((u120-.31f)/.69f));
        bend115=mix(thrust115?.042f:.044f,bend115,settle120)-.038f*weight120;
        dip115=mix(thrust115?.16f:.135f,dip115,settle120)+.022f*weight120;
    }
    const auto pose115=reaching115?Picture::BridgeStrike:Picture::BridgeGuard;
    const float rise115=height115*(reaching115?(thrust115?.78f:.824f):1.f);
    const float heel115=reaching115?.008f:.005f;
    const float span115=rise115*r.bridgeCelRatio115(pose115)*(1.f+dip115*.32f);
    const float centre115=x115+face115*span115*(reaching115?.151f:-.166f);
    const bool live115=g.bridge.shielded();
    const float pulse115=g.bridge.phase&&g.bridge.lamps!=BridgeLamps&&g.bridge.exposed>0.f?
        1.f-smooth(g.bridge.exposed/.76f):0.f;
    const V hot115=rgb(255,206,123),pale115=rgb(255,241,174),cold115=rgb(136,229,241);
    contactShadow(r,x115,y115,height115);
    const float socketY115=y115-1.85f*pix115;
    if(live115)r.ellipse(x115,socketY115,pix115*1.55f,pix115*1.9f,rgb(230,155,102),.135f);
    r.plantedCel(pose115,0,centre115,y115,rise115,flip115,heel115,bend115,dip115);
    // Coordinates follow the same shear, scaling and mirror as the plate.
    const auto point115=[&](float u115,float v115){
        const float up115=rise115*(1.f-heel115-v115);
        return D2D1::Point2F(centre115+face115*((u115-.5f)*span115+bend115*up115),
                             y115-(1.f-dip115)*up115);
    };
    if(charging115||reaching115){
        const float alpha115=charging115?.39f*coil115+.56f*seize115:1.f-smooth(age115/hold115);
        const bool ready115=!charging115||foe115.charge<=.20f;
        const V edge115=charging115?(ready115?pale115:rgb(244,140,97)):
            caught120?rgb(132,247,212):cut120?rgb(255,151,112):rgb(154,181,198);
        const auto eye115=reaching115?point115(.511f,.153f):point115(.746f,.074f);
        r.ellipse(eye115.x,eye115.y,height115*.023f,height115*.012f,edge115,alpha115*.65f);
        const auto start115=reaching115?point115(.686f,.363f):point115(.373f,.588f);
        const auto end115=reaching115?point115(.983f,.333f):point115(.029f,.952f);
        const float retreat120=reaching115?smooth(age115/hold115):0.f;
        const float progress115=charging115?sat(.17f+.83f*coil115):1.f-retreat120*(caught120?.88f:.42f);
        const float tx115=mix(start115.x,end115.x,progress115),ty115=mix(start115.y,end115.y,progress115);
        // Dim only the blade decoration when it intersects the player's
        // projected body. Keep the wind-up tell and contact glyph intact.
        float strength120=(charging115||caught120||cut120)?1.f:.38f;
        float hx120,hy120,hp120;
        if(reaching115&&canvasPoint(r,g.s.at,hx120,hy120,hp120)){
            const float hh120=castHeight(hp120,0);
            if(std::min(tx115,start115.x)<hx120+.27f*hh120&&std::max(tx115,start115.x)>hx120-.27f*hh120&&
               std::min(ty115,start115.y)<hy120&&std::max(ty115,start115.y)>hy120-hh120)strength120*=.18f;
        }
        r.line(start115.x,start115.y,tx115,ty115,edge115,alpha115*strength120,std::max(1.1f,.0074f*height115));
        if(full115&&ready115&&strength120>.5f){
            const float glint115=height115*.042f;
            if(thrust115)r.line(tx115-face115*glint115,ty115,tx115+face115*glint115,ty115,
                                edge115,alpha115,std::max(1.2f,.007f*height115));
            else r.ellipse(tx115,ty115,glint115*.83f,glint115*.51f,edge115,alpha115,false);
        }
    }
    if(!live115&&pulse115<=0.f)return;
    // Each half of the shield belongs to its own emitter. During a
    // temporary break only the still-powered halves begin to close.
    if(live115)
        r.ellipse(x115,socketY115,pix115*1.46f,pix115*1.79f,rgb(255,199,126),.60f,false);
    const float facing115=std::cos(g.yaw)<0.f?-1.f:1.f;
    const int cuts115=full115?16:9;
    for(int n115=0;n115<2;++n115){
        const bool cut115=bit(g.bridge.lamps,n115);
        if(!live115&&cut115)continue;
        const float dir115=(n115?1.f:-1.f)*facing115;
        const V ink115=cut115?cold115:hot115;
        const float fill115=cut115?.34f:live115?1.f:std::max(.05f,pulse115);
        const float mask115=cut115?.43f:live115?.79f:.67f*pulse115;
        const float angle115=fill115*1.485f;
        const float rx115=pix115*(live115?1.53f:1.53f+.23f*(1.f-pulse115));
        const float ry115=pix115*(live115?1.87f:1.87f+.23f*(1.f-pulse115));
        float px115=x115+dir115*rx115*std::cos(angle115),py115=socketY115-ry115*std::sin(angle115);
        for(int j115=1;j115<=cuts115;++j115){
            const float a115=mix(-angle115,angle115,float(j115)/float(cuts115));
            const float nx115=x115+dir115*rx115*std::cos(a115),ny115=socketY115+ry115*std::sin(a115);
            if(!cut115||(j115&1))r.line(px115,py115,nx115,ny115,ink115,mask115,std::clamp(pix115*.037f,.95f,2.8f));
            px115=nx115;py115=ny115;
        }
        r.circle(x115+dir115*rx115,socketY115,std::clamp(pix115*.081f,1.9f,5.5f),ink115,mask115,!cut115);
    }
}
struct RescueSight123{
    float x=0.f,foot=0.f,height=0.f,depth=0.f;
    bool worldHero=false;
};
inline void drawRescueRaider123(Renderer& r,const Enemy& foe,float x,float foot,float pix,
                                float clock,const RescueSight123& hero){
    const float h=pix*1.88f;
    const bool winds=foe.charge>0.f&&foe.stun<=0.f;
    // These are only a read of the original wind-up and follow-through.
    const float wind=winds?smooth(1.f-foe.charge/.58f):0.f;
    const float follow=(!winds&&foe.recovery>.70f&&foe.stun<=0.f)?
        1.f-smooth((1.02f-foe.recovery)/.32f):0.f;
    const float stagger=foe.stun>0.f?smooth(foe.stun/.16f):0.f;
    const V heading{std::sin(foe.yaw),0.f,std::cos(foe.yaw)};
    const V axisBase=foe.at+V{0,1.f,0};
    float sx,sy,ex,ey;
    const float side=r.project(axisBase,sx,sy)&&r.project(axisBase+heading,ex,ey)?
        std::clamp((ex-sx)/std::max(pix*.45f,2.f),-1.f,1.f):0.f;
    const float recoil=stagger*std::sin(clock*22.f);
    const float lean=side*(-.082f*wind+.12f*follow)*h;
    const float bob=pix*(.064f*std::sin(clock*4.9f+foe.id)-.36f);
    const float bodyX=x+lean,bodyFoot=foot+bob+h*(.055f*wind-.046f*follow);
    const float foeDepth=r.layerDistance(foe.at);
    const float d=hero.depth-foeDepth;
    const float front=r.usesPlayLayerDepth()?smooth((d+.09f)/.24f):
        smooth((foot-hero.foot+2.f)/5.f);
    const float overlapX=smooth((hero.height*.23f+h*.57f-std::abs(bodyX-hero.x))/std::max(3.f,h*.28f));
    const float overlapY=smooth((std::min(hero.foot,bodyFoot)-std::max(hero.foot-hero.height,bodyFoot-h))/
        std::max(3.f,h*.39f));
    // If the hero was already drawn in the world pass even a back raider can
    // cover that silhouette. Fade the shared pixels by reducing only the
    // raider's cel, never the hero or the original ground warning.
    const float cover=hero.height>0.f?overlapX*overlapY*(hero.worldHero?1.f:front):0.f;
    const float opacity=1.f-.86f*cover;
    r.ellipse(x,foot,pix*.73f,pix*.18f,rgb(40,39,62),.34f*(1.f-.54f*cover));
    r.sprite(Picture::Scenery,8,bodyX,bodyFoot,h,false,side*(8.4f*wind-11.f*follow)+3.f*recoil,opacity);
    if(winds||follow>.01f){
        const float away=hero.height>0.f&&cover>.10f?(bodyX<hero.x?-1.f:1.f):(side<0.f?-1.f:1.f);
        const float px=bodyX+away*h*(.22f+.29f*cover),py=bodyFoot-h*.56f;
        const float width=std::clamp(h*.039f,1.2f,2.9f);
        const V ink=rgb(33,34,54);
        const V warm=winds?mix(rgb(225,121,106),rgb(255,211,143),wind):rgb(225,150,122);
        const float lit=(winds?(.36f+.59f*wind):.42f*follow)*(1.f-.32f*cover);
        const float hook=h*(.103f+.06f*follow);
        r.line(px,py,px-away*hook,py+h*.032f,ink,lit,width+1.35f);
        r.line(px,py,px-away*hook,py+h*.032f,warm,lit,width);
    }
}
inline void drawLayeredWorld(Renderer& r,const Game& g,float clock,bool title,bool fullFx=true,WorldDressing dressing={}){
    ++g.combatDrawPass;
    r.setWorldArt(g.s.chapter);
    if(g.aboardRecall()){
        const float hum=.72f+.20f*std::sin(clock*2.2f);
        for(int line=0;line<3;line++){
            const float lane=(line-1)*.39f,level=g.s.recallGrid[line]/4.f;
            const V tint=RecallBusColors[line];
            for(int tile=-24;tile<34;tile+=3){
                float x,y,xx,yy;
                if(!r.project({lane,.075f,float(tile)},x,y)||!r.project({lane,.075f,tile+1.9f},xx,yy))continue;
                const float power=level*(.68f+.32f*std::sin(clock*4.f-tile*.34f));
                r.line(x,y,xx,yy,rgb(18,33,49),.86f,3.1f);
                r.line(x,y,xx,yy,tint,hum*power*(g.s.recallChoice==2?.55f:1.f),1.8f);
            }
        }
        if(!g.s.recallChoice)spellStroke(r,RecallEchoPad+V{0,.12f,0},1.52f,24,
            g.recallEchoReady()?rgb(158,255,226):rgb(141,203,255),g.recallEchoReady()?.93f:.59f,true);
    }
    drawWitnessCorridor(r,g,clock,fullFx);
    struct Layer{float depth;std::function<void()> paint;};
    std::vector<Layer> layers;layers.reserve(64);
    auto append=[&](V at,auto paint,bool useGroundPoint=false,bool depthCull=true,float rise=3.8f){
        if(depthCull&&r.deckOccludesLayer(at,rise))return;
        float x,y,pix;
        if(!canvasPoint(r,at,x,y,pix))return;
        if(y<-95||y>r.height+130||x<-135||x>r.width+135)return;
        float footY=y;
        if(useGroundPoint){
            float floorX,floorY;
            const V ground{at.x,floorAt(g.s.chapter,at.x,at.z),at.z};
            if(r.project(ground,floorX,floorY))footY=floorY;
        }
        const float depth=r.usesPlayLayerDepth()?-r.layerDistance(at):footY;
        layers.push_back({depth,[=]{paint(x,y,pix);}});
    };
    if(g.s.chapter==1&&!g.aboardRecall()&&g.bridge.phase&&!bit(g.s.dead,BridgeGuardId)&&
       !r.drewBridgeGuidesInWorld()){
        for(int i=0;i<2;i++)append(bridgeLamp(i),[&,i](float x,float y,float pix){
            const bool on=bit(g.bridge.lamps,i);
            const V hue=on?rgb(136,245,226):rgb(255,177,107);
            station2D(r,x,y,pix*.042f,hue,false);
            r.ellipse(x,y-pix*1.39f,pix*.47f,pix*.29f,hue,(on?.41f:.25f)+std::sin(clock*4.f+i)*.12f);
            if(!on)r.circle(x,y-pix*1.83f,pix*.16f,hue,.88f);
        });
    }
    if(g.aboardRecall()){
        for(float z:{-11.7f,6.5f,23.2f,33.0f})append({0,0,z},[&,z](float x,float y,float pix){
            const float rise=z<0?3.65f:4.05f,width=z<0?5.6f:6.25f;
            const float voltage=g.s.recallGrid[1]/4.f;
            const V filament=g.s.recallChoice==1?rgb(255,206,132):rgb(166,214,245);
            r.ellipse(x,y,pix*width*.87f,pix*.25f,rgb(13,23,41),.31f);
            if(!r.uprightSprite(Picture::RecallBulkhead,{0,0,z},width,rise,.97f))return;
            for(float side:{-.52f,.48f}){
                float sx,sy;
                if(r.project({side*width,rise*.90f,z},sx,sy))
                    r.ellipse(sx,sy,pix*.39f,pix*.24f,filament,voltage*(.22f+.12f*std::sin(z+clock*1.9f)));
            }
        });
    }
    if(g.s.chapter==2){
        if(!r.drewShoreSceneryInWorld())for(const auto& p:scenery())append(p.at,[&,item=&p](float x,float y,float pix){
            if(r.groundOccludes(item->at,item->size))return;
            float dist=horizontal(item->at,g.s.at);
            if(item->tree){
                // Soften nearby canopies when a scripted close-up stages the actors.
                const float canopy=dressing.center?smooth((horizontal(*dressing.center,item->at)-10.f)/4.f):1.f;
                if(canopy<=.015f)return;
                const float height=std::clamp(pix*item->size,4.f,r.height*.7f);
                r.ellipse(x+height*.074f,y,height*.28f,height*.069f,rgb(70,97,78),.19f*canopy);
                r.sprite(Picture::Scenery,item->hue<.5f?0:1,x,y,height,item->at.x<0,
                    std::sin(clock*1.4f+item->at.x*.24f)*1.09f,sat(1.19f-dist*.0028f)*canopy);
            }else{
                const float height=std::clamp(pix*item->size,3.f,95.f);
                r.ellipse(x+height*.08f,y,height*.40f,height*.11f,rgb(70,97,78),.16f);
                r.sprite(Picture::Scenery,2,x,y,height,item->at.z<0,0,sat(1.17f-dist*.0022f));
            }
        });
        for(int i=0;i<2;i++)append(g.prism(i),[&,i](float x,float y,float pix){
            station2D(r,x,y,std::max(.19f,pix*.024f),bit(g.s.puzzle,i)?rgb(130,235,197):rgb(238,178,109),false);
        });
        if(g.inRift()){
            static constexpr float crystal[][3]={{82,34,2.7f},{87,48,3.25f},{91,38,2.3f},{98,39,3.5f},
                {101,47,4.6f},{88,54,2.0f},{101,57,4.5f},{80,45,1.16f},{99,53,1.65f}};
            for(int i=0;i<9;i++){
                const auto& place=crystal[i];
                const V at{place[0],surface(place[0],place[1]),place[1]};
                append(at,[&,i](float x,float y,float pix){
                    r.ellipse(x,y,pix*.59f,pix*.16f,rgb(24,62,69),.32f);
                    r.sprite(Picture::RiftProps,i==3||i==7?3:2,x,y,pix*crystal[i][2],i%2!=0);
                });
            }
            const V observer{78.9f,surface(78.9f,32.8f),32.8f};
            append(observer,[&,observer](float x,float y,float pix){
                person2D(r,x,y,pix,3,clock,0,0,false,g.s.at.x<observer.x,false,false);
            });
        }
        if(g.nearHarbor()){
            if(!r.drewShoreLandmarksInWorld())for(const auto& prop:coastalStrand){
                const V at{prop.x,surface(prop.x,prop.z),prop.z};
                append(at,[&,item=&prop,at](float x,float y,float pix){
                    if(r.groundOccludes(at,item->height))return;
                    const float h=pix*item->height;
                    r.ellipse(x,y,h*.35f,h*.10f,rgb(25,57,73),.43f);
                    r.sprite(Picture::ExpeditionProps,item->cell,x,y,h,item->z<16,
                        item->cell==1?std::sin(clock*1.7f+item->z)*1.8f:0.f);
                });
            }
            if(g.s.harborBerth){
                const V boat=harborBoat(g.s.harborBerth,g.harbor.moored);
                append(boat,[&](float x,float y,float pix){
                    const float bob=std::sin(clock*2.9f)*pix*.13f;
                    const V teal=rgb(109,209,203);
                    r.ellipse(x,y+pix*.14f,2.8f*pix,.58f*pix,rgb(27,71,88),.34f);
                    r.sprite(Picture::HarborCutter,0,x,y+bob,pix*4.0f,g.s.harborBerth==2,std::sin(clock*1.48f)*1.3f);
                    r.ellipse(x,y+pix*.10f,2.06f*pix,.28f*pix,teal,g.s.harborArrived?.22f:.45f);
                });
            }
        }
        if(g.tide.escort){
            const V courier=g.tide.courier;
            append(courier,[&](float x,float y,float pix){
                const float bob=(.19f+.17f*std::sin(clock*5.2f))*pix;
                const V light=g.tide.ambush?rgb(255,166,113):rgb(255,223,141);
                r.ellipse(x,y,pix*.78f,pix*.25f,rgb(48,72,82),.29f);
                r.ellipse(x,y-pix*1.24f-bob,pix*.99f,pix*.60f,light,.27f);
                r.sprite(Picture::TideProps,1,x,y-pix*.74f-bob,pix*1.54f,g.tide.ambush,std::sin(clock*4.7f)*5.5f);
            });
        }
        const V hub=g.locate(tideStops()[0]);
        if(!r.drewCrewInWorld()&&horizontal(g.s.at,hub)<40.f){
            const V at=tidePostAttendant();
            append(at,[&](float x,float y,float pix){
                person2D(r,x,y,pix,1,clock,0,0,false,false,false,false);
            });
        }
        if(g.s.wellSeen){
            const WellGrid circuit=g.wellGrid();
            for(int i=0;i<2;i++){
                const float x=i?-12.6f:-18.2f,z=64.f;
                append({x,surface(x,z),z},[&](float sx,float sy,float pix){
                    r.sprite(Picture::WellAssets,3,sx,sy,pix*.85f,false,0,.87f);
                });
                append(g.well.cores[i],[&,i,lit=circuit.live[i+1]](float sx,float sy,float pix){
                    if(g.well.carried!=i)r.ellipse(sx,sy,pix*.57f,pix*.19f,rgb(44,54,67),.33f);
                    if(lit)r.ellipse(sx,sy-pix*.70f,pix*.95f,pix*.88f,rgb(115,250,208),.21f);
                    r.sprite(Picture::WellAssets,1,sx,sy,pix*1.42f,false,g.well.roll[i]);
                    if(lit)r.ellipse(sx,sy-pix*.67f,pix*.12f,pix*.12f,rgb(192,255,225),.78f);
                });
            }
        }
        if(!r.drewShoreLandmarksInWorld()&&horizontal(g.s.at,g.locate(wellStops()[0]))<47.f){
            for(size_t i=0;i<std::size(wellRimLocations);++i){
                V point=wellRimLocations[i];
                point.y=surface(point.x,point.z);
                append(point,[&,i](float x,float y,float pix){
                    const int part=i==2||i==5?2:0;
                    r.sprite(Picture::ExpeditionProps,part,x,y,pix*(part==2?1.37f:1.5f),i%2!=0);
                });
            }
        }
        if(!r.drewShoreLandmarksInWorld())for(const auto& prop:ShoreLandmarks){
            const V at{prop.x,surface(prop.x,prop.z),prop.z};
            append(at,[&,item=&prop,at](float x,float y,float pix){
                if(r.groundOccludes(at,item->size))return;
                const float height=pix*item->size;
                r.ellipse(x+height*.13f,y,height*.33f,height*.084f,rgb(46,65,75),.32f);
                const float haze=smooth((horizontal(g.s.at,at)-35.f)/110.f);
                r.sprite(Picture::ExpeditionProps,item->frame,x,y,height,item->x>0,item->frame==2?std::sin(clock*1.4f+item->x)*1.45f:0,
                         1-haze*.24f);
            });
        }
    }else if(g.s.chapter==3){
        static const std::vector<ScenicProp> basalt=[]{
            std::vector<ScenicProp> out;
            out.reserve(116);
            constexpr float lane[][2]={{0,-29},{-7,-24},{-15,-20},{-18,-17},{-9,-12},{-4,-6},
                {-4,8},{-10,13},{-20,15},{-27,18},{-22,25},{-16,32},{-10,40},{-6,51},{-3,59},{0,69}};
            constexpr float east[][2]={{-4,8},{3,9},{14,10},{26,17},{29,27},{29,39},{18,46},{-4,49}};
            const auto clearSite123=[&](float x,float z,float margin){
                const V p{x,0,z};
                const auto fromLine=[&](V a,V b){
                    a.y=b.y=0.f;
                    const V d=b-a;
                    return horizontal(p,a+d*sat(dot(p-a,d)/std::max(.01f,dot(d,d))));
                };
                const auto inLane=[&](const auto& path){
                    for(size_t i=1;i<std::size(path);++i)
                        if(fromLine({path[i-1][0],0,path[i-1][1]},{path[i][0],0,path[i][1]})<margin)return true;
                    return false;
                };
                if(inLane(lane)||inLane(east))return false;
                for(int route=1;route<=2;++route)
                    for(int k=1;k<5;++k)
                        if(fromLine(rescuePoint(route,k-1),rescuePoint(route,k))<margin+.29f)return false;
                for(const Stop& site:dawnStops())if(std::hypot(x-site.x,z-site.z)<margin+2.2f)return false;
                for(const Stop& site:rescueStops())if(std::hypot(x-site.x,z-site.z)<margin+1.87f)return false;
                for(const Stop& site:returnBoatStops())if(std::hypot(x-site.x,z-site.z)<margin+2.05f)return false;
                for(const Stop& site:archiveLetterStops())if(std::hypot(x-site.x,z-site.z)<margin+1.26f)return false;
                return std::abs(x)<53.5f;
            };
            const auto plant=[&](float x,float z,float h,float variety,bool tree){
                const float y=wardGround(x,z);
                if(y<WATER+.015f||!clearSite123(x,z,tree?3.65f:1.47f))return;
                out.push_back({{x,y,z},h,variety,tree});
            };
            // Four signature purple willows survive; no rows of matching trees.
            // Taller dark trees break the ridgeline; the low warm ones sit at the
            // outer edge of specific groups rather than in evenly spaced scatter.
            constexpr float silhouettes[][4]={
                {-29.2f,-20.8f,3.27f,0},{-34.9f,-22.9f,4.44f,3},{-39.2f,-21.8f,2.64f,3},
                {-47.4f,-14.9f,3.20f,4},{-36.3f,-6.3f,3.99f,3},{-44.9f,9.18f,4.31f,0},
                {-36.8f,10.1f,2.98f,4},{-34.4f,22.2f,3.62f,3},{-43.9f,30.3f,4.44f,3},
                {-48.0f,28.1f,2.53f,4},{-49.1f,48.5f,3.15f,0},{-31.0f,53.1f,3.04f,3},
                {14.1f,-19.5f,3.51f,4},{19.7f,-16.1f,4.83f,3},{23.0f,-16.75f,2.41f,4},
                {34.8f,-6.2f,3.83f,3},{42.3f,5.78f,3.1f,0},{46.2f,11.8f,3.76f,3},
                {44.0f,20.2f,2.95f,4},{37.4f,23.9f,4.38f,3},{38.0f,46.4f,3.13f,3},
                {46.7f,44.85f,2.84f,4},{25.4f,56.4f,3.13f,3}
            };
            for(const auto& loc:silhouettes)plant(loc[0],loc[1],loc[2],loc[3],true);
            constexpr float bankX[]={-48.f,-36.f,-28.f,-18.7f,-7.5f,9.3f,15.3f,23.f,37.f,49.f};
            for(int inlet=0;inlet<2;++inlet)for(int bank:{-1,1})for(size_t group=0;group<std::size(bankX);++group){
                const uint32_t grain=static_cast<uint32_t>(113*inlet+group*31+(bank>0?327:0));
                if(rand01(grain+44)<.25f)continue;
                const int count=group%3==1?2:3;
                for(int k=0;k<count;++k){
                    const float x=bankX[group]+(k-1.f)*.84f+(rand01(grain+k*59)-.5f)*.46f;
                    const float center=inlet?(35.f+std::sin(x*.079f)*7.1f):(1.2f+std::sin(x*.084f)*4.1f);
                    // Follow the actual rendered contour, skip dry banks and
                    // break at established lamp and rescue approach lines.
                    if(wardGround(x,center)>WATER+.19f)continue;
                    const float target=WATER+.19f+.31f*rand01(grain+k*37+12);
                    float a=0.f,b=13.f;
                    if(wardGround(x,center+bank*b)<target)continue;
                    for(int j=0;j<9;++j){
                        const float c=(a+b)*.5f;
                        if(wardGround(x,center+bank*c)<target)a=c;else b=c;
                    }
                    const float z=center+bank*(b+.14f*rand01(grain+102+k*19));
                    const float size=mix(.46f,1.04f,rand01(grain+k*53+51));
                    plant(x,z,size,1.f,false);
                }
            }
            // The high dry shoulder keeps space between compact, wind-sheared
            // shrubs; it is deliberately barer than the low ribbon of salt reeds.
            constexpr float shoulders[][2]={{-11.6f,-29.5f},{-17.4f,-28.1f},{-24.9f,-25.1f},{-24.7f,-22.8f},
                {-30.6f,-15.0f},{-31.1f,-13.2f},{-41.f,-5.1f},{-39.f,10.8f},{37.f,34.2f},
                {13.6f,-13.5f},{25.f,-7.1f},{40.2f,10.2f},{40.7f,13.4f},{51.0f,27.f},
                {-37.f,45.f},{-38.1f,47.1f},{25.9f,48.4f},{23.8f,47.5f}};
            for(size_t i=0;i<std::size(shoulders);++i)
                plant(shoulders[i][0],shoulders[i][1],mix(.52f,1.08f,rand01(107u+29u*uint32_t(i))),2.f,false);
            for(uint32_t i=0;i<168;i+=3){
                const float x=mix(-53.f,53.f,rand01(113u+i*87u)),z=mix(-37.f,99.f,rand01(771u+i*89u));
                if(z<69.f||std::abs(x)<15.f)continue;
                plant(x,z,mix(1.25f,3.11f,rand01(i+313u)),i%2?3.f:4.f,true);
            }
            return out;
        }();
        for(const auto& p:basalt)append(p.at,[&,item=&p](float x,float y,float pix){
            const float h=pix*item->size;
            if(h<4.f||r.groundOccludes(item->at,item->size))return;
            const bool mirror=std::sin(item->at.x*2.f+item->at.z)<0.f;
            const float alpha=mix(.61f,.90f,smooth((h-5.f)/25.f));
            const V dark=rgb(38,49,70);
            r.ellipse(x+h*.035f,y-h*.004f,h*(item->tree?.30f:.24f),
                h*(item->tree?.061f:.043f),dark,.24f*alpha);
            if(item->tree){
                const bool willow=item->hue<.5f;
                r.sprite(willow?Picture::DawnProps:Picture::Scenery,willow?0:(item->hue>3.5f?1:0),
                    x,y,h,mirror,std::sin(clock*.84f+item->at.z)*.45f,alpha);
                return;
            }
            Cutout tuft(r,x,y,h*.025f,mirror);
            const V pen=rgb(48,63,73);
            if(item->hue<1.5f){
                tuft.p("M -22 0 L -34 -11 L -22 -9 L -17 -18 L -13 -9 L -7 -31 L -3 -16 L 2 -30 L 6 -12 L 16 -24 L 13 -7 L 27 -13 L 22 -4 L 32 -7 L 27 -1 Z",rgb(70,109,110),1.22f,pen,alpha);
                tuft.p("M -18 -2 L -19 -12 L -11 -8 L -10 -23 L -5 -9 L 8 -17 L 6 -7 L 20 -13 L 12 -3 L 22 -2 Z",rgb(118,143,126),.8f,pen,alpha);
                tuft.p("M -11 -4 L -16 -28 L -21 -35 M 1 -4 L 3 -31 L 6 -41 M 13 -3 L 22 -24 L 29 -30",clear,1.47f,rgb(159,145,106),alpha);
                tuft.p("M -24 -34 L -24 -41 L -20 -42 L -18 -35 L -20 -32 Z M 3 -41 L 5 -47 L 9 -47 L 9 -41 L 5 -38 Z M 27 -30 L 30 -36 L 33 -36 L 32 -31 L 28 -28 Z",rgb(211,187,131),.72f,pen,alpha);
            }else{
                tuft.p("M -30 -2 L -29 -10 L -20 -12 L -21 -19 L -13 -18 L -10 -25 L -3 -22 L 2 -32 L 9 -30 L 14 -23 L 22 -22 L 25 -16 L 21 -11 L 33 -10 L 33 -3 L 17 0 Z",rgb(87,104,100),1.24f,pen,alpha);
                tuft.p("M -21 -16 L -15 -19 L -11 -24 L -7 -20 L 2 -27 L 1 -20 L -6 -15 L -11 -14 Z M 3 -22 L 8 -29 L 11 -26 L 15 -25 L 18 -20 L 11 -18 L 5 -19 Z M 14 -10 L 23 -13 L 31 -9 L 26 -6 Z",rgb(140,138,108),.73f,pen,alpha);
                tuft.p("M -18 -2 L -11 -8 L -4 -13 M -6 -2 L 5 -15 L 10 -22 M 7 -2 L 17 -8 L 24 -8",clear,1.12f,rgb(171,146,107),alpha);
            }
        });
    }else if(g.s.chapter==4){
        for(const auto& prop:archiveDecorations){
            // Keep one garden at the landing and a second resting place up
            // north. The playable witnesses have their own architecture.
            if(prop.cell==0||prop.cell==3||(prop.cell==1&&prop.z>0.f&&prop.z<64.f))continue;
            if(prop.cell==2&&prop.z> -10.f&&prop.z<5.f)continue;
            const V furnishing131{prop.x,archiveCastGround(prop.x,prop.z),prop.z};
            if(horizontal(g.s.at,furnishing131)>26.f||r.groundOccludes(furnishing131,prop.height*.5f))continue;
            append(furnishing131,[&,item=&prop](float x,float y,float pix){
                drawArchiveProp(r,*item,x,y,pix*item->height,clock);
            });
        }
    }else if(g.s.chapter==1&&!g.aboardRecall()&&!r.drewShipGatesInWorld()){
        for(float z:ShipBulkheadZ){
            bool locked=z<0?!bit(g.s.crew,0):!g.s.reactor;
            if(locked)append({0,0,z},[&](float x,float y,float pix){station2D(r,x,y,pix*.046f,rgb(238,181,118),true);});
        }
    }
    g.forStops([&](const Stop& p){
        if(!g.visible(p))return;
        V at=g.locate(p);
        if(g.s.chapter==3&&(p.kind==Kind::DawnFerry||p.kind==Kind::ReturnBoat))
            at.y=wardGround(at.x,at.z);
        if(g.s.chapter==4&&(p.kind==Kind::ArchiveEpilogue||p.kind==Kind::ReturnLetters||
            p.kind==Kind::ArchiveWitness||p.kind==Kind::DispatchDesk||p.kind==Kind::DispatchArena||
            p.kind==Kind::RelayTerminal))at.y=archiveCastGround(at.x,at.z);
        append(at,[&,item=&p,at](float x,float y,float pix) {
            if(r.groundOccludes(at,4.9f))return;
            if(item->kind==Kind::Beacon){
                const float height=pix*shoreStopCel(*item).height;
                if(!r.drewTideLanternsInWorld()){
                    r.ellipse(x,y,pix*1.41f,pix*.39f,rgb(23,44,60),.38f);
                    r.sprite(Picture::Scenery,3,x,y,height);
                }
                const float level=shoreBeaconLampLevel(g.s.ending,0,dressing.beaconAge);
                if(level>0){
                    const V tint=shoreBeaconTint(g.s.ending);
                    float lantern=y-height*.79f;
                    if(r.drewTideLanternsInWorld()){
                        const float datum=std::max(at.y,shoreSurfaceGrid().height(at.x,at.z));
                        if(!r.project({at.x,datum+6.22f,at.z},x,lantern))return;
                    }
                    const float pulse=.91f+.09f*std::sin(clock*(g.s.ending==1?1.7f:3.3f));
                    for(int ring=3;ring>=1;ring--)
                        r.ellipse(x,lantern,pix*(.14f+ring*.14f),pix*(.10f+ring*.102f),tint,level*pulse*.106f);
                    r.ellipse(x,lantern,pix*.095f,pix*.069f,tint,level*pulse*.72f);
                }
            }
            else if(item->kind==Kind::ShoreRadio){
                if(r.drewShoreRadiosInWorld())return;
                const bool needle=item->index==1||item->index==2,desk=item->index==3;
                const bool recorded=g.visited(*item);
                const float beat=needle?g.shoreRadio.phase(item->index-1,g.time):0.f;
                const bool open=needle&&!recorded&&g.shoreRadio.ready(item->index-1,g.time);
                const V tint=open?rgb(255,213,135):recorded?rgb(141,237,209):item->color;
                const V navy=rgb(26,51,69);
                if(item->index==0||desk){
                    // Gameplay uses the solid console. Match that console in
                    // the cinematic fallback and let each visible foot end on
                    // the sampled terrain, not on a screen-space floating oval.
                    const auto radio=shoreRadioHousing(*item);
                    const auto& bank=shoreSurfaceGrid();
                    const V bronze=rgb(157,130,87),porcelain=rgb(198,187,150);
                    for(float u:{-radio.halfWidth+.11f,radio.halfWidth-.11f}){
                        for(float v:{-.36f,.35f}){
                            V foot=radio(u,0,v);
                            foot.y=bank.height(foot.x,foot.z)+.018f;
                            const V shoe=radio(u,.23f,v);
                            float fx,fy,sx,sy;
                            if(r.project(foot,fx,fy)&&r.project(shoe,sx,sy)){
                                r.ellipse(fx,fy,pix*.143f,pix*.037f,navy,.29f);
                                r.line(fx,fy,sx,sy,navy,.97f,pix*.109f);
                                r.line(fx,fy-.019f*pix,sx,sy,bronze,.87f,pix*.047f);
                            }
                        }
                    }
                    Cutout c(r,x,y,pix*.035f);
                    c.p(desk?"M -20 -8 L -16 -18 L 18 -19 L 22 -8 L 14 -6 L -15 -6 Z":
                        "M -18 -8 L -16 -16 L 16 -17 L 19 -8 L 16 -6 L -16 -6 Z",
                        rgb(92,125,122),1.45f,navy);
                    c.p("M -17 -16 L -13 -25 L 13 -27 L 19 -19 L 15 -16 Z",rgb(53,83,86),1.07f,navy);
                    c.p("M -17 -16 L -13 -25 L 13 -27 M -17 -8 L 17 -8",clear,1.05f,bronze);
                    if(desk){
                        c.p("M -13 -20 L -12 -24 L -6 -25 L -5 -21 Z",porcelain,.76f,navy);
                        c.p("M 5 -22 L 13 -23 L 16 -20 L 8 -19 Z",bronze,.85f,navy);
                        c.e(8,-21,1.07f,.78f,navy);
                        c.e(12,-21.5f,1.07f,.78f,navy);
                    }else{
                        c.p("M -10 -22 L -9 -28 L -7 -29 L -7 -22 Z M 7 -23 L 7 -29 L 10 -27 L 11 -23 Z",porcelain,.87f,navy);
                        c.e(-4,-20,1.2f,.71f,tint,.82f);
                        c.e(2,-20,1.2f,.71f,tint,.74f);
                    }
                }else{
                    r.ellipse(x,y,pix*1.22f,pix*.36f,navy,.40f);
                    station2D(r,x,y,pix*.033f,tint,false);
                }
                if(item->index==0)r.noteShoreFallback(0);
                const float height=pix*(desk?1.84f:2.93f),lamp=y-height;
                r.line(x,y-pix*.72f,x,lamp,navy,.98f,pix*.14f);
                for(const float direction:{-1.f,1.f}){
                    const float tip=x+direction*pix*.59f;
                    r.line(x,lamp+pix*.31f,tip,lamp,navy,.97f,pix*.104f);
                    r.line(x,lamp+pix*.31f,tip,lamp,tint,.91f,pix*.038f);
                }
                r.circle(x,lamp,pix*.15f,tint);
                r.ellipse(x,lamp,pix*.46f,pix*.33f,tint,open?.47f:.16f);
                if(needle&&!recorded){
                    const float wave=smooth(beat);
                    r.ellipse(x,lamp,pix*(.20f+.68f*wave),pix*(.18f+.36f*wave),tint,.68f*(1-wave),false);
                }
                if(desk&&recorded&&g.s.side&ShoreRadioPublic)
                    for(int i=-1;i<=1;i++)r.circle(x+pix*.26f*i,lamp+pix*.48f,pix*.083f,tint,.92f);
            }
            else if(item->kind==Kind::RecallGate||item->kind==Kind::RecallPanel||item->kind==Kind::RecallBridge){
                const bool gate=item->kind==Kind::RecallGate,bridge=item->kind==Kind::RecallBridge;
                if(gate&&!item->index&&r.drewRecallBuoy())return;
                const V tint=bridge?(g.recallAligned()?item->color:rgb(158,160,184)):item->color;
                r.ellipse(x,y,pix*1.28f,pix*.37f,rgb(21,33,56),.58f);
                if(gate&&!item->index)r.sprite(Picture::TideProps,3,x,y,pix*4.12f);
                else station2D(r,x,y,pix*(bridge?.046f:.035f),tint,gate);
                r.ellipse(x,y-pix*.98f,pix*.53f,pix*.33f,tint,.15f+.11f*std::sin(clock*2.f+item->z));
                if(bridge)person2D(r,x+pix*1.99f,y+pix*.09f,pix,8,clock,0,0,false,false,false,false);
            }
            else if(item->kind==Kind::Crew){
                if(!r.drewCrewInWorld())
                    person2D(r,x,y,pix,item->index+1,clock,0,0,false,false,false,false);
            }else if(item->kind==Kind::ShipOrder){
                const bool read=g.visited(*item);
                const V tint=read?rgb(149,224,192):item->color;
                if(!r.drewShipStationsInWorld()){
                    station2D(r,x,y,pix*.031f,tint,false);
                    r.ellipse(x,y-pix*.91f,pix*.56f,pix*.24f,tint,.15f+.11f*std::sin(clock*3.f),false);
                }
                if(item->index==1&&!read){
                    float px,py,scale;
                    if(canvasPoint(r,ShipOrderEchoPad+V{0,.025f,0},px,py,scale)){
                        const bool linked=g.shipOrderEchoOnPad();
                        const V pad=linked?rgb(154,238,214):rgb(255,207,111);
                        r.ellipse(px,py,scale*1.14f,scale*.41f,pad,linked?.29f:.10f);
                        r.ellipse(px,py,scale*1.14f,scale*.41f,pad,.84f,false);
                        r.ellipse(px,py,scale*.80f,scale*.28f,pad,linked?.72f:.35f,false);
                    }
                }
            }else if(g.s.chapter==1){
                if(!r.drewShipStationsInWorld()||!isShipServiceConsole(item->kind))
                    station2D(r,x,y,pix*.030f,item->color,false);
            }
            else if(item->kind==Kind::RescueDesk||item->kind==Kind::RescueLanding){
                if(item->kind==Kind::RescueDesk?r.drewWardBuilding():r.drewWardReceiving())return;
                const float h=pix*(item->kind==Kind::RescueDesk?4.2f:5.4f);
                r.ellipse(x,y,h*.32f,h*.09f,rgb(30,24,54),.42f);
                r.sprite(Picture::DawnProps,item->kind==Kind::RescueDesk?4:2,x,y,h);
                r.ellipse(x,y-h*.53f,pix*.65f,pix*.66f,item->color,.29f);
            }
            else if(item->kind==Kind::DispatchDesk||item->kind==Kind::DispatchArena){
                const bool arena=item->kind==Kind::DispatchArena;
                const float height=pix*(arena?5.1f:4.75f);
                r.archiveObject121(arena?3:0,at,x,y,height,arena?5.1f:4.75f,item->index!=0);
                r.ellipse(x,y-height*.60f,pix*.60f,pix*.72f,item->color,.26f);
                if(item->index&&g.s.dispatchChoice){
                    const V tint=g.s.dispatchChoice==1?rgb(255,218,142):rgb(146,234,221);
                    for(int i=-1;i<=1;i++)r.circle(x+pix*i*.21f,y-height*.67f,pix*.085f,tint,.83f);
                }
            }
            else if(item->kind>=Kind::HarborSignal&&item->kind<=Kind::HarborDock){
                const bool station=item->kind==Kind::HarborSignal;
                const bool dock=item->kind==Kind::HarborDock;
                const int frame=station?0:dock?3:2;
                const float height=pix*(station?5.05f:dock?4.1f:3.5f);
                if(r.drewShoreLandmarksInWorld()){
                    if(horizontal(g.s.at,at)>23.f)return;
                }else{
                    r.ellipse(x,y,height*.38f,height*.10f,rgb(30,53,67),.44f);
                    r.sprite(Picture::TideProps,frame,x,y,height,dock&&item->index==2);
                }
                if(station||g.visited(*item)||dock)
                    r.ellipse(x,y-height*.64f,pix*.52f,pix*.57f,item->color,.26f);
            }
            else if(item->kind>=Kind::RiftStation&&item->kind<=Kind::RiftArena){
                const bool station=item->kind==Kind::RiftStation,arenaMark=item->kind==Kind::RiftArena;
                const float h=pix*(station?4.9f:arenaMark?2.8f:3.6f);
                if(r.drewShoreLandmarksInWorld()){
                    if(horizontal(g.s.at,at)>23.f)return;
                }else{
                    r.ellipse(x,y,h*.33f,h*.088f,rgb(24,54,67),.45f);
                    r.sprite(Picture::RiftProps,station?0:arenaMark?3:1,x,y,h,arenaMark);
                }
                if(g.visited(*item)||station)r.ellipse(x,y-h*.53f,pix*.49f,pix*.54f,item->color,.25f);
            }
            else if(item->kind==Kind::RelayTerminal||item->kind==Kind::RelayOutput){
                const bool output=item->kind==Kind::RelayOutput;
                if(!output&&g.s.chapter==4&&item->index==1){
                    const bool lit127=g.visited(*item);
                    const V tint127=lit127?rgb(161,232,210):rgb(243,197,118);
                    for(float side127:{-1.f,1.f}){
                        float ax127,ay127;
                        if(r.project(at+V{side127*.61f,1.94f,0},ax127,ay127)){
                            r.ellipse(ax127,ay127,pix*.25f,pix*.25f,tint127,lit127?.38f:.19f);
                            r.circle(ax127,ay127,pix*.072f,tint127,.82f);
                        }
                    }
                    return;
                }
                const float tall=pix*(output?4.4f:3.6f);
                r.ellipse(x,y,tall*.31f,tall*.08f,rgb(32,38,67),.4f);
                r.sprite(Picture::WellAssets,output?2:0,x,y,tall);
                if(g.visited(*item)){
                    r.ellipse(x,y-tall*.58f,pix*.70f,pix*.59f,item->color,.25f);
                    r.circle(x,y-tall*.58f,pix*.12f,item->color,.92f);
                }
            }
            else if(item->kind>=Kind::WellConsole&&item->kind<=Kind::WellGate){
                const bool gate=item->kind==Kind::WellGate;
                const float tall=pix*(gate?6.4f:item->kind==Kind::WellSource?3.1f:3.8f);
                if(r.drewShoreLandmarksInWorld()){
                    if(horizontal(g.s.at,at)>23.f)return;
                }else{
                    r.ellipse(x,y,tall*.35f,tall*.09f,rgb(33,50,66),.32f);
                    r.sprite(Picture::WellAssets,gate?2:0,x,y,tall);
                }
                if(gate&&!g.s.wellMethod){
                    const float power=sat(g.well.charge/WellChargeTime);
                    const V light=mix(rgb(165,153,129),rgb(133,245,213),power);
                    for(int i=-1;i<=1;i++){
                        const float barX=x+tall*(.025f+i*.079f);
                        r.line(barX,y-tall*.38f,barX,y-tall*.12f,light,.15f+power*.19f,pix*.23f);
                        r.line(barX,y-tall*.38f,barX,y-tall*.12f,light,.44f+power*.31f,pix*.051f);
                    }
                }
                if(item->kind!=Kind::WellConsole&&(gate?g.s.wellMethod!=0:g.s.wellPower)){
                    const V tint=g.s.wellChoice==2?rgb(184,182,255):rgb(137,243,211);
                    r.ellipse(x,y-tall*.69f,pix*.63f,pix*.76f,tint,.23f);
                    r.circle(x,y-tall*.69f,pix*.15f,tint,.78f);
                }
            }
            else if(item->kind>=Kind::TideHub&&item->kind<=Kind::TideDock){
                if(item->kind==Kind::TideHub&&r.drewTidePostInWorld())return;
                const bool hut=item->kind==Kind::TideHub||item->kind==Kind::TideEscort;
                const bool relay=item->kind==Kind::TideRelay||item->kind==Kind::TideReceiver;
                const float tall=pix*(item->kind==Kind::TideHub?6.4f:hut?4.3f:relay?3.25f:5.1f);
                const float shift=hut?-pix*1.3f:item->kind==Kind::TideFlight?pix*1.12f:0.f;
                if(item->kind!=Kind::TideHub&&r.drewShoreLandmarksInWorld()){
                    if(horizontal(g.s.at,at)>23.f)return;
                }else{
                    r.ellipse(x+shift,y,tall*.35f,tall*.073f,rgb(42,72,78),.28f);
                    r.sprite(Picture::TideProps,hut?0:relay?2:3,x+shift,y,tall, item->kind==Kind::TideEscort);
                    if(item->kind==Kind::TideHub)r.noteShoreFallback(1);
                }
                if(relay){
                    const float alpha=g.visited(*item)?.66f:.41f+.11f*std::sin(clock*3.f+item->z);
                    r.ellipse(x+pix*.35f,y-tall*.65f,pix*.50f,pix*.46f,item->color,alpha*.4f);
                    r.circle(x+pix*.35f,y-tall*.65f,pix*.24f,item->color,alpha);
                }
            }
            else if(item->kind==Kind::WitnessHall||item->kind==Kind::WitnessSource){
                const bool hall=item->kind==Kind::WitnessHall;
                const float tall=pix*(hall?5.6f:3.95f),head=y-tall*.58f;
                r.archiveObject121(hall?0:3,at,x,y,tall,hall?5.6f:3.95f,item->x>0);
                r.ellipse(x,head,pix*.55f,pix*.42f,item->color,.28f);
                if(hall)person2D(r,x+pix*2.15f,y+pix*.07f,pix,2,clock,0,0,false,false,false,false);
            }
            else if(g.s.chapter==4&&item->kind==Kind::ArchiveWitness){
                // The interactive mark remains exactly on the original floor.
                // Rain sits on the outboard glass, never on a screen-space card.
                const bool post131=item->index!=0;
                const bool filed131=g.visited(*item)&&(g.preview||!g.saveFailed);
                const float range131=horizontal(g.s.at,at);
                if(range131>24.f)return;
                const float falloff131=1.f-smooth((range131-13.f)/11.f);
                if(!post131){
                    const float paneX131=-archiveWidth(at.z)-.40f;
                    for(int drop131=0;drop131<13;++drop131){
                        const float flow131=clock*(.29f+.09f*float(drop131%4))+.3849f*float(drop131);
                        const float age131=flow131-std::floor(flow131);
                        const float z131=at.z-1.24f+.117f*float(drop131);
                        const float y131=at.y+2.21f-1.19f*age131;
                        float ax131,ay131,bx131,by131;
                        const V bead131{paneX131,y131,z131};
                        if(r.project(bead131,ax131,ay131)&&r.project(bead131+V{0,.08f,.011f},bx131,by131))
                            r.line(ax131,ay131,bx131,by131,rgb(191,235,247),falloff131*.64f*
                                smooth(age131*8.f)*smooth((1.f-age131)*5.f),std::clamp(pix*.016f,.75f,1.45f));
                    }
                }
                const float sealX131=post131?archiveWidth(at.z)+1.075f:-archiveWidth(at.z)-.39f;
                const V seal131{sealX131,at.y+(post131?.52f:1.4f),at.z+(post131?0.f:.72f)};
                float u131,v131,p131;
                if(canvasPoint(r,seal131,u131,v131,p131)){
                    const float badge131=std::clamp(p131*.095f,1.2f,8.f);
                    r.circle(u131,v131,badge131,post131?rgb(255,205,118):rgb(152,231,234),
                        falloff131*(filed131?.98f:.64f),filed131);
                }
                return;
            }
            else if(g.s.chapter==4&&item->kind==Kind::ArchiveMast&&r.drewArchiveMasts()){
                // The physical hoist, lamp and socket write depth together with
                // the actor. Do not paint a second full-height tower over them.
                return;
            }
            else if(g.s.chapter==4){
                const bool mast=item->kind==Kind::ArchiveMast,core=item->kind==Kind::ArchiveCore;
                const bool lobby=item->kind==Kind::ArchiveLobby,lift=item->kind==Kind::ArchiveLift;
                // The top stop is a landing, not another tower. Its plate and
                // return handle are part of the static geometry, also in play.
                if(lift&&item->index==1){
                    const V handle126{at.x+1.53f,archiveCastGround(at.x+1.53f,at.z-.89f)+1.16f,at.z-.89f};
                    float hx126,hy126;
                    if(pix>=3.f&&r.project(handle126,hx126,hy126)){
                        const V tone126=archiveDocket(g.s.dawnChoice).color;
                        const float breath126=.60f+.24f*std::sin(clock*2.8f);
                        r.ellipse(hx126,hy126,pix*.18f,pix*.12f,tone126,.21f*breath126);
                        r.circle(hx126,hy126,std::max(.8f,pix*.033f),tone126,breath126);
                    }
                    return;
                }
                if((lobby&&r.drewArchiveCounter())||(core&&r.drewArchiveCollector())||
                   (item->kind==Kind::ArchiveEpilogue&&r.drewSeaHorn()))return;
                if(item->kind==Kind::ReturnLetters&&item->index==0){
                    drawLettersFurniture(r,g,0,x,y,pix,clock,dressing.mailBeat118);return;
                }
                const bool kiosk=lobby||item->kind==Kind::ArchiveWitness||item->kind==Kind::ReturnLetters;
                const float tall=pix*(mast?7.4f:core?3.4f:kiosk?5.2f:3.6f);
                const bool bench121=item->kind==Kind::ArchiveEpilogue;
                r.archiveObject121(kiosk?0:bench121?2:3,at,x,y,tall,mast?7.4f:core?3.4f:kiosk?5.2f:3.6f);
                if(!bench121)r.ellipse(x,y-tall*.69f,pix*.48f,pix*.44f,item->color,g.visited(*item)?.28f:.13f);
                if(lobby||lift){
                    const auto& docket=archiveDocket(g.s.dawnChoice);
                    const float beacon=y-tall*.38f,beat=.77f+.13f*std::sin(clock*2.8f);
                    for(int i=-1;i<=1;i++)
                        r.ellipse(x+pix*i*.16f,beacon,pix*.063f,pix*.044f,docket.color,beat);
                    r.ellipse(x,beacon,pix*.69f,pix*.25f,docket.color,.15f*beat);
                }
            }
            else if(g.s.chapter==3&&item->kind==Kind::DawnPump){
                drawCanalPump(r,g,*item,x,y,pix,clock,title);
            }
            else if(g.s.chapter==3&&item->kind==Kind::DawnBreaker){
                const V metal=rgb(47,69,89),iron=rgb(96,130,143);
                const float top=y-pix*1.72f;
                const bool live=g.visited(*item),charging=g.westCharge>0;
                const bool ready=charging&&(g.s.dawn&DawnWardOpen)&&horizontal(g.s.at,at)<=DawnWestReceiverRange&&
                    std::abs(g.s.at.y-at.y)<=2.6f&&g.clearPath(g.s.at,at);
                const bool urgent=charging&&g.westCharge<3.f;
                const V tint=urgent?rgb(255,160,76):dawnFeedTint(0);
                const float level=live?.92f:charging?.69f+.28f*std::sin(clock*(urgent?9.6f:5.7f)):.16f;
                r.ellipse(x,y-.16f*pix,pix*.51f,pix*.16f,metal,.43f);
                r.line(x,y-pix*.22f,x,top,metal,.98f,pix*.29f);
                r.line(x+pix*.09f,y-pix*.26f,x+pix*.09f,top,iron,.87f,pix*.076f);
                r.card(x-pix*.27f,top-pix*.21f,pix*.54f,pix*.39f,pix*.07f,metal,.96f,iron);
                r.ellipse(x,top,pix*.61f,pix*.42f,tint,level*.28f);
                r.ellipse(x,top,pix*.17f,pix*.10f,tint,level);
                if(charging){
                    const float fill=sat(g.westCharge/DawnWestChargeTime);
                    r.line(x,y-.30f*pix,x,y-(.30f+fill*1.12f)*pix,tint,.94f,pix*.086f);
                    if(ready)for(int s:{-1,1}){
                        r.line(x+s*pix*.38f,top-pix*.16f,x+s*pix*.38f,top+pix*.16f,tint,level,pix*.054f);
                        r.circle(x+s*pix*.38f,top,pix*.076f,tint,level);
                    }
                }
            }
            else if(g.s.chapter==3&&item->kind==Kind::DawnRecord&&item->index==0){
                drawDawnWatchPavilion(r,x,y,pix,g.s.dawnChoice,clock);
            }
            else if(g.s.chapter==3){
                if(item->kind==Kind::DawnWard&&r.drewWardBuilding()){
                    if(dressing.dawnAllocationAge>=DawnAllocationDistrict&&dressing.dawnAllocationAge<DawnAllocationLift)
                        person2D(r,x+pix*2.60f,y+pix*.23f,pix,3,clock,0,0,false,true,false,false);
                    return;
                }
                if(item->kind==Kind::ReturnLetters&&(item->index==1||item->index==2)){
                    drawLettersFurniture(r,g,item->index,x,y,pix,clock);return;
                }
                if(item->kind==Kind::DawnFerry||item->kind==Kind::ReturnBoat){
                    quay123(r,g,*item,x,y,pix,clock);return;
                }
                const int cell=(item->kind==Kind::ReturnLetters)?4:item->kind==Kind::DawnWard?2:
                    item->kind==Kind::DawnTower?3:
                    (item->kind==Kind::DawnLink||item->kind==Kind::ArchiveLift)?4:0;
                const float height=pix*(cell==2?6.2f:cell==3?6.7f:cell==4?4.4f:3.5f);
                const float offset=item->kind==Kind::DawnTower?pix*1.6f:0.f;
                const bool fadeTower=item->kind==Kind::DawnTower&&(g.s.dawn&DawnFight)&&
                    !bit(g.s.dead,RegulatorId);
                const float visibility=fadeTower?mix(1.f,.27f,smooth(sat((g.s.at.z-70.f)/4.f))):1.f;
                r.ellipse(x,y,height*.24f,height*.071f,rgb(19,24,53),.47f*visibility);
                r.sprite(Picture::DawnProps,cell,x+offset,y,height,false,0,visibility);
                const bool active=g.visited(*item);
                const float f=.67f+.19f*std::sin(clock*2.f+item->z);
                r.ellipse(x,y-height*.55f,pix*.34f,pix*.25f,item->color,(active?.68f:f*.48f)*visibility);
                r.ellipse(x,y-height*.55f,pix*.69f,pix*.48f,item->color,(active?.18f:f*.22f)*visibility);
                if(item->kind==Kind::DawnWard&&(g.s.dawn&DawnBothPumps)==DawnBothPumps){
                    const float level=g.s.dawnChoice?dawnStationLevel(g.s.dawnChoice,0,dressing.dawnAllocationAge):.62f;
                    const V tint=g.s.dawnChoice?dawnAllocationTint(g.s.dawnChoice):rgb(127,226,255);
                    for(int ring=3;ring>=1;ring--)
                        r.ellipse(x+pix*.36f,y-height*.54f,pix*(.52f+ring*.25f),pix*(.39f+ring*.22f),
                            tint,.115f*level*f);
                    if(dressing.dawnAllocationAge>=DawnAllocationDistrict&&dressing.dawnAllocationAge<DawnAllocationLift)
                        person2D(r,x+pix*2.60f,y+pix*.23f,pix,3,clock,0,0,false,true,false,false);
                }
                if(item->kind==Kind::ArchiveLift&&g.s.dawnChoice){
                    const V tint=dawnAllocationTint(g.s.dawnChoice);
                    const float stage=dressing.dawnAllocationAge;
                    const float lift=stage<0?1.f:smooth((stage-DawnAllocationLift)/.53f);
                    r.ellipse(x,y-height*.48f,pix*1.52f,pix*.797f,tint,lift*f*.47f,false);
                    r.ellipse(x,y-height*.48f,pix*.56f,pix*.42f,tint,lift*f*.31f);
                }
            }else{
                if(item->kind==Kind::Vault&&r.drewClockGate())return;
                if(item->kind==Kind::Echo&&(item->index==2||item->index==3)&&r.drewNorthernRecorders())return;
                const auto art=shoreStopCel(*item);
                const float height=pix*(art.frame<0?4.6f:art.height);
                if(item->kind!=Kind::Course&&!(art.frame==3&&r.drewTideLanternsInWorld())&&(!r.drewShoreLandmarksInWorld()||art.frame<0))
                    r.sprite(Picture::Scenery,art.frame<0?4:art.frame,x,y,height);
                if(item->kind!=Kind::Course&&!g.visited(*item))
                    r.ellipse(x,y-height*.76f,pix*.21f,pix*.21f,item->color,.31f);
            }
        },false,true,p.kind==Kind::Crew?castHeight(1.f,p.index+1):3.8f);
    });
    if(g.s.chapter==2&&!r.drewShoreLandmarksInWorld()){
        const V tower=g.locate(shoreStops()[4]);
        for(int i=0;i<3;i++)append(shoreBeaconLantern(tower,i),[&,i](float x,float y,float pix){
            const V iron=rgb(43,57,69);
            const float lamp=y-pix*1.48f,half=pix*.203f;
            const float level=shoreBeaconLampLevel(g.s.ending,i,dressing.beaconAge);
            const V tint=shoreBeaconTint(g.s.ending);
            const V bronze=rgb(159,134,93);
            r.ellipse(x,y,pix*.40f,pix*.13f,rgb(39,64,66),.32f);
            r.line(x,y-pix*.06f,x,lamp,iron,.96f,pix*.094f);
            r.line(x+pix*.028f,y-pix*.13f,x+pix*.028f,lamp,bronze,.65f,pix*.026f);
            r.card(x-half,lamp-pix*.134f,2*half,pix*.254f,pix*.04f,iron,.98f,bronze);
            r.line(x-half,lamp-pix*.15f,x,lamp-pix*.33f,iron,.98f,pix*.061f);
            r.line(x,lamp-pix*.33f,x+half,lamp-pix*.15f,iron,.98f,pix*.061f);
            r.ellipse(x,lamp,pix*.116f,pix*.074f,rgb(124,143,143),.77f);
            if(level>.001f){
                const float glow=.91f+.09f*std::sin(clock*(g.s.ending==1?1.5f+i*.43f:3.1f));
                for(int ring=3;ring>=1;ring--)
                    r.ellipse(x,lamp,pix*(.17f+ring*.089f),pix*(.13f+ring*.065f),tint,level*glow*.10f);
                r.ellipse(x,lamp,pix*.124f,pix*.081f,tint,level*glow*.95f);
            }
        });
    }
    if(!dressing.castingOff123&&(g.s.chapter==3||(g.s.chapter==2&&g.visible(shoreStops()[10])))){
        const V berth=dressing.movingFerry?*dressing.movingFerry:dawnFerryPosition(g.s.chapter,g.s.chapter==3?1.f:0.f);
        append(berth,[&,berth](float x,float y,float pix){
            if(g.s.chapter==3&&!dressing.movingFerry){restFerry123(r,g,berth,x,y,pix,clock);return;}
            const float bob=std::sin(clock*2.4f)*pix*.065f;
            const bool mirrored=g.s.chapter==3;
            const V tint=dawnFerryTint(g.s.ending);
            r.ellipse(x,y+pix*.11f,pix*2.21f,pix*.36f,rgb(22,43,72),.31f);
            r.sprite(Picture::MaintenanceFerry,0,x,y-bob,pix*2.53f,mirrored,std::sin(clock*1.57f)*1.6f);
            r.ellipse(x+(mirrored?-1.f:1.f)*pix*.92f,y-pix*1.32f-bob,pix*.26f,pix*.22f,tint,.26f);
        });
    }
    if(g.s.chapter==3){
        const V ward=g.locate(dawnStops()[1]);
        for(int i=0;i<5;i++){
            const float step=(i+1)/6.f;
            V post=mix(V{-2.f,0,-26.f},ward,step);
            post.z-=1.2f*std::sin(step*PI);
            post.y=floorAt(3,post.x,post.z);
            append(post,[&,i](float x,float y,float pix){
                const V ice=rgb(136,212,255),metal=rgb(59,71,99);
                const float top=y-pix*.76f;
                r.ellipse(x,y,pix*.28f,pix*.11f,metal,.35f);
                r.line(x,y,x,top,metal,.96f,pix*.086f);
                r.ellipse(x,top,pix*.19f,pix*.14f,ice,.87f);
                const float glow=.25f+.17f*std::sin(clock*2.8f-i*.91f);
                r.ellipse(x,top,pix*.34f,pix*.26f,ice,glow);
            });
        }
    }
    if(g.s.chapter==2&&g.visible(shoreRadioStops()[3])){
        const V keeper=shoreRadioKeeper();
        append(keeper,[&,keeper](float x,float y,float pix){
            person2D(r,x,y,pix,3,clock,0,0,false,g.s.at.x<keeper.x,false,false);
        });
    }
    if(g.s.chapter==3&&(g.rescue.active||g.s.rescueStage==4)){
        const bool parked=g.s.rescueStage==4;
        const V position=wardPodLocation(g);
        append(position,[&,parked](float x,float y,float pix){
            const float hover=(.42f+.10f*std::sin(clock*4.1f))*pix;
            const V hue=g.rescue.active&&g.rescue.integrity<35?rgb(255,123,108):rgb(140,239,255);
            r.ellipse(x,y,pix*2.26f,pix*.69f,rgb(25,29,56),.47f);
            if(!r.drewWardPod()){
                r.ellipse(x,y-hover,pix*1.4f,pix*.41f,hue,.26f);
                r.sprite(Picture::RescueCapsule,0,x,y-hover,pix*3.15f,
                    std::sin(g.rescue.yaw-g.yaw)>.19f,std::sin(clock*2.5f)*.65f);
            }
            if(!parked&&g.rescue.ambush){
                const float shine106=g.time-g.rescue.sharedAt106-.39f;
                const float pulse106=shine106<0.f?0.f:smooth(shine106/.10f)*(1.f-smooth((shine106-.10f)/.45f));
                const V shell106=mix(hue,rgb(165,255,219),pulse106);
                r.ellipse(x,y-hover-pix*1.3f,pix*2.25f,pix*1.53f,shell106,.11f+.15f*pulse106);
                if(pulse106>.01f)r.ellipse(x,y-hover-pix*1.3f,pix*(2.23f+.48f*shine106),
                    pix*(1.53f+.29f*shine106),shell106,.95f*pulse106,false);
            }
        });
        if(g.rescue.active&&g.s.rescueStage==2){
            append(rescueTerminal(g.s.rescueRoute),[&](float x,float y,float pix){
                const V color=g.s.rescueRoute==1?rgb(198,166,244):
                    g.rescueClockReady()?rgb(255,224,135):rgb(144,179,228);
                r.sprite(Picture::WellAssets,0,x,y,pix*2.7f);
                r.ellipse(x,y-pix*1.66f,pix*.43f,pix*.57f,color,.51f);
                r.circle(x,y-pix*1.66f,pix*.15f,color,.95f);
                if(g.s.rescueRoute==2){
                    // Two hinged vanes settle horizontally for the gold window.
                    const bool lit106=g.rescueClockReady();
                    const float gap106=g.rescue.clock<RescueGoldIn106?RescueGoldIn106-g.rescue.clock:
                        lit106?0.f:RescueClockCycle-g.rescue.clock+RescueGoldIn106;
                    const float fold106=smooth(gap106/(RescueClockCycle-RescueGoldOut106+RescueGoldIn106));
                    const float half106=std::clamp(pix*.69f,9.f,29.f);
                    const float row106=y-pix*1.66f;
                    for(float dir106:{-1.f,1.f}){
                        const float tip106=x+dir106*half106*(1.14f-.39f*fold106);
                        const float up106=row106-half106*fold106*.82f;
                        r.line(x+dir106*half106*.35f,row106,tip106,up106,rgb(30,51,73),.92f,4.25f);
                        r.line(x+dir106*half106*.35f,row106,tip106,up106,color,.98f,2.05f);
                        r.circle(tip106,up106,2.9f,color,.90f,lit106);
                    }
                }
            });
        }
    }
    if(g.nearRegionalRelay(44.f)&&bit(g.s.relaySeen,g.s.chapter-3)){
        const bool dawn=g.s.chapter==3;
        const auto graph=g.regionalGrid();
        for(int i=0;i<(dawn?3:2);i++)append(graph.points[i],[&,i,live=graph.live[i]](float x,float y,float pix){
            r.ellipse(x,y,pix*.57f,pix*.20f,rgb(45,44,61),.39f);
            r.sprite(Picture::WellAssets,i==0?0:1,x,y,pix*(i==0?2.85f:1.6f),false,
                i==2?std::sin(g.relay.phase)*23.f:0.f);
            if(live)r.ellipse(x,y-pix*.8f,pix*.62f,pix*.61f,rgb(138,252,220),.26f);
        });
        if(!dawn)for(int i=0;i<2;i++)append(relayEchoMark(i),[&,i](float x,float y,float pix){
            const V color=i?rgb(251,191,113):rgb(199,175,251);
            r.sprite(Picture::WellAssets,3,x,y,pix*1.15f);
            r.ellipse(x,y-pix*.44f,pix*.77f,pix*.26f,color,.57f);
        });
    }
    if(!title){
        if(g.s.chapter==4&&(dressing.archiveCompanion||(bit(g.s.crew,0)&&!(g.s.finalArc&ArchiveConsent)))){
            const auto& hall=archiveStops()[1];
            const float x=hall.x+2.2f,z=hall.z-1.3f;
            const V at=dressing.archiveCompanion?*dressing.archiveCompanion:V{x,archiveCastGround(x,z),z};
            append(at,[&,at](float px,float py,float pix){
                if(r.groundOccludes(at,2.9f))return;
                person2D(r,px,py,pix,1,clock,dressing.archiveCompanionGait,0,
                    dressing.archiveCompanionGait!=0,dressing.reading127?at.x<g.s.at.x:
                    dressing.arrival126==2,false,false);
            });
        }
        if(g.trace.state==TraceState::Playing){
            const auto& echo=g.trace;
            append(echo.at,[&](float x,float y,float pix){
                const float remain=sat((EchoLength-echo.elapsed)*3.5f);
                r.ellipse(x,y,pix*.94f,pix*.25f,rgb(199,168,246),.50f*remain);
                float angle=wrap(echo.facing-g.yaw);
                person2D(r,x,y,pix,0,clock,echo.moving?echo.elapsed*14.f:0,
                    std::max(0.f,echo.pose),std::cos(angle)>.13f,std::sin(angle)<0,false,false,.66f*remain,false);
            },true);
        }
        for(int i=0;i<4;i++)if(!r.drewCrewInWorld()&&g.s.chapter==1&&!g.aboardRecall()&&bit(g.s.crew,i)){
            V at=g.followers[i];
            append(at,[&,i,at](float x,float y,float pix){
                person2D(r,x,y,pix,i+1,clock,horizontal(at,g.s.at)>2.5f?g.stride+i:0,0,true,false,false,false);
            },false,true,castHeight(1.f,i+1));
        }
        const bool ambush123=g.s.chapter==3&&g.rescue.active&&g.rescue.ambush;
        RescueSight123 sight123;
        if(ambush123){
            float pix123;
            if(canvasPoint(r,g.s.at,sight123.x,sight123.foot,pix123)){
                sight123.height=castHeight(pix123,0);
                sight123.depth=r.layerDistance(g.s.at);
                sight123.worldHero=r.drewPlayerInWorld();
            }
        }
        for(const auto& e:g.enemies)if(e.hp>0&&!g.shipGuardBehindDoor(e)&&(!dressing.hideRegulator||e.id!=RegulatorId))
            append(e.at,[&,enemy=&e,ambush123,sight123](float x,float y,float pix){
            if(r.groundOccludes(enemy->at,enemy->boss?3.8f:2.5f))return;
            if(enemy->id==RiftKeeperId){
                const float h=pix*4.65f;
                const float bob=pix*(.38f+.11f*std::sin(clock*4.2f));
                const bool shell=g.riftKeeperShielded(*enemy);
                const V tint=shell?rgb(131,207,246):rgb(255,200,111);
                r.ellipse(x,y,pix*1.14f,pix*.36f,rgb(32,54,69),.46f);
                r.ellipse(x,y-h*.52f-bob,pix*1.66f,pix*1.66f,tint,shell?.19f:.08f);
                r.sprite(Picture::RiftKeeper,0,x,y-bob,h,std::sin(enemy->yaw-g.yaw)<0,
                    (enemy->charge>0?9.f:2.2f)*std::sin(clock*3.4f));
                if(shell)r.ellipse(x,y-h*.51f-bob,pix*1.68f,pix*1.09f,tint,.73f,false);
                if(enemy->charge>0)r.ellipse(x,y-h*.44f-bob,pix*.60f,pix*.69f,rgb(255,152,107),.34f);
            }else if(enemy->id==DispatchKeeperId){
                const float h=pix*4.35f,bob=std::sin(clock*3.7f)*pix*.10f;
                const bool closed=g.dispatchShielded();
                const V hue=closed?rgb(202,158,255):rgb(255,179,112);
                const float ey=y-h*.53f+bob;
                r.ellipse(x,y,pix*1.15f,pix*.34f,rgb(29,23,54),.58f);
                r.ellipse(x,ey,pix*1.86f,pix*1.64f,hue,closed?.19f:.09f);
                r.sprite(Picture::DawnProps,5,x,y-pix*.40f+bob,h,true,std::sin(clock*2.3f)*2.5f);
                if(closed){
                    r.ellipse(x,ey,pix*1.97f,pix*.88f,hue,.24f);
                    r.circle(x,ey,pix*1.78f,hue,.68f,false);
                }else r.ellipse(x,ey,pix*.75f,pix*.47f,hue,.34f);
            }else if(enemy->id==RegulatorId){
                const bool closed=g.regulatorShielded();
                if(closed){
                    r.ellipse(x,y-pix*2.61f,pix*2.02f,pix*1.80f,rgb(173,130,255),.19f);
                    r.circle(x,y-pix*2.61f,pix*1.80f,rgb(232,194,255),.71f,false);
                }
                const bool overload=(g.s.dawn&DawnOverload)!=0;
                const bool hasShutters=dressing.regulatorShutters152&&!enemy->simulated&&!overload&&
                    (g.s.dawn&DawnFight);
                const auto iris=!hasShutters?RegulatorIris152::Unchanged:
                    closed?RegulatorIris152::Closed:RegulatorIris152::Exposed;
                drawRegulatorBody(r,x,y,pix,clock,overload,enemy->charge,1.f,iris);
            }else if(enemy->id==BridgeGuardId){
                drawBridgeKeeper115(r,g,*enemy,x,y,pix,clock,fullFx);
            }else if(enemy->id==CaptainId){
                const float shift=enemy->stun>0?std::sin(clock*25.f)*1.2f:std::sin(clock*2.5f)*.65f;
                const float draw=dressing.archiveDuelAge-ArchiveDuelDraw;
                const float height=pix*BodyUnitsPerMetre*ChronicleCaptainHeightMetres;
                contactShadow(r,x,y,height);
                if(g.captainShielded()){
                    r.ellipse(x,y-pix*1.8f,pix*1.48f,pix*1.81f,rgb(200,166,246),.21f);
                    r.circle(x,y-pix*1.8f,pix*1.88f,rgb(233,210,255),.67f,false);
                }
                const bool striking=(enemy->charge<=0&&enemy->recovery>.75f&&enemy->stun<=0)||(draw>=.26f&&draw<1.3f);
                const float swing=smooth(draw/.28f)*(1-smooth((draw-.31f)/.81f));
                r.sprite(striking?Picture::ArchiveStrike:Picture::ArchiveCaptain,0,x,y,height,std::sin(enemy->yaw-g.yaw)<0,
                    shift+swing*11.f+(enemy->charge>0?std::sin(enemy->charge*2.8f)*3.4f:0));
                if(enemy->pattern==4&&enemy->charge>0&&enemy->charge<=.23f){
                    r.ellipse(x,y-pix*2.7f,pix*1.4f,pix*.33f,rgb(255,226,135),.37f);
                    r.line(x-pix*.9f,y-pix*2.7f,x+pix*.9f,y-pix*2.7f,rgb(255,244,201),.96f,3.f);
                }
            }else if(ambush123&&Game::isRescueRaider(*enemy)){
                drawRescueRaider123(r,*enemy,x,y,pix,clock,sight123);
            }else if(enemy->boss){
                person2D(r,x,y,pix,9,clock,0,enemy->charge>0?.17f:0.f,false,false,false,false);
            }else{
                r.ellipse(x,y,pix*.71f,pix*.18f,rgb(48,43,70),.28f);
                const float height=pix*1.88f;
                // A deflected drone rocks away, then springs into its hover.
                // Unpaid hits, dummies, stagger from other sources and fresh
                // wind-ups must not borrow a parry recoil.
                float push=0.f,roll=0.f,lift=0.f;
                if(enemy->stun>0.f&&enemy->charge<=0.f){
                    for(const auto& c:g.combatContacts){
                        if(!c.serial||c.enemyId!=enemy->id||c.source!=CombatSource::Parry||
                           c.kind!=CombatKind::Hit||c.damage<=0.f||c.remaining(g.time)<=0.f||g.time<c.time)continue;
                        const float a=sat((g.time-c.time)/c.duration);
                        const float take=smooth((a-.15f)/.29f)*(1.f-smooth((a-.44f)/.56f));
                        const float side=c.direction.x*std::cos(g.yaw)-c.direction.z*std::sin(g.yaw);
                        push=.145f*pix*side*take;roll=side*take*7.8f;lift=.073f*pix*take;
                        break;
                    }
                }
                r.sprite(Picture::Scenery,8,x+push,y-pix*.36f+std::sin(clock*4.9f+enemy->id)*pix*.078f-lift,
                    height,false,roll+(enemy->stun>0?std::sin(clock*22)*3.f:0.f));
                if(enemy->charge>0)r.ellipse(x,y-height*.73f,pix*.65f,pix*.53f,rgb(251,167,111),.28f);
            }
        });
        V onStage126=g.s.at;
        if(dressing.arrival126||dressing.reading127)onStage126.y=archiveCastGround(onStage126.x,onStage126.z);
        if(!dressing.movingFerry&&!dressing.castingOff123)append(onStage126,[&](float x,float y,float pix) {
            if(r.drewPlayerInWorld())return;
            if(dressing.reading127){
                person2D(r,x,y,pix,0,clock,0,0,true,g.s.at.x>=archiveStops()[1].x,false,false);
                return;
            }
            if(dressing.arrival126){
                person2D(r,x,y,pix,0,clock,0,0,dressing.arrival126==2,false,false,false);
                return;
            }
            float fx,fy;
            const float height=castHeight(pix,0);
            const float floor=g.playerFloor();
            const float lift=sat((g.s.at.y-floor)/4.4f);
            if(r.ownsAirContact())r.noteAirCelDraw();
            else if(r.project({g.s.at.x,floor,g.s.at.z},fx,fy))
                contactShadow(r,fx,fy,height,g.swimming?.44f:1.f,lift);
            float a=wrap(g.facing-g.yaw);
            const float draw=dressing.archiveDuelAge-ArchiveDuelDraw;
            if(draw>=.18f&&draw<1.27f){
                const float brace=smooth((draw-.18f)/.21f)*(1-smooth((draw-.93f)/.34f));
                r.sprite(Picture::DefensePoses,0,x,y+pix*.12f,height*(1+.06f*brace),false,-5.f*brace);
                return;
            }
            const int defense=defenseFrame(g);
            if(defense>=0){
                drawDefenseMotion(r,g,defense,x,y,height,fullFx);
                r.heroActionPaint101=1;
                return;
            }
            if(g.blade.phase&&!g.gliding&&!g.climbing){
                drawBladeMotion(r,x,y,height,g.blade,std::sin(a)<0);
                r.heroActionPaint101=2;
                return;
            }
            person2D(r,x,y,pix,0,clock,g.moving?g.stride:0,std::max(g.pose,std::clamp(g.spellPose*.4f,0.f,.30f)),
                std::cos(a)>.13f,std::sin(a)<0,g.gliding,g.climbing,1.f,false);
        },true,false);
    }
    if(!title&&g.s.chapter==4&&bit(g.s.dead,CaptainId)&&!g.s.finalChoice){
        const V ring122=g.locate(archiveStops()[4]);
        const V key122=ring122+V{0,2.30f+.10f*std::sin(clock*2.6f),0};
        // Keep the authored key and socket positions. Anchor the fallback
        // in the world layer instead of painting it over every character.
        if(!r.drewArchiveKey())append(ring122,[&,key122](float,float,float){
            float x,y,pix;
            if(!r.groundOccludes(key122,.22f)&&canvasPoint(r,key122,x,y,pix)&&
               x>0.f&&x<r.width&&y>0.f&&y<r.height)
                drawArchiveKey(r,x,y,std::clamp(pix*.38f,6.f,33.f),-.45f,rgb(255,218,141));
        },true);
        if(horizontal(g.s.at,ring122)<12.f&&!r.groundOccludes(ring122,.20f)){
            float x,y,pix;
            if(canvasPoint(r,ring122+V{0,.105f,0},x,y,pix)){
                const float half122=std::clamp(pix*.40f,4.f,18.f);
                const V amber122=rgb(255,209,126);
                r.ellipse(x,y,half122,half122*.26f,amber122,.34f,false);
                r.line(x-half122*.32f,y,x+half122*.32f,y,amber122,.56f,1.2f);
            }
        }
    }
    std::stable_sort(layers.begin(),layers.end(),[](const Layer& a,const Layer& b){return a.depth<b.depth;});
    if(!title)sideMarkers(r,g,clock,dressing.dawnAllocationAge,dressing.archiveConfluenceAge,dressing.archiveLatestMast);
    for(const auto& l:layers)l.paint();
    // The timing needle lives inside the mechanism HUD, not on top of the
    // character layer. The authored floor plate and bronze dial stay in the scene.
    if(!title&&!dressing.hideRegulator){
        drawDefenseContact(r,g,fullFx);
        if(g.bridge.echoTimer>0&&g.clearPath(g.bridge.echoOrigin,g.s.at)){
            float x,y,pix;
            if(canvasPoint(r,g.bridge.echoOrigin,x,y,pix)){
                r.ellipse(x,y-pix*1.72f,pix*.83f,pix*1.62f,rgb(118,209,251),.18f);
                const bool mirror=std::sin(g.bridge.echoBearing-g.yaw)<0;
                r.sprite(Picture::BridgeStrike,0,x+(mirror?-1.f:1.f)*pix*.67f,y,pix*3.10f,mirror,
                    2.f+7.f*(1-sat(g.bridge.echoTimer/BridgeEchoTime)),.30f);
            }
        }
        combat2D(r,g,fullFx);
        if(!dressing.center&&dressing.archiveDuelAge<0.f&&dressing.archiveConfluenceAge<0.f&&
           dressing.dawnAllocationAge<0.f)drawCombatContacts(r,g,fullFx);
    }
    if(g.nearHarbor()&&fullFx&&!g.s.harborArrived){
        for(uint32_t i=0;i<31;i++){
            const float shift=.125f*clock+rand01(i*53+17);
            const float depth=rand01(i*11+39),y=r.height*std::fmod(shift*(.80f+depth*.8f),1.f);
            const float x=r.width*std::fmod(rand01(i*29+136)+clock*.039f,1.f);
            const float span=9.f+depth*19.f;
            r.line(x,y,x+span*.54f,y+span,rgb(173,216,229),.13f+.12f*depth,1.f);
        }
    }
    if(g.s.chapter==4&&fullFx){
        for(uint32_t i=0;i<28;i++){
            const float age=std::fmod(clock*(.07f+.03f*rand01(i+81))+rand01(i*11+9),1.f);
            const float dx=.12f*std::sin(age*PI+i);
            const float x=r.width*(rand01(i*521+17)+dx),y=r.height*(1.08f-age*1.13f);
            const float size=1.5f+2.5f*rand01(i*17+5),fade=.42f*std::sin(age*PI);
            r.line(x-size,y+size,x+size,y-size*.39f,rgb(251,209,148),fade,.49f*size);
        }
    }
    r.setWorldArt(0);
}
