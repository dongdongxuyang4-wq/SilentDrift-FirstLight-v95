#pragma once
#include <windows.h>
#include <xinput.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

#pragma comment(lib, "xinput.lib")

namespace PadButton {
inline constexpr uint32_t A=XINPUT_GAMEPAD_A,B=XINPUT_GAMEPAD_B,X=XINPUT_GAMEPAD_X,Y=XINPUT_GAMEPAD_Y,
    Up=XINPUT_GAMEPAD_DPAD_UP,Down=XINPUT_GAMEPAD_DPAD_DOWN,Left=XINPUT_GAMEPAD_DPAD_LEFT,Right=XINPUT_GAMEPAD_DPAD_RIGHT,
    Start=XINPUT_GAMEPAD_START,View=XINPUT_GAMEPAD_BACK,LB=XINPUT_GAMEPAD_LEFT_SHOULDER,RB=XINPUT_GAMEPAD_RIGHT_SHOULDER,
    LS=XINPUT_GAMEPAD_LEFT_THUMB,RS=XINPUT_GAMEPAD_RIGHT_THUMB,LT=1u<<16,RT=1u<<17;
}

struct PadStick {float x=0,y=0;};
struct PadFrame {
    PadStick move,look;
    uint32_t buttons=0,pressed=0;
    bool disconnected=false;
    bool used() const{return pressed||std::hypot(move.x,move.y)>.12f||std::hypot(look.x,look.y)>.12f;}
    bool held(uint32_t mask) const{return (buttons&mask)!=0;}
    bool hit(uint32_t mask) const{return (pressed&mask)!=0;}
};

inline PadStick padStick(SHORT x,SHORT y,float deadZone){
    const float radius=std::hypot(float(x),float(y));
    if(radius<=deadZone)return {};
    const float gain=std::min(1.f,(radius-deadZone)/(32767.f-deadZone))/radius;
    return {x*gain,y*gain};
}

class Gamepad {
public:
    using Reader=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
    explicit Gamepad(Reader source=XInputGetState):read(source){}

    void suspend(){armed=false;previous=0;}
    PadFrame sample(float dt){
        XINPUT_STATE state{};
        if(slot<XUSER_MAX_COUNT){
            if(read(slot,&state)==ERROR_SUCCESS)return translate(state.Gamepad);
            slot=XUSER_MAX_COUNT;suspend();scanDelay=.65f;
            PadFrame released;released.disconnected=true;return released;
        }
        scanDelay-=dt;
        if(scanDelay>0)return {};
        scanDelay=.65f;
        for(DWORD index=0;index<XUSER_MAX_COUNT;index++){
            if(read(index,&state)!=ERROR_SUCCESS)continue;
            slot=index;suspend();return translate(state.Gamepad);
        }
        return {};
    }

private:
    Reader read;
    DWORD slot=XUSER_MAX_COUNT;
    float scanDelay=0;
    uint32_t previous=0;
    bool armed=false;

    PadFrame translate(const XINPUT_GAMEPAD& state){
        PadFrame result;
        result.move=padStick(state.sThumbLX,state.sThumbLY,XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
        result.look=padStick(state.sThumbRX,state.sThumbRY,XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
        // Suppress residual drift after XInput's radial dead zone. Keep the
        // full original response curve once a stick is deliberately moving.
        const auto settleStick=[this](PadStick& axis,bool& moving){
            const float threshold=armed&&moving?.06f:.12f;
            moving=std::hypot(axis.x,axis.y)>threshold;
            if(!moving)axis={};
        };
        settleStick(result.move,moveActive);
        settleStick(result.look,lookActive);
        result.buttons=state.wButtons&0xF3FFu;
        if(state.bLeftTrigger>((previous&PadButton::LT)?24:38))result.buttons|=PadButton::LT;
        if(state.bRightTrigger>((previous&PadButton::RT)?24:38))result.buttons|=PadButton::RT;
        if(!armed){
            armed=!result.buttons&&state.bLeftTrigger<=24&&state.bRightTrigger<=24&&
                result.move.x==0&&result.move.y==0&&result.look.x==0&&result.look.y==0;
            return {};
        }
        result.pressed=result.buttons&~previous;
        previous=result.buttons;
        return result;
    }
    bool moveActive=false,lookActive=false;
};

struct PadMenuRepeat {
    int x=0,y=0;
    float wait=0;
    void clear(){x=y=0;wait=0;}
    bool advance(const PadFrame& frame,float dt){
        const int horizontal=int(frame.held(PadButton::Right))-int(frame.held(PadButton::Left));
        const int vertical=int(frame.held(PadButton::Down))-int(frame.held(PadButton::Up));
        const float sx=horizontal||vertical?float(horizontal):frame.move.x;
        const float sy=horizontal||vertical?float(vertical):-frame.move.y;
        const float trigger=x||y?.39f:.55f;
        int dx=0,dy=0;
        // Keep the held stick direction through small fluctuations near a diagonal.
        constexpr float axisMargin=.08f;
        const bool stickOnly=!horizontal&&!vertical;
        if(stickOnly&&x*sx>=trigger&&x*sx+axisMargin>=std::abs(sy))dx=x;
        else if(stickOnly&&y*sy>=trigger&&y*sy+axisMargin>=std::abs(sx))dy=y;
        else if(std::abs(sx)>=std::abs(sy)&&std::abs(sx)>=trigger)dx=sx>0?1:-1;
        else if(std::abs(sy)>=trigger)dy=sy>0?1:-1;
        if(!dx&&!dy){clear();return false;}
        if(dx!=x||dy!=y){x=dx;y=dy;wait=.35f;return true;}
        wait-=dt;
        if(wait>0)return false;
        wait=.13f;return true;
    }
};

inline std::wstring padHints(std::wstring_view text){
    const auto latin=[](wchar_t c){
        return (c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'_';
    };
    std::wstring result;
    for(size_t i=0;i<text.size();i++){
        const wchar_t c=text[i];
        if((!i||!latin(text[i-1]))&&(i+1==text.size()||!latin(text[i+1]))){
            switch(c){
            case L'E':result+=L"X";continue;
            case L'F':result+=L"RT";continue;
            case L'J':result+=L"RB";continue;
            case L'K':result+=L"LB";continue;
            case L'Q':result+=L"LT";continue;
            case L'R':result+=L"Y";continue;
            case L'T':result+=L"View";continue;
            case L'V':result+=L"十字键↓";continue;
            case L'X':result+=L"B";continue;
            }
        }
        if(text.substr(i,2)==L"空格"){result+=L"A";++i;}
        else result+=c;
    }
    return result;
}
