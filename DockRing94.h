// Desktop member. Route inputs only. Capture submitted geometry and the unmodified follow camera.
int verifyDockRing94(const std::filesystem::path& drRoot,const std::filesystem::path& drCopy){
    const auto drDir=drRoot/L"proof";
    if(win||pollController||screen!=Screen::Title||!g.savePath.empty()||g.hasSave||g.saveRevision||
       r.width!=1280u||r.height!=720u||drCopy!=drRoot/L"isolated.save"||
       !std::filesystem::is_regular_file(drCopy)||std::filesystem::hard_link_count(drCopy)!=1||
       (GetFileAttributesW(drCopy.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)||
       !std::filesystem::create_directory(drDir))return 2;
    std::ofstream drLog(drDir/L"frames.csv"),drGeo(drDir/L"mesh.csv"),drView(drDir/L"projection.csv"),
        drFoot(drDir/L"feet.csv"),drChecks(drDir/L"checks.csv"),drArc96(drDir/L"arc96.csv");
    for(auto* drFile:{&drLog,&drGeo,&drView,&drFoot,&drChecks,&drArc96}){
        drFile->exceptions(std::ios::badbit|std::ios::failbit);
        *drFile<<std::setprecision(10);
    }
    std::ofstream drBoot98(drDir/L"footprint99.csv");
    drBoot98.exceptions(std::ios::badbit|std::ios::failbit);
    drBoot98<<std::setprecision(10)<<"frame,across5,along5,x,z,floor,plane,projected,u,v,submitted,hidden,foot,theta,grade_x,grade_z\n";
    unsigned drN=0;
    drChecks<<"frame,check,pass\n";
    const auto drNeed=[&](bool drOK,const char* drName){
        if(drOK)return;
        drChecks<<drN<<','<<drName<<",0\n";
        drLog.flush();drChecks.flush();drView.flush();drFoot.flush();drGeo.flush();
        throw std::runtime_error(drName);
    };
    const auto drMark=[&](const char* drName){
        drChecks<<drN<<','<<drName<<",1\n";
        drLog.flush();drChecks.flush();drView.flush();drFoot.flush();
    };
    g.savePath=drCopy;refreshContinueCard();
    const auto drSeed=std::make_unique<Save>();
    drNeed(g.hasSave&&g.read(*drSeed)&&drSeed->chapter==4&&drSeed->crew==255&&drSeed->finalChoice==2&&
           drSeed->finalArc==255u&&drSeed->recallChoice==1&&drSeed->recallGrid==RecallTarget,"V79-final");
    const auto& drPier=returnBoatStops()[0];
    const auto& drOther=dawnStops()[0];
    Mesh drRing;
    appendDawnMooring94(drRing);
    Mesh drTread95;
    appendDawnTread95(drTread95);
    Mesh drSaddles96;
    Mesh drBridge98;
    appendDawnSaddles96(drSaddles96,&drBridge98);
    constexpr size_t drExtra98=80u*3u;
    const Mesh drScene=makeDawn();
    constexpr size_t drCount=388u*3u,drExtra95=207u*3u,drExtra96=532u*3u,drLand=76u*92u*6u;
    drNeed(drRing.vertices.size()==drCount&&drTread95.vertices.size()==drExtra95&&
           drSaddles96.vertices.size()==drExtra96&&drBridge98.vertices.size()==drExtra98&&
           drScene.vertices.size()>=drCount+drExtra95+drExtra96+drExtra98+drLand,"mesh-size");
    const size_t drFirst=drScene.vertices.size()-drCount;
    const size_t drBase95=drFirst-drExtra95;
    const size_t drBase98=drBase95-drExtra98;
    const size_t drBase96=drBase98-drExtra96;
    // The casting precedes the unchanged V94 ring in makeDawn. Report
    // both exactly as emitted. The projection indices still refer to the ring.
    drGeo<<"index,part,x,y,z,ground,logical,material,d95,crown95,support95\n";
    for(size_t drI=0;drI<drScene.vertices.size();++drI){
        const auto& drV=drScene.vertices[drI];
        const V drP=drV.pos;
        const size_t drTri=drI>=drFirst?(drI-drFirst)/3u:0u;
        const size_t drNew95=drI>=drBase95?(drI-drBase95)/3u:0u;
        const size_t drNew96=drI>=drBase96?(drI-drBase96)/3u:0u;
        const bool drStrap96=drNew96>=20u&&drNew96<356u&&(drNew96-20u)%28u>=16u;
        const char* drPart=drI<drLand?"land":drI<drBase96?"scene":
            drI<drBase98?(drNew96>=400u?"pinStrap96":drNew96>=376u?"pinLip96":
                          drStrap96?"arcStrap96":"arcLip96"):drI<drBase95?(drI<drBase98+162u?"shoulder99":"socket98"):drNew95<64u?"slope95":
            drNew95<76u?"rim95":drNew95<106u?"back95":drI<drFirst?"tongue95":drTri<80u?"plate":
            drTri<104u?"ear":drTri<116u?"stop":drTri<132u?"pin":"bow";
        if(drI>=drBase98&&drI<drBase95)
            drNeed(length(drP-drBridge98.vertices[drI-drBase98].pos)<.00001f,"bridge-registration");
        if(drI>=drBase96&&drI<drBase98)
            drNeed(length(drP-drSaddles96.vertices[drI-drBase96].pos)<.00001f,"saddle-registration");
        if(drI>=drBase95&&drI<drFirst)
            drNeed(length(drP-drTread95.vertices[drI-drBase95].pos)<.00001f,"tread-registration");
        if(drI>=drFirst)drNeed(length(drP-drRing.vertices[drI-drFirst].pos)<.00001f,"scene-registration");
        const float drSoil95=floorAt(3,drP.x,drP.z);
        drGeo<<drI<<','<<drPart<<','<<drP.x<<','<<drP.y<<','<<drP.z<<','<<wardGround(drP.x,drP.z)
             <<','<<drSoil95<<','<<drV.material<<','<<DawnTread95::offset(drP.x,drP.z)<<','
             <<DawnTread95::crown(drP.x,drP.z)<<','<<DawnTread95::support(drP.x,drP.z,drSoil95)<<'\n';
    }
    drGeo.flush();drMark("mesh-registered");
    const std::array<UINT,7> drKeys={bindings.key(Control::Forward),bindings.key(Control::Back),
        bindings.key(Control::Left),bindings.key(Control::Right),bindings.key(Control::Interact),VK_RETURN,VK_NEXT};
    drLog<<"frame,leg,mask,play,chapter,cinema,dialog,preview,failed,revision,crew,choice,arc,hp,time,"
           "x,y,z,yaw,pitch,floor,grounded,target,eye_x,eye_y,eye_z,aim_x,aim_y,aim_z,fov,gameplay\n";
    drView<<"frame,part,local_index,valid,x,y\n";
    drArc96<<"frame,segment,percent,wx,wy,wz,valid,x,y\n";
    drFoot<<"frame,actor,submitted,occluded,x,y,z,ground,logical,d95,crown95,support95,influence95\n";
    v80InspectCamera=true;
    const auto drTick=[&](const char* drLeg,unsigned drMask){
        drNeed(drN<1400u,"frame-budget");
        for(size_t drK=0;drK<drKeys.size();++drK)key(drKeys[drK],(drMask&(1u<<unsigned(drK)))!=0u);
        v80Fov=0.f;
        frame(1.f/30.f);++drN;
        unsigned drHeld=0;
        for(size_t drK=0;drK<drKeys.size();++drK)if(held[drKeys[drK]])drHeld|=1u<<unsigned(drK);
        const V drP=g.s.at;
        const bool drPlay=screen==Screen::Play;
        const bool drLocal=drPlay&&g.s.chapter==3&&cinema==Cutscene::None&&g.talk.title.empty();
        const int drTarget=g.target==&drPier?1:g.target==&drOther?2:g.target==&returnBoatStops()[1]?3:0;
        drLog<<drN<<','<<drLeg<<','<<drHeld<<','<<drPlay<<','<<g.s.chapter<<','<<int(cinema)<<','
             <<!g.talk.title.empty()<<','<<g.preview<<','<<g.saveFailed<<','<<g.saveRevision<<','<<g.s.crew
             <<','<<g.s.finalChoice<<','<<g.s.finalArc<<','<<g.s.hp<<','<<g.time<<','<<drP.x<<','<<drP.y
             <<','<<drP.z<<','<<g.yaw<<','<<g.pitch<<','<<g.playerFloor()<<','<<g.grounded<<','<<drTarget
             <<','<<eye.x<<','<<eye.y<<','<<eye.z<<','<<v80Aim.x<<','<<v80Aim.y<<','<<v80Aim.z<<','<<v80Fov
             <<','<<drLocal<<'\n';
        drNeed(drHeld==drMask,"input-rejected");
        if(drN==1u){drNeed(screen==Screen::Title&&g.hasSave,"title");return;}
        drNeed(drPlay&&g.savePath==drCopy&&!g.preview&&!g.saveFailed&&g.s.hp>0.f&&
               g.s.crew==drSeed->crew&&g.s.finalChoice==drSeed->finalChoice&&g.s.finalArc==drSeed->finalArc&&
               g.s.recallGrid==drSeed->recallGrid&&g.s.recallChoice==drSeed->recallChoice,"campaign");
        if(!drLocal)return;
        drNeed(v80Fov>0.f&&g.grounded&&std::abs(drP.y-g.playerFloor())<.01f,"grounded-follow");
        const auto drSole95=[&](int drActor95,bool drSent95,bool drHidden95,V drAt){
            drFoot<<drN<<','<<drActor95<<','<<drSent95<<','<<drHidden95<<','<<drAt.x<<','
                  <<drAt.y<<','<<drAt.z<<','<<wardGround(drAt.x,drAt.z)<<','<<floorAt(3,drAt.x,drAt.z)
                  <<','<<DawnTread95::offset(drAt.x,drAt.z)<<','<<DawnTread95::crown(drAt.x,drAt.z)
                  <<','<<g.movementFloor(drAt.x,drAt.z)<<','<<DawnTread95::influence(drAt)<<'\n';
        };
        drSole95(-2,true,false,drP);
        for(int drA=-1;drA<4;++drA){
            const auto drContact=r.actorFooting(drA);
            drSole95(drA,drContact.submitted,drContact.occluded,drContact.foot);
        }
        // Three v96 witnesses. This is an oriented 110 x 220 mm boot
        // envelope (5 mm centres); keep the independent circular probe too.
        if(drN==397u||drN==398u||drN==417u){
            const auto player98=r.actorFooting(-1);
            const V contact98=player98.foot;
            const V stride98{std::sin(g.facing),0.f,std::cos(g.facing)};
            const V cross98{stride98.z,0.f,-stride98.x};
            for(int m98=-11;m98<=11;++m98)for(int n98=-22;n98<=22;++n98){
                V p98=contact98+cross98*(.005f*m98)+stride98*(.005f*n98);
                p98.y=g.movementFloor(p98.x,p98.z);
                const float plane98=contact98.y+player98.gradeX*(p98.x-contact98.x)+player98.gradeZ*(p98.z-contact98.z);
                float u98=0.f,v98=0.f;
                const bool seen98=r.project(p98,u98,v98);
                drBoot98<<drN<<','<<m98<<','<<n98<<','<<p98.x<<','<<p98.z<<','<<p98.y
                    <<','<<plane98<<','<<seen98<<','<<u98<<','<<v98<<','<<player98.submitted
                    <<','<<player98.occluded<<','<<contact98.y<<','<<g.facing<<','<<player98.gradeX
                    <<','<<player98.gradeZ<<'\n';
            }
            drBoot98.flush();
            r.snapshot((drDir/(std::to_wstring(drN)+L"-sole99.png")).c_str());
        }
        const auto drProject=[&](size_t drId,const char* drPart){
            float drX=0.f,drY=0.f;
            const bool drOK=r.project(drRing.vertices.at(drId).pos,drX,drY);
            drView<<drN<<','<<drPart<<','<<drId<<','<<drOK<<','<<drX<<','<<drY<<'\n';
        };
        // Eight rim corners and both top endpoints of all 16 arc sections.
        for(size_t drJ=0;drJ<8u;++drJ)drProject(drJ*30u+1u,"rim");
        for(size_t drJ=0;drJ<16u;++drJ){
            const size_t drAt=132u*3u+drJ*48u+12u;
            drProject(drAt,"bow");
            if(drJ==15u)drProject(drAt+5u,"bow");
            // Interpolate along the actual ridge, including both strap boundaries and their flanks.
            for(int drPercent96:{16,36,37,38,50,62,63,64,84}){
                const V drRidge96=mix(drRing.vertices.at(drAt).pos,drRing.vertices.at(drAt+5u).pos,
                                      static_cast<float>(drPercent96)*.01f);
                float drX96=0.f,drY96=0.f;
                const bool drSeen96=r.project(drRidge96,drX96,drY96);
                drArc96<<drN<<','<<drJ<<','<<drPercent96<<','<<drRidge96.x<<','<<drRidge96.y<<','
                       <<drRidge96.z<<','<<drSeen96<<','<<drX96<<','<<drY96<<'\n';
            }
        }
    };
    const auto drWalk=[&](const char* drLeg,float drX,float drZ,float drRadius){
        const V drGoal{drX,0,drZ};
        for(int drI=0;drI<100;++drI){
            const V drDelta=drGoal-g.s.at;
            drNeed(cinema==Cutscene::None&&g.talk.title.empty(),"unexpected-interaction");
            if(horizontal(drGoal,g.s.at)<drRadius){
                drTick(drLeg,0u);
                drNeed(g.grounded,"settle");
                return;
            }
            const float drA=wrap(std::atan2(drDelta.x,drDelta.z)-g.yaw);
            const float drDX=std::sin(drA),drDZ=std::cos(drA);
            const unsigned drMove=(drDZ>.38268f?1u:drDZ<-.38268f?2u:0u)|
                                  (drDX>.38268f?8u:drDX<-.38268f?4u:0u);
            const V drFrom=g.s.at;
            drTick(drLeg,drMove);
            drNeed(horizontal(drFrom,g.s.at)>.06f&&horizontal(drFrom,g.s.at)<.29f,"stride");
        }
        drNeed(false,"unreachable");
    };
    const auto drConfirm=[&](){
        for(int drI=0;drI<16&&talkPage+1<talkPages;++drI){drTick("next",64u);key(drKeys[6],false);}
        drNeed(talkPage+1==talkPages,"page");
        drTick("accept",32u);key(drKeys[5],false);
    };
    drTick("title",0u);drTick("continue",32u);key(drKeys[5],false);
    drNeed(g.s.chapter==4&&horizontal(g.s.at,drSeed->at)<.01f&&g.returnBoatAvailable(),"continue");
    drMark("continued");
    drWalk("archive",returnBoatStops()[1].x,returnBoatStops()[1].z,.24f);
    drNeed(g.target==&returnBoatStops()[1],"archive-target");
    drTick("open-archive",16u);key(drKeys[4],false);
    drNeed(!g.talk.title.empty()&&g.talk.first==L"登船","archive-board");
    drConfirm();drNeed(cinema==Cutscene::ReturnBoatVoyage,"voyage");
    for(int drI=0;drI<530&&cinema==Cutscene::ReturnBoatVoyage;++drI)drTick("passage",0u);
    drNeed(cinema==Cutscene::None&&g.s.chapter==3&&g.talk.first==L"踏上岸","land");
    drConfirm();drTick("arrival",0u);
    drNeed(std::abs(g.s.at.x-drPier.x)<.01f&&std::abs(g.s.at.z-drPier.z-2.05f)<.01f,"arrival-location");
    drMark("landed");
    drWalk("old-lane",drOther.x,drOther.z,.24f);
    drNeed(g.target==&drOther,"salt-ferry-target");drMark("ferry");
    drWalk("pier-approach",drPier.x,drPier.z,.24f);
    drNeed(g.target==&drPier,"pier-target");drMark("pier");
    for(int drI=0;drI<12;++drI)drTick("pier-idle",0u);
    drWalk("south-edge",4.1f,-27.5f,.20f);
    drWalk("south-lane",8.2f,-27.5f,.20f);
    drWalk("east-lane",8.2f,-23.9f,.20f);
    drWalk("north-lane",4.3f,-23.9f,.20f);
    drWalk("cross-start",4.3f,-25.75f,.20f);
    drWalk("cross-east",8.2f,-25.75f,.20f);
    drWalk("cross-west",4.3f,-25.75f,.20f);
    drWalk("pier-return",drPier.x,drPier.z,.22f);
    drNeed(g.target==&drPier&&g.returnBoatAvailable(),"return-target");
    drTick("open-dawn",16u);key(drKeys[4],false);
    drNeed(!g.talk.title.empty()&&g.talk.first==L"登船","dawn-board");
    drMark("boarding-dialog");
    std::ofstream drEnd(drDir/L"done.txt");
    drArc96.flush();
    drEnd<<drN<<' '<<drBase96<<' '<<drCount+drExtra95+drExtra96+drExtra98<<'\n';drEnd.close();
    return drEnd?0:1;
}
