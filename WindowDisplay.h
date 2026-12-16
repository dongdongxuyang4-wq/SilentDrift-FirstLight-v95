#pragma once
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>

inline constexpr std::array<SIZE,4> WindowSizes={{{960,540},{1280,720},{1600,900},{1920,1080}}};

struct WindowDisplay{
    RECT windowed{};
    int preset=-1;
    bool fullscreen=false;

    bool hasWindow() const{
        return windowed.right>windowed.left&&windowed.bottom>windowed.top;
    }
};

inline RECT fitWindowRect(RECT requested,RECT work){
    if(work.right<=work.left||work.bottom<=work.top)return requested;
    // Match WM_GETMINMAXINFO when restoring a window on a larger desktop.
    const LONG availableWidth=work.right-work.left,availableHeight=work.bottom-work.top;
    const LONG width=std::clamp(requested.right-requested.left,std::min(850L,availableWidth),availableWidth);
    const LONG height=std::clamp(requested.bottom-requested.top,std::min(552L,availableHeight),availableHeight);
    RECT overlap{};
    const bool visible=IntersectRect(&overlap,&requested,&work)!=FALSE;
    const LONG x=visible?std::clamp(requested.left,work.left,work.right-width):work.left+(work.right-work.left-width)/2;
    const LONG y=visible?std::clamp(requested.top,work.top,work.bottom-height):work.top+(work.bottom-work.top-height)/2;
    return RECT{x,y,x+width,y+height};
}

inline WindowDisplay readWindowDisplay(const std::filesystem::path& file){
    std::ifstream input(file);
    std::string tag;
    LONG x=0,y=0,width=0,height=0;
    int preset=-1,full=0;
    if(!(input>>tag>>x>>y>>width>>height>>preset>>full)||tag!="Display1"||
        x< -100000||x>100000||y< -100000||y>100000||
        width<1||width>16384||height<1||height>16384||
        preset< -1||preset>=int(WindowSizes.size())||(full!=0&&full!=1))return {};
    return {{x,y,x+width,y+height},preset,full!=0};
}

inline void writeWindowDisplay(const std::filesystem::path& file,const WindowDisplay& display){
    if(!display.hasWindow())return;
    std::error_code error;
    std::filesystem::create_directories(file.parent_path(),error);
    auto temp=file;temp+=L".tmp";
    std::ofstream output(temp);
    const auto& r=display.windowed;
    output<<"Display1 "<<r.left<<" "<<r.top<<" "<<r.right-r.left<<" "<<r.bottom-r.top<<" "<<
        display.preset<<" "<<int(display.fullscreen);
    output.close();
    if(output)MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
