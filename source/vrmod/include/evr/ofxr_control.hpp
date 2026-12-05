#pragma once
// OFXR Bridge's pause, for the package's copy (2026-12-05).
// The user while playing with OFXR: "how do I turn this off during play?" - its pause key belongs to its tray, which the
// package has not; and "the dashboard freezes" (SteamVR's compositor: "Failed to wait for GPU work" for 1.5 .. 2 s at each
// opening with OFXR, less without it).
// OFXR's own control (its source, src/common/implicit_layer.cpp ManualArmControl, 0.2.14.3): the ini's control_event
// names a manual-reset event Local\OFXRBridgeArmStop-<digits> (set: OFXR stops; missing: OFXR stays off), and
// Local\OFXRBridgePause-<the same digits> (set: frame generation paused, the game's own frames go through; read each frame).
// The loader makes both, unset, for the game's life (loader.cpp ofxrEnvironment) and names the pause in EVR_OFXR_PAUSE;
// here it is set while the player chose Off in the game's VR settings (this session only) or while the session is not
// focused (SteamVR's dashboard over the game).
#include <windows.h>
#include <atomic>
#include <iterator>
namespace evr::ofxr {
inline std::atomic<bool> userOff{false},unfocused{false};
inline HANDLE pauseEvent(){
    static const HANDLE h=[]{wchar_t name[128]{};const DWORD n=GetEnvironmentVariableW(L"EVR_OFXR_PAUSE",name,DWORD(std::size(name)));
        return n&&n<std::size(name)?OpenEventW(EVENT_MODIFY_STATE|SYNCHRONIZE,FALSE,name):HANDLE(nullptr);}();
    return h;
}
inline bool available(){return pauseEvent()!=nullptr;}
// The event as the two reasons want it; whether OFXR is paused now.
inline bool apply(){
    const HANDLE h=pauseEvent();if(!h)return false;
    const bool pause=userOff.load()||unfocused.load();
    if(pause)SetEvent(h);else ResetEvent(h);
    return pause;
}
}
