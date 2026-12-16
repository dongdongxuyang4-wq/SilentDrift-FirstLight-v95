#pragma once
#include "Gamepad.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <vector>

enum class Control{Forward,Back,Left,Right,Sprint,Jump,Attack,Parry,Pulse,Shield,Interact,Dodge,Spell,Trace,Count};

inline constexpr int ControlCount=int(Control::Count),FirstPadControl=int(Control::Sprint);
inline constexpr const wchar_t* ControlNames[]={
    L"前进",L"后退",L"向左",L"向右",L"奔跑",L"跳跃 · 攀爬",L"斩击",L"格挡",L"脉冲",L"补盾",L"交互",L"闪避",L"引钟术",L"回声分身"
};
inline constexpr std::array<UINT,ControlCount> DefaultKeys={'W','S','A','D',VK_SHIFT,VK_SPACE,'J','K','F','Q','E','X','R','V'};
inline constexpr std::array<uint32_t,ControlCount-FirstPadControl> DefaultPad={
    PadButton::LS,PadButton::A,PadButton::RB,PadButton::LB,PadButton::RT,PadButton::LT,
    PadButton::X,PadButton::B,PadButton::Y,PadButton::Down
};
inline bool assignableKey(UINT code){
    if(code==VK_SPACE||code==VK_SHIFT||code==VK_CONTROL)return true;
    if(code>='0'&&code<='9')return true;
    return code>='A'&&code<='Z'&&code!='C'&&code!='H'&&code!='L'&&code!='M'&&code!='T';
}
inline std::wstring keyName(UINT code){
    if(!assignableKey(code))return L"—";
    if(code==VK_SPACE)return L"空格";
    if(code==VK_SHIFT)return L"Shift";
    if(code==VK_CONTROL)return L"Ctrl";
    return std::wstring(1,wchar_t(code));
}
inline std::wstring_view padName(uint32_t mask){
    static constexpr std::wstring_view names[]={L"左摇杆按下",L"A",L"RB",L"LB",L"RT",L"LT",L"X",L"B",L"Y",L"十字键↓"};
    const auto id=std::find(DefaultPad.begin(),DefaultPad.end(),mask);
    return id==DefaultPad.end()?L"—":names[id-DefaultPad.begin()];
}
struct ControlBindings{
    std::array<UINT,ControlCount> keys=DefaultKeys;
    std::array<uint32_t,ControlCount-FirstPadControl> pads=DefaultPad;

    UINT key(Control action) const{
        const int index=int(action);
        if(index<0||index>=ControlCount)return 0;
        return assignableKey(keys[index])?keys[index]:0u;
    }
    uint32_t pad(Control action) const{
        const int index=int(action);
        if(index<FirstPadControl||index>=ControlCount)return 0;
        const auto mask=pads[index-FirstPadControl];
        return std::find(DefaultPad.begin(),DefaultPad.end(),mask)!=DefaultPad.end()?mask:0u;
    }

    void rebindKey(int action,UINT code){
        if(action<0||action>=ControlCount||!assignableKey(code))return;
        const auto duplicate=std::find(keys.begin(),keys.end(),code);
        if(duplicate!=keys.end())*duplicate=keys[action];
        keys[action]=code;
    }
    void rebindPad(int action,uint32_t code){
        if(action<FirstPadControl||action>=ControlCount||
           std::find(DefaultPad.begin(),DefaultPad.end(),code)==DefaultPad.end())return;
        const int index=action-FirstPadControl;
        const auto duplicate=std::find(pads.begin(),pads.end(),code);
        if(duplicate!=pads.end())*duplicate=pads[index];
        pads[index]=code;
    }
    std::wstring label(Control action,bool controller) const{
        if(int(action)<0||int(action)>=ControlCount)return L"—";
        if(controller&&int(action)<FirstPadControl)return L"左摇杆";
        return controller?std::wstring(padName(pad(action))):keyName(key(action));
    }
    std::wstring hints(std::wstring_view message,bool controller,std::vector<size_t>* sourceOffsets=nullptr) const{
        const auto latin=[](wchar_t c){
            return (c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'_';
        };
        std::wstring result;
        if(sourceOffsets)sourceOffsets->clear();
        const auto appendLabel=[&](std::wstring_view display,size_t origin){
            result+=display;
            if(sourceOffsets)sourceOffsets->resize(result.size(),origin);
        };
        for(size_t i=0;i<message.size();i++){
            const wchar_t c=message[i];
            if(message.substr(i,2)==L"空格"){appendLabel(label(Control::Jump,controller),i);++i;continue;}
            if(c>=L'A'&&c<=L'Z'&&(!i||!latin(message[i-1]))&&(i+1==message.size()||!latin(message[i+1]))){
                const auto key=std::find(DefaultKeys.begin()+FirstPadControl,DefaultKeys.end(),UINT(c));
                if(key!=DefaultKeys.end()){appendLabel(label(Control(key-DefaultKeys.begin()),controller),i);continue;}
                if(c==L'T'&&controller){appendLabel(L"View",i);continue;}
            }
            result+=c;
            if(sourceOffsets)sourceOffsets->push_back(i);
        }
        if(sourceOffsets)sourceOffsets->push_back(message.size());
        return result;
    }
};
inline ControlBindings readControlBindings(const std::filesystem::path& path){
    ControlBindings bindings;
    std::ifstream in(path);
    std::string tag;
    if(!(in>>tag)||tag!="Input1")return {};
    std::array<bool,256> used{};
    for(auto& key:bindings.keys){
        if(!(in>>key)||!assignableKey(key)||used[key])return {};
        used[key]=true;
    }
    uint32_t padMask=0;
    for(auto& button:bindings.pads){
        if(!(in>>button)||std::find(DefaultPad.begin(),DefaultPad.end(),button)==DefaultPad.end()||(padMask&button))return {};
        padMask|=button;
    }
    return bindings;
}
inline void writeControlBindings(const std::filesystem::path& path,const ControlBindings& bindings){
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(),error);
    auto temp=path;temp+=L".tmp";
    std::ofstream out(temp);
    out<<"Input1";
    for(const auto key:bindings.keys)out<<" "<<key;
    for(const auto button:bindings.pads)out<<" "<<button;
    out.close();
    if(out)MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
