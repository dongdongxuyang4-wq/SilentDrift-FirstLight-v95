// Isolated V77 title continuations, including V95 gate and shield expiry routes.
    int verifyShieldV94(const std::filesystem::path& rootShield94,bool far94){
        const auto save94=rootShield94/L"isolated.save",proof94=rootShield94/L"proof";
        const bool gate95=rootShield94.filename()==L"gate",reuse95=rootShield94.filename()==L"reuse";
        const bool onlyCart94=rootShield94.filename()==L"cart"||reuse95;
        if(win||!g.savePath.empty()||screen!=Screen::Title||r.width!=1366u||r.height!=768u||
           (rootShield94.filename()!=L"near"&&!onlyCart94&&!far94&&!gate95)||far94!=(rootShield94.filename()==L"far")||
           !std::filesystem::is_regular_file(save94)||std::filesystem::hard_link_count(save94)!=1||
           (GetFileAttributesW(save94.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)||!std::filesystem::create_directory(proof94))return 2;
        std::ofstream log94(proof94/L"frames.csv");
        log94.exceptions(std::ios::failbit|std::ios::badbit);
        log94<<std::setprecision(10)
             <<"frame,leg,time,play,chapter,preview,failed,cinema,dialog,revision,route,stage,paused,cleared,active,ambush,"
               "x,y,z,yaw,car_x,car_z,distance,hp,shield,integrity,delay,pressure,raiders,nearby,absorb,received,"
               "enter,right,q,shield_vk,pad,needs_self,needs_cart,near_cart,cooling,share,useful,"
               "tile_count,caption,key,ready,fill,card_count,instruction,left,r,spell_vk,spell_delay,clock,gold,gate,"
               "terminal_x,terminal_y,terminal_z,last_hurt,crew,recording,timer,grounded_pre,ground_pre,swim,"
               "spell_pose,spell_marks,spell_damage,relay_brake,feedback\n";
        int step94=0;
        const auto fail94=[&](const char* reason94){
            log94.flush();
            std::ofstream(proof94/L"failure.txt")<<reason94<<" frame="<<step94<<" shield="<<g.s.shield
                <<" integrity="<<g.rescue.integrity<<" delay="<<g.shieldDelay<<" distance="<<horizontal(g.s.at,g.rescue.at)<<'\n';
            return 1;
        };
        g.savePath=save94;
        refreshContinueCard();
        auto seed94=std::make_unique<Save>();
        if(!g.hasSave||!g.read(*seed94)||seed94->chapter!=3||seed94->rescueRoute!=2||seed94->rescueStage!=(gate95?2:3)||
           seed94->rescuePaused||seed94->rescueAmbushCleared||seed94->rescueCondition!=100||seed94->shield!=100.f)
            return fail94("Expected the V77 east rescue checkpoint");
        const UINT shieldVK94=bindings.key(Control::Shield),rightVK94=bindings.key(Control::Right);
        const UINT leftVK95=bindings.key(Control::Left),spellVK95=bindings.key(Control::Spell);
        for(UINT code95:{shieldVK94,rightVK94,leftVK95,spellVK95})
            if(!code95||code95>=256u)return fail94("Invalid default controls");
        const auto terminal95=rescueTerminal(2);
        const auto csv94=[](std::wstring_view str94){
            if(str94.empty())return std::string("\"\"");
            const int length94=static_cast<int>(str94.size());
            const int bytes94=WideCharToMultiByte(CP_UTF8,0,str94.data(),length94,nullptr,0,nullptr,nullptr);
            std::string raw94(static_cast<size_t>(bytes94),'\0');
            if(bytes94<=0||WideCharToMultiByte(CP_UTF8,0,str94.data(),length94,raw94.data(),bytes94,nullptr,nullptr)!=bytes94)
                throw std::runtime_error("V94 caption conversion failed");
            std::string quoted94="\"";
            for(char ch94:raw94){if(ch94=='"')quoted94.push_back('"');quoted94.push_back(ch94);}
            return quoted94+"\"";
        };
        const auto tick94=[&](const char* leg94,bool enter94=false,bool right94=false,bool refill94=false,
                              bool left95=false,bool spell95=false){
            std::wstring caption94,keyName94,card94;
            int tiles94=0,cards94=0;
            bool ready94=false;
            float fill94=0.f;
            if(enter94)key(VK_RETURN,true);
            if(right94!=bool(held[rightVK94]))key(rightVK94,right94);
            if(left95!=bool(held[leftVK95]))key(leftVK95,left95);
            if(spell95)key(spellVK95,true);
            if(refill94)key(shieldVK94,true);
            const auto serial94=g.combatSerial;
            const bool planted96=g.grounded;
            const float ground96=groundAt(g.s.chapter,g.s.at.x,g.s.at.z);
            inspectShieldTile94=[&](std::wstring_view text94,std::wstring_view key94,bool valid94,float arc94){
                ++tiles94;caption94.assign(text94);keyName94.assign(key94);ready94=valid94;fill94=arc94;
            };
            inspectShieldEscort94=[&](std::wstring_view line94){++cards94;card94.assign(line94);};
            try{frame(1.f/30.f);}
            catch(...){inspectShieldTile94={};inspectShieldEscort94={};throw;}
            inspectShieldTile94={};inspectShieldEscort94={};
            ++step94;
            int foes94=0,nearby94=0;
            const auto& pod94=g.rescue;
            for(const auto& unit94:g.enemies)if(Game::isRescueRaider(unit94)&&unit94.hp>0.f){
                ++foes94;
                if(unit94.stun<=0.f&&horizontal(unit94.at,pod94.at)<7.9f)++nearby94;
            }
            float absorbed94=0.f,received94=0.f;
            for(const auto& impact94:g.combatContacts)if(impact94.serial>serial94&&impact94.source==CombatSource::Enemy){
                absorbed94+=impact94.shield;received94+=impact94.damage;
            }
            int spellMarks96=0;
            float spellDamage96=0.f;
            for(const auto& effect96:g.combatContacts){
                if(effect96.serial<=serial94||effect96.source!=CombatSource::Spell)continue;
                ++spellMarks96;spellDamage96+=effect96.damage;
            }
            const auto cue94=shieldCue94();
            log94<<step94<<','<<leg94<<','<<g.time<<','<<(screen==Screen::Play)<<','<<g.s.chapter<<','<<g.preview
                 <<','<<g.saveFailed<<','<<int(cinema)<<','<<!g.talk.title.empty()<<','<<g.saveRevision<<','<<g.s.rescueRoute
                 <<','<<g.s.rescueStage<<','<<g.s.rescuePaused<<','<<g.s.rescueAmbushCleared<<','<<pod94.active<<','<<pod94.ambush
                 <<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.yaw<<','<<pod94.at.x<<','<<pod94.at.z
                 <<','<<horizontal(g.s.at,pod94.at)<<','<<g.s.hp<<','<<g.s.shield<<','<<pod94.integrity<<','<<g.shieldDelay
                 <<','<<pod94.pressure<<','<<foes94<<','<<nearby94<<','<<absorbed94<<','<<received94<<','<<int(held[VK_RETURN])
                 <<','<<int(held[rightVK94])<<','<<int(held[shieldVK94])<<','<<shieldVK94<<','<<preferPad<<','<<cue94.self
                 <<','<<cue94.cart<<','<<cue94.nearCart<<','<<cue94.cooling<<','<<cue94.share()<<','<<cue94.useful()
                 <<','<<tiles94<<','<<csv94(caption94)<<','<<csv94(keyName94)<<','<<ready94<<','<<fill94<<','<<cards94
                 <<','<<csv94(card94)<<','<<int(held[leftVK95])<<','<<int(held[spellVK95])<<','<<spellVK95<<','<<g.spellDelay
                 <<','<<pod94.clock<<','<<g.rescueClockReady()<<','<<g.rescueGateNearby()<<','<<terminal95.x<<','<<terminal95.y
                 <<','<<terminal95.z<<','<<g.lastHurt<<','<<g.s.crew<<','<<int(g.trace.state)<<','<<g.statusTimer
                 <<','<<planted96<<','<<ground96<<','<<g.swimming<<','<<g.spellPose<<','<<spellMarks96
                 <<','<<spellDamage96<<','<<g.relay.brake<<','<<csv94(g.status)<<'\n';
            log94.flush();
            if(enter94)key(VK_RETURN,false);
            if(spell95)key(spellVK95,false);
            if(refill94)key(shieldVK94,false);
            const bool beforeGate95=gate95&&g.s.rescueStage==2;
            return step94==1?screen==Screen::Title:screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&
                !g.preview&&!g.saveFailed&&g.saveRevision==(gate95&&!beforeGate95?1u:0u)&&pod94.active&&
                pod94.ambush==!beforeGate95&&g.s.hp>0.f&&foes94==(beforeGate95?0:3);
        };
        if(!tick94("title")||!tick94("continue",true)||horizontal(g.s.at,seed94->at)>.01f)
            return fail94("Title continue interrupted");
        const auto left95Step=[&](const char* tag95){return tick94(tag95,false,false,false,true);};
        if(gate95){
            const auto cast95=[&](const char* tag95){return tick94(tag95,false,false,false,false,true);};
            if(!g.rescueGateNearby()||g.rescueClockReady()||!cast95("blue"))return fail94("Blue gate input unavailable");
            for(int a95=0;a95<9;++a95)
                if(!left95Step("leave"))return fail94("Could not leave the terminal");
            while(step94<105&&!g.rescueClockReady())
                if(!tick94("outside"))return fail94("Outside wait interrupted");
            if(g.rescueGateNearby()||!g.rescueClockReady()||!cast95("outside-gold"))
                return fail94("Out-of-range gold input unavailable");
            for(int d95=0;d95<9;++d95)
                if(!tick94("approach",false,true))return fail94("Could not return to the terminal");
            if(!g.rescueGateNearby()||g.spellDelay<=0.f||!g.rescueClockReady()||!cast95("cooling-gold"))
                return fail94("In-range cooling control unavailable");
            while(step94<448&&(g.spellDelay>0.f||!g.rescueClockReady()))
                if(!tick94("wait"))return fail94("Waiting for usable gold interrupted");
            if(g.spellDelay>0.f||!g.rescueClockReady()||!cast95("open")||!g.rescue.ambush||g.s.rescueStage!=3)
                return fail94("Terminal did not open");
            auto disk95=std::make_unique<Save>();
            if(!g.read(*disk95)||disk95->rescueRoute!=2||disk95->rescueStage!=3||disk95->rescuePaused||
               disk95->rescueAmbushCleared||disk95->rescueCondition!=100)return fail94("Opened gate was not persisted");
            for(int tail95=0;tail95<4;++tail95)
                if(!tick94("opened"))return fail94("Opened gate interrupted");
            return 0;
        }
        if(!tick94("full",false,false,true))return fail94("Initial shield check interrupted");
        const auto distance94=[&](){return horizontal(g.s.at,g.rescue.at);};
        const auto press94=[&](const char* leg94){return tick94(leg94,false,false,true);};
        if(far94){
            while(step94<55&&distance94()<6.84f)
                if(!tick94("outward",false,true))return fail94("Movement interrupted");
            if(!tick94("stop")||distance94()<6.5f)return fail94("Could not leave sharing range");
            while(step94<80&&g.rescue.integrity>=97.f)
                if(!tick94("pressure"))return fail94("Outside wait interrupted");
            if(g.s.shield<99.f||g.rescue.integrity>=97.f||!press94("far-blocked")||!tick94("release"))
                return fail94("Outside full-shield control unavailable");
        }
        const auto reached94=[&](){
            if(onlyCart94)return g.s.shield>=99.f&&g.rescue.integrity<97.f;
            return g.s.shield<99.f&&g.rescue.integrity<(far94?97.f:79.f);
        };
        while(step94<133&&!reached94())
            if(!tick94("pressure"))return fail94("Ambush damage wait interrupted");
        if(!reached94())return fail94("Requested natural shield state not reached");
        if(!press94(far94?"self":onlyCart94?"cart":"shared")||!tick94("release")||!press94("cooldown"))
            return fail94("Refill sequence interrupted");
        if(reuse95){
            // Start at F27. Even an all-water 16.56 m span takes up to 119 ticks at 4.2 m/s.
            // Keep the 18 m target. Switch direction early enough to swim all the way back.
            while(step94<150&&distance94()<18.f)
                if(!tick94("withdraw",false,true))return fail94("Withdrawal interrupted");
            if(distance94()<18.f)return fail94("Could not draw away from the pod");
            while(step94<260&&g.shieldDelay>3.65f)
                if(!tick94("hold"))return fail94("Cooldown wait interrupted");
            while(step94<300&&distance94()>5.45f&&g.shieldDelay>.18f)
                if(!left95Step("return"))return fail94("Return interrupted");
            if(distance94()>5.45f||g.rescue.integrity>=97.f)return fail94("Damaged pod was not reached");
            while(step94<320&&g.shieldDelay>4.f/30.f)
                if(!tick94("settle"))return fail94("Final cooldown interrupted");
            if(g.shieldDelay<=2.f/30.f||!press94("late-blocked"))return fail94("Late rejection unavailable");
            while(step94<330&&g.shieldDelay>0.f)
                if(!tick94("expire"))return fail94("Expiry interrupted");
            if(g.shieldDelay>0.f||!shieldCue94().share()||!press94("reuse"))
                return fail94("No second refill opportunity");
        }
        for(int follow94=0;follow94<16;++follow94)
            if(!tick94("follow"))return fail94("Cooldown observation interrupted");
        return 0;
    }
