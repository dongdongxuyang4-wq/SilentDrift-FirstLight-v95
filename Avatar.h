#pragma once

struct Ring {float y,xRadius,zRadius,zCenter;};
class Avatar {
    Mesh& body;
    V root;
    float size,turn;
    V headOrigin;
    float headScale=1;
    V right,ahead;
public:
    Avatar(Mesh& mesh,V p,float yaw,float scale):body(mesh),root(p),size(scale),turn(yaw),
        right{std::cos(yaw),0,-std::sin(yaw)},ahead{std::sin(yaw),0,std::cos(yaw)} {}
    V tr(V p) const{
        if(headScale!=1)p=headOrigin+(p-headOrigin)*headScale;
        return root+(right*p.x+V{0,p.y,0}+ahead*p.z)*size;
    }
    void head(V p,float factor){headOrigin=p;headScale=factor;}
    V direction(V p) const{return right*p.x+V{0,p.y,0}+ahead*p.z;}
    void shape(V a,V b,V c,V color,float tag=4){body.tri(tr(a),tr(b),tr(c),color,tag);}
    void shape(V a,V b,V c,V d,V color,float tag=4){body.quad(tr(a),tr(b),tr(c),tr(d),color,tag);}
    void mark(V p,V dims,V color,float tag=4){body.box(tr(p),dims*size,color,tag,turn);}
    void draw(Vertex a,Vertex b,Vertex c,bool edged){
        body.vertices.insert(body.vertices.end(),{a,b,c});
        if(edged){
            const V ink=rgb(34,30,47);
            for(auto v:{a,b,c}){v.color=ink;v.material=8;body.vertices.push_back(v);}
        }
    }
    void silhouette(V center,std::initializer_list<Ring> rows,V color,int segments=16,bool edged=true,float tag=4){
        std::vector<Ring> ring(rows);
        auto edge=[&](int y,int k) {
            float a=2*PI*k/segments,s=std::sin(a),c=std::cos(a);
            auto p=ring[y];
            int lo=std::max(0,y-1),hi=std::min(static_cast<int>(ring.size())-1,y+1);
            auto l=ring[lo],h=ring[hi];
            V n=unit({c/std::max(.047f,p.xRadius),0,s/std::max(.047f,p.zRadius)});
            n.y=-dot(n,V{c*(h.xRadius-l.xRadius),0,s*(h.zRadius-l.zRadius)+h.zCenter-l.zCenter})/std::max(.009f,h.y-l.y);
            V pos=center+V{c*p.xRadius,p.y,s*p.zRadius+p.zCenter};
            return Vertex{tr(pos),direction(unit(n)),color,tag,0};
        };
        for(int y=0;y+1<static_cast<int>(ring.size());y++)for(int k=0;k<segments;k++) {
            Vertex a=edge(y,k),b=edge(y+1,k),c=edge(y+1,k+1),d=edge(y,k+1);
            draw(a,b,c,edged);draw(a,c,d,edged);
        }
    }
    void sleeve(V a,V b,float r0,float r1,V color,int sides=10,bool edged=true,float oval=1.f){
        V axis=unit(b-a),u=unit(cross(std::abs(axis.y)>.8f?V{0,0,1}:V{0,1,0},axis)),v=cross(axis,u);
        auto vertex=[&](int k,bool end){
            float angle=2*PI*k/sides;V side=u*std::cos(angle)+v*std::sin(angle)*oval;
            return Vertex{tr((end?b:a)+side*(end?r1:r0)),direction(unit(side+axis*((r0-r1)*.65f))),color,4,0};
        };
        for(int k=0;k<sides;k++){
            Vertex p=vertex(k,false),q=vertex(k+1,false),s=vertex(k+1,true),t=vertex(k,true);
            draw(p,q,s,edged);draw(p,s,t,edged);
        }
    }
    void strand(V a,V b,V tip,float mass,V c,V gleam){
        V middle=mix(a,b,.50f)+V{0,.014f,mass};
        shape(a,middle,tip,c);shape(middle,b,tip,c*.85f);
        shape(b,a,tip,c*.63f);
        V a2=mix(a,middle,.38f),b2=mix(b,middle,.73f);
        auto patch=[&](V p,float f){return mix(p,tip,f)+V{0,.0015f,.004f};};
        shape(patch(a2,.23f),patch(b2,.29f),patch(b2,.40f),patch(a2,.32f),gleam,4);
    }
    void face(V head,V skin,V eyeColor,bool female,bool villain,bool blinking){
        silhouette(head,{{-.178f,.028f,.053f,.042f},{-.160f,.086f,.098f,.034f},{-.116f,.129f,.125f,.027f},
            {-.053f,.159f,.146f,.010f},{.003f,.177f,.155f,.010f},{.069f,.176f,.162f,.003f},
            {.135f,.162f,.149f,-.009f},{.198f,.105f,.103f,-.010f},{.217f,.023f,.039f,-.015f}},skin,22,true,7);
        auto on=[&](float x,float y,float lift=.009f){
            float v=(y<-.055f)?mix(.135f,.165f,sat((y+.13f)/.075f)):.169f;
            float profile=std::sqrt(std::max(.12f,1-(x/.187f)*(x/.187f)));
            return head+V{x,y,v*profile+lift};
        };
        for(float side:{-1.f,1.f}){
            float h=female?.054f:.044f;
            const V lash=rgb(36,29,48),white=rgb(247,248,238);
            const auto q=[&](float x,float y,float z=.014f){return on(x*side,y,z);};
            if(blinking){
                shape(q(.029f,-.014f),q(.079f,-.026f),q(.142f,-.018f),q(.088f,-.031f),lash,6);
                continue;
            }
            V a=q(.026f,-.006f),b=q(.044f,h*.53f),c=q(.092f,h*.71f),
                d=q(.142f,h*.36f+(villain?.011f:0)),e=q(.129f,-.027f),f=q(.076f,-.035f);
            shape(a,b,c,f,lash,6);shape(f,c,d,e,lash,6);
            shape(q(.030f,-.008f,.017f),q(.047f,h*.35f,.017f),q(.093f,h*.46f,.017f),q(.074f,-.028f,.017f),white,6);
            shape(q(.074f,-.028f,.017f),q(.093f,h*.46f,.017f),q(.134f,h*.30f,.017f),q(.123f,-.021f,.017f),white,6);
            const V dark=mix(eyeColor,rgb(24,29,47),.62f);
            shape(q(.069f,.019f,.022f),q(.100f,.020f,.022f),q(.110f,-.003f,.022f),q(.066f,-.010f,.022f),dark,6);
            shape(q(.066f,-.009f,.023f),q(.110f,-.003f,.023f),q(.099f,-.027f,.023f),q(.075f,-.028f,.023f),eyeColor,6);
            shape(q(.078f,.014f,.026f),q(.091f,.014f,.026f),q(.088f,.002f,.026f),q(.077f,.002f,.026f),white,6);
            shape(q(.102f,-.014f,.028f),q(.108f,-.013f,.028f),q(.105f,-.020f,.028f),white,6);
            float ridge=villain?.086f:.069f;
            shape(q(.031f,.050f),q(.075f,.071f),q(.139f,ridge),q(.092f,.060f),lash,6);
        }
        shape(on(-.020f,-.061f,.016f),on(.000f,-.031f,.020f),on(.014f,-.063f,.024f),rgb(194,125,108),4);
        shape(on(-.021f,-.105f),on(.026f,-.104f),on(.011f,-.113f,.018f),rgb(139,79,91),6);
    }
    void blade(V grip,V tip,V axis,V accent){
        axis=unit(axis);
        V origin=grip+(tip-grip)*.18f,start=grip+(tip-grip)*.33f;
        sleeve(grip,origin,.038f,.032f,rgb(46,58,69),8);
        sleeve(origin-axis*.13f,origin+axis*.13f,.036f,.026f,rgb(196,154,93),8);
        const V edge=mix(accent,rgb(245,244,210),.60f);
        shape(start-axis*.046f,start+axis*.054f,tip,accent,2);
        shape(start+axis*.017f,start+axis*.054f,tip,edge,2);
        shape(origin,start-axis*.047f,start+axis*.054f,rgb(216,178,119),4);
    }
};
inline bool eyeBlink(float clock,int person){
    float cycle=std::fmod(clock+person*.69f,120.f);
    for(uint32_t i=0;i<31;i++){
        const float gap=4.f+rand01(713+i*117+uint32_t(person)*21)*2;
        if(cycle<gap)return cycle>gap-.12f;
        cycle-=gap;
    }
    return false;
}

inline void actor(Mesh& m,V p,float yaw,float clock,int style,V color,float gait,float swing,bool gliding,bool climbing){
    const bool male=style==0,antagonist=style==9;
    const float size=male?1.f:antagonist?1.18f:.94f;
    const bool idle=!gait&&swing<=0&&!gliding&&!climbing;
    Avatar model(m,p,yaw+(idle?.20944f:0.f),size);
    const V ink=rgb(38,45,64),light=rgb(217,223,206);
    const V accent=male?rgb(124,213,203):color,skin=rgb(245,213,192);
    const V hair=male?rgb(28,28,48):antagonist?rgb(101,39,65):mix(color,rgb(64,50,64),.38f);
    const V highlight=male?rgb(85,99,133):mix(hair,rgb(254,224,188),.53f);
    const V cloth=male?rgb(33,35,50):antagonist?rgb(79,44,62):mix(rgb(69,76,98),accent,.31f);
    const V liner=male?rgb(83,91,112):mix(accent,rgb(231,223,194),.32f);
    const V silver=rgb(192,205,224);
    const float gaitWave=std::sin(gait),bounce=gait?std::abs(gaitWave)*.061f:0.f,lean=gait?.085f:.012f;
    float breath=std::sin(clock*2*PI/2.5f)*.01f;
    V waist{0,1.12f+bounce,0},chest{0,1.62f+bounce+breath,lean},head{0,2.02f+bounce+breath,lean+.02f};
    if(climbing){chest.z+=.123f;head.z+=.15f;}
    if(gliding){chest.z+=.14f;head.z+=.19f;}
    model.silhouette(waist,{{-.13f,.218f,.128f,0},{0,.243f,.171f,0},{.09f,.211f,.132f,.012f},
        {.23f,.218f,.137f,.044f},{.37f,male?.258f:.254f,.163f,chest.z*.74f},
        {.49f,male?.266f:.244f,.136f,chest.z},{.557f,.096f,.093f,chest.z}},male?rgb(43,43,51):cloth,18);
    model.silhouette({0,chest.y+.075f,chest.z},{{-.03f,.111f,.088f,0},{.035f,.101f,.089f,-.01f},{.14f,.079f,.073f,.015f}},skin,12);
    model.silhouette({0,waist.y+.108f,.011f},{{-.056f,.223f,.162f,0},{-.034f,.230f,.173f,0},{.025f,.226f,.169f,0}},ink,16,false);
    model.mark({0,waist.y+.102f,.191f},{.124f,.058f,.038f},rgb(191,164,125),4);
    for(float side:{-1.f,1.f}){
        const float motion=side*gaitWave;
        V hip{side*.126f,waist.y-.103f,.014f},knee{side*.145f,.595f+.115f*std::max(0.f,motion),motion*.344f},
          ankle{side*.142f,.142f+.24f*std::max(0.f,motion),motion*.47f};
        if(idle&&side==1){ankle.z+=.05f;knee.z+=.025f;}
        if(gliding){knee.y=.64f;knee.z=-.27f;ankle.y=.34f;ankle.z=-.54f;}
        if(climbing){knee.y=.64f+.23f*motion;knee.z=.32f;ankle.z=.15f;}
        model.sleeve(hip,knee,.120f,.081f,ink,11,true,.89f);
        model.sleeve(knee,ankle+V{0,-.061f,.021f},male?.083f:.092f,.066f,male?ink:cloth,11,true,.89f);
        V shoe=ankle+V{0,-.081f,.071f};
        model.silhouette(shoe,{{-.043f,.084f,.133f,.027f},{-.019f,.093f,.16f,.032f},{.045f,.081f,.131f,.026f},{.089f,.054f,.059f,-.043f}},ink,12);
        model.shape(ankle+V{-.053f,.031f,.075f},ankle+V{.053f,.031f,.075f},ankle+V{.044f,.058f,.081f},ankle+V{-.044f,.058f,.081f},liner);
        V a=waist+V{side*.036f,.25f,-.131f},b=waist+V{side*.246f,.25f,-.080f};
        for(int chain=0;chain<4;chain++){
            float reach=(chain+1)*.25f,ripple=std::sin((clock-chain*.15f)*4.4f+side)*.05236f;
            float trail=(gliding?.46f:std::abs(motion)*.15f)*reach;
            V c=waist+V{side*(.248f+reach*.076f),.25f-reach*.82f+reach*(gait?.075f:0),-.07f-trail+std::sin(ripple)*reach*.79f};
            V d=waist+V{side*(.037f+reach*.036f),.25f-reach*.87f+reach*(gait?.11f:0),-.138f-trail+std::sin(ripple)*reach*.71f};
            model.shape(a,b,c,d,cloth);model.shape(d,c,b,a,liner*.64f);
            model.shape(mix(a,b,.92f),b,c,mix(d,c,.92f),liner);
            a=d;b=c;
        }
        V high=chest+V{side*.228f,.042f,.098f},outer=chest+V{side*.273f,-.016f,.018f};
        V hem=waist+V{side*.30f,-.49f,.05f},edge=waist+V{side*.155f,-.39f,.13f};
        model.shape(high,outer,hem,edge,cloth);
        model.shape(high,edge,edge+V{-side*.025f,.036f,.016f},high+V{-side*.037f,.009f,.02f},liner);
        V shoulder=chest+V{side*(male?.234f:.215f),-.043f,0},
          elbow=shoulder+V{side*.078f,-.257f,-motion*.14f},hand=elbow+V{side*.016f,-.238f,-motion*.17f};
        if(gliding){elbow=shoulder+V{side*.278f,.202f,.19f};hand=elbow+V{side*.147f,.247f,.058f};}
        else if(climbing){elbow=shoulder+V{side*.059f,-.04f,.22f};hand=elbow+V{-.034f,.19f+motion*.21f,.13f};}
        else if(swing>0&&side==1){
            float phase=(1-swing/.30f)*3.91f-1.95f;
            elbow=chest+V{.32f+.24f*std::sin(phase),-.11f+.15f*std::cos(phase),.30f};
            hand=chest+V{.69f*std::sin(phase),.19f*std::sin(phase*1.3f),.54f*std::cos(phase)};
        }
        model.sleeve(shoulder,elbow,.108f,.073f,cloth,12);
        model.sleeve(elbow,hand,.074f,.048f,ink,11);
        model.sleeve(mix(elbow,hand,.87f),mix(elbow,hand,.98f),.058f,.055f,liner,10,false);
        model.silhouette(hand,{{-.064f,.021f,.033f,0},{-.039f,.044f,.044f,0},{.026f,.044f,.051f,0},{.049f,.024f,.023f,0}},style?skin:ink,10);
        if((antagonist||(male&&swing>0))&&side==1&&!gliding&&!climbing){
            V dir=swing>0?unit(V{hand.x-elbow.x,.29f,hand.z-elbow.z+.32f}):V{.101f,-.68f,-.64f};
            model.blade(hand,hand+dir*(antagonist?1.73f:1.38f),cross(dir,{0,1,0}),accent);
        }
    }
    if(male){
        V h{-.254f,1.17f,.10f},tip{-.36f,.36f,-.67f};
        V casing=mix(h,tip,.145f);
        if(swing<=0){model.sleeve(h,casing,.034f,.035f,ink,9);model.sleeve(h+V{-.105f,0,-.015f},h+V{.105f,0,.015f},.024f,.024f,silver,9);
            m.gem(model.tr(h+V{.025f,.045f,.075f}),{.042f,.041f,.039f},rgb(137,36,60),4);}
        model.sleeve(casing,tip,.043f,.031f,rgb(29,30,45),10,true,.82f);
        model.sleeve(mix(casing,tip,.94f),tip,.035f,.025f,silver,8,false);
        const V top=chest+V{-.176f,-.033f,.165f},low=chest+V{.145f,-.279f,.178f};
        model.shape(top,top+V{.027f,.028f,.012f},low+V{.027f,.028f,.012f},low,silver);
        model.mark(mix(top,low,.69f)+V{0,.01f,.013f},{.065f,.037f,.021f},rgb(229,234,239),4);
    }
    for(float side:{-1.f,1.f}){
        V a=chest+V{side*.12f,.072f,.089f},b=chest+V{side*.247f,.021f,.104f},
          c=chest+V{side*.107f,-.256f,.158f},d=chest+V{side*.023f,-.286f,.161f};
        model.shape(a,b,c,d,liner*.93f);
    }
    model.mark(chest+V{0,-.18f,.175f},{.048f,.053f,.017f},accent,2);
    model.head(head,male?.73f:.78f);
    model.face(head,skin,male?rgb(91,127,166):accent,!male,antagonist,eyeBlink(clock,style));
    model.silhouette(head,{{.074f,.174f,.131f,-.037f},{.144f,.185f,.150f,-.044f},{.200f,.152f,.130f,-.037f},
        {.243f,.093f,.098f,-.025f},{.255f,.016f,.025f,-.028f}},hair,19);
    model.silhouette(head,{{-.154f,.104f,.071f,-.126f},{-.119f,.164f,.102f,-.107f},{-.044f,.180f,.112f,-.089f},
        {.056f,.181f,.138f,-.078f},{.176f,.148f,.123f,-.058f}},hair,19);
    int locks=male?3:7;
    for(int i=0;i<locks;i++){
        float t=(i-(locks-1)*.5f)/((locks-1)*.5f);
        float y=.100f+(.19f-.15f*std::abs(t))*rand01(i+23);
        V a=head+V{t*.126f-(male?.066f:.048f),y,.084f},b=head+V{t*.126f+(male?.083f:.028f),y-.028f,.135f};
        float part=male?-.063f:style%2?.047f:-.029f;
        V tip=head+V{std::clamp(t*.163f+part,-.169f,.178f),.042f+.051f*rand01(i+43)-.069f*std::abs(t),.155f+.032f*(1-std::abs(t))};
        model.strand(a,b,tip,.021f,i%2?hair:mix(hair,highlight,.17f),highlight);
    }
    for(float side:{-1.f,1.f}) {
        const float longHair=male?.01f:style%4==1?.51f:style%4==0?.31f:.18f;
        for(int i=0;i<3;i++){
            float offset=i*.032f;
            V a=head+V{side*(.13f+offset),.123f-i*.047f,-.057f-i*.052f},
              b=head+V{side*(.177f+offset),.033f-i*.023f,-.083f},
              c=head+V{side*(.188f+.029f*i+.046f*std::sin(clock*2.3f+side+i)),-.133f-i*.028f-longHair,-.17f-i*.033f};
            model.strand(a,b,c,.023f,i%2?hair:mix(hair,highlight,.18f),highlight*.91f);
        }
        if(!male)model.mark(head+V{side*.174f,-.035f,-.02f},{.038f,.092f,.056f},accent,2);
    }
    model.head(head,1);
    const float swirl=std::sin(clock*4.7f+p.z*.090f);
    if(antagonist){
        V a=chest+V{-.085f,.104f,-.16f},b=a+V{.16f,-.053f,0},c=b+V{.16f+swirl*.11f,-.21f,-.31f},d=c+V{-.153f,-.033f,-.041f};
        V tail=c+V{.12f+swirl*.13f,-.17f,-.41f};
        model.shape(a,b,c,d,accent);model.shape(d,c,tail,tail-V{.17f,.064f,-.032f},accent*.83f);
    }
    if(gliding){
        V clothWing=rgb(157,216,200),frame=rgb(221,179,112);
        for(float side:{-1.f,1.f}){
            V a{0,2.92f,.47f},b{side*1.48f,2.99f,.19f},c{side*2.93f,2.61f,-.44f},
              d{side*2.22f,2.38f,-1.22f},e{side*.50f,2.49f,-.89f};
            model.shape(a,b,e,clothWing);model.shape(b,c,d,e,clothWing*.91f);
            model.sleeve(a,b,.056f,.039f,frame);model.sleeve(b,c,.048f,.026f,frame);
            model.sleeve(c,d,.027f,.016f,frame);model.sleeve(b,e,.031f,.019f,frame);
            model.sleeve({side*.63f,2.05f,.26f},b,.013f,.014f,light,6,false);
        }
    }
}
