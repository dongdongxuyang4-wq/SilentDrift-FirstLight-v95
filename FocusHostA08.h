#pragma once
// A real, hidden, non-activating target for messages owned by this process.
// Rendering is offscreen. There is no hardware input, cursor grab or system activation.
static int runFocusA08(HINSTANCE instance,const std::filesystem::path& focusRoot){
    Host ownerA08{};
    WNDCLASSEXW clsA08{};
    clsA08.cbSize=sizeof(clsA08);clsA08.hInstance=instance;
    clsA08.lpfnWndProc=events;clsA08.lpszClassName=L"SilentDriftIsolatedFocusA08";
    if(!RegisterClassExW(&clsA08))throw std::runtime_error("A08 could not register a private window");
    struct ReleaseA08{
        WNDCLASSEXW& wc;
        HWND hwnd;
        ~ReleaseA08(){
            if(hwnd&&IsWindow(hwnd))DestroyWindow(hwnd);
            UnregisterClassW(wc.lpszClassName,wc.hInstance);
        }
    } lifetimeA08{clsA08,CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,clsA08.lpszClassName,
        L"A08",WS_POPUP,0,0,1366,768,nullptr,nullptr,instance,&ownerA08)};
    if(!lifetimeA08.hwnd||IsWindowVisible(lifetimeA08.hwnd)||GetActiveWindow()==lifetimeA08.hwnd)
        throw std::runtime_error("A08 requires a hidden, inactive host");
    ownerA08.width=1366;ownerA08.height=768;
    ownerA08.renderer=std::make_unique<Renderer>();
    ownerA08.renderer->init(nullptr,ownerA08.width,ownerA08.height);
    ownerA08.desktop=std::make_unique<Desktop>(*ownerA08.renderer,lifetimeA08.hwnd,false,Desktop::readPadA08);
    return ownerA08.desktop->verifyFocusA08(focusRoot);
}
