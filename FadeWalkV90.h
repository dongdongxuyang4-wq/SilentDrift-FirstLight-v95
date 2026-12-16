// Included inside Desktop. Keep the legacy 30 Hz route clock distinct from the sampled draw calls.
// Only the independent verification path constructs this recorder. It does not
// set keys, write actor state, load a scene, or request a second render.
struct FadeWalkV90 final {
    std::ofstream steps90, shoes90;
    unsigned inserted90=0;
    bool entered90=false,departed90=false;
    explicit FadeWalkV90(const std::filesystem::path& dir90)
        :steps90(dir90/L"fade-walk.csv"),shoes90(dir90/L"fade-shoes.csv"){
        steps90.precision(12);
        shoes90.precision(12);
        steps90<<"native,route_tick,part,parts,dt,elapsed_in_tick,window,forward,back,left,right,jump,"
                 "pan_left,pan_right,tilt_up,tilt_down,chapter,deck,player_x,player_y,player_z,eye_x,eye_y,eye_z,"
                 "yaw,pitch,available,cheng_x,cheng_y,cheng_z,root_x,root_y,root_z,root_support,mesh,occluded,"
                 "opacity,depth,relative_size,player_mask,sheet,cell,sector,cast_slot,width,height,body_px,"
                 "atlas_px,delta_px,delta_u8_px,candidates,singles\n";
        shoes90<<"native,route_tick,part,sequence,kind,foot_x,foot_y,foot_z,cx,cy,cz,lift,radius,"
                 "floor,offset,xy,sx,sy,on_screen,margin,patch_view,cast_view,raw,strength,submitted,reason,"
                 "metric_x,metric_z,metric_ratio_sq_minus_one,metric_width\n";
        if(!steps90||!shoes90)throw std::runtime_error("Cannot open the fade observation files");
    }
    void advance90(Desktop& host90,unsigned tick90,std::string_view leg90){
        // The original movement controller already chose and latched the keys.
        // A substep always advances the game. No duplicate frozen draws.
        constexpr float tickDuration90=1.f/30.f;
        const auto& game90=host90.g;
        const float beforeZ90=game90.s.at.z;
        if(leg90!="cross-deck"||beforeZ90<18.f){
            host90.frame(tickDuration90);
            return;
        }
        const auto& renderer90=host90.r;
        const auto down90=[&](UINT key90){return key90<host90.held.size()&&host90.held[key90];};
        const bool forward90=down90(host90.bindings.key(Control::Forward));
        const bool back90=down90(host90.bindings.key(Control::Back));
        const bool left90=down90(host90.bindings.key(Control::Left));
        const bool right90=down90(host90.bindings.key(Control::Right));
        const bool jump90=down90(host90.bindings.key(Control::Jump));
        const bool straight90=forward90&&!back90&&!left90&&!right90&&!jump90&&
            !down90(VK_LEFT)&&!down90(VK_RIGHT)&&!down90(VK_UP)&&!down90(VK_DOWN);
        if(!renderer90.inspectActorShadowPixels||!renderer90.inspectNear87||!renderer90.inspectCheng89)
            throw std::runtime_error("Missing isolated Cheng GPU readback");
        const bool board90=straight90&&game90.s.chapter==1&&
            game90.s.shipDeck==ShipDeck::Lower&&game90.grounded;
        // Two fixed windows on one uninterrupted walk. Timing never depends
        // on the measured alpha, rejection reason, atlas binding or pixel count.
        const bool entry90=board90&&!entered90&&beforeZ90>=27.10f&&beforeZ90<27.28f;
        const bool exit90=board90&&!departed90&&beforeZ90>=31.50f&&beforeZ90<31.70f;
        entered90=entered90||entry90;
        departed90=departed90||exit90;
        const unsigned parts90=entry90?5u:exit90?13u:1u;
        const unsigned nativeBase90=tick90+inserted90;
        float elapsed90=0.f;
        for(unsigned part90=0;part90<parts90;++part90){
            const float dt90=part90+1u==parts90?tickDuration90-elapsed90:.001f;
            host90.frame(dt90);
            elapsed90+=dt90;
            if(host90.screen!=Screen::Play||host90.cinema!=Cutscene::None||
               game90.s.chapter!=1||game90.s.shipDeck!=ShipDeck::Lower||game90.saveFailed)
                throw std::runtime_error("Cross-deck walk interrupted");
            const unsigned native90=nativeBase90+part90;
            const auto model90=renderer90.actorFooting(3);
            const auto pixels90=renderer90.nearPixels87();
            const auto surface90=renderer90.actorShadowPixels();
            if(!surface90.width||!surface90.height)
                throw std::runtime_error("No receiver measurement");
            unsigned count90=0,single90=0;
            for(const auto& m90:renderer90.actorContactMarks()){
                if(m90.actor!=3)continue;
                if(std::string_view(m90.kind)=="single")++single90;
                const float floor90=game90.contactDeckHeight(m90.center,3);
                shoes90<<native90<<','<<tick90<<','<<part90+1u<<','<<count90++<<','<<m90.kind
                    <<','<<m90.foot.x<<','<<m90.foot.y<<','<<m90.foot.z
                    <<','<<m90.center.x<<','<<m90.center.y<<','<<m90.center.z
                    <<','<<m90.lift<<','<<m90.radius<<','<<floor90<<','<<m90.center.y-floor90<<','<<m90.xy<<',';
                if(m90.xy)shoes90<<m90.sx;
                shoes90<<',';
                if(m90.xy)shoes90<<m90.sy;
                shoes90<<','<<m90.onScreen<<','<<m90.margin<<','<<m90.patchInView<<','<<m90.castInView
                    <<','<<m90.rawStrength<<','<<m90.strength<<','<<m90.submitted<<','<<m90.reason
                    <<','<<m90.boundMetric91.x<<','<<m90.boundMetric91.y<<','<<m90.boundMetric91.z
                    <<','<<m90.boundMetric91.w<<'\n';
            }
            V root90{};
            bool available90=false;
            game90.forFlightFollowers([&](int member90,V at90){
                if(member90==3){root90=at90;available90=true;}
            });
            steps90<<native90<<','<<tick90<<','<<part90+1u<<','<<parts90<<','<<dt90<<','<<elapsed90
                <<','<<(entry90?"entry":exit90?"exit":"ordinary")
                <<','<<forward90<<','<<back90<<','<<left90<<','<<right90<<','<<jump90
                <<','<<down90(VK_LEFT)<<','<<down90(VK_RIGHT)<<','<<down90(VK_UP)<<','<<down90(VK_DOWN)
                <<','<<game90.s.chapter<<','<<int(game90.s.shipDeck)
                <<','<<game90.s.at.x<<','<<game90.s.at.y<<','<<game90.s.at.z
                <<','<<host90.eye.x<<','<<host90.eye.y<<','<<host90.eye.z
                <<','<<game90.yaw<<','<<game90.pitch<<','<<available90
                <<','<<root90.x<<','<<root90.y<<','<<root90.z
                <<','<<model90.foot.x<<','<<model90.foot.y<<','<<model90.foot.z<<','<<model90.support
                <<','<<model90.submitted<<','<<model90.occluded<<','<<model90.opacity
                <<','<<model90.depth87<<','<<model90.relativeSize87<<','<<model90.nearSight87
                <<','<<model90.sheet<<','<<model90.cell<<','<<model90.sector<<','<<model90.castSlot
                <<','<<surface90.width<<','<<surface90.height<<','<<pixels90[5]<<','<<pixels90[6]
                <<','<<pixels90[7]<<','<<pixels90[8]<<','<<count90<<','<<single90<<'\n';
        }
        inserted90+=parts90-1u;
        if(!steps90||!shoes90)throw std::runtime_error("Incomplete fade observation write");
    }
    void finish90(){
        steps90.flush();shoes90.flush();
        if(!steps90||!shoes90)throw std::runtime_error("Incomplete fade observation flush");
        if(!entered90||!departed90||inserted90!=16u)
            throw std::runtime_error("The straight walk did not cross both timed windows");
    }
};
