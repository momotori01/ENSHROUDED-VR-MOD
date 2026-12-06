#pragma once
// OFXR Bridge's on/off from the mod, for the package's copy (2026-12-05, 0.4.0's way 2026-12-06).
// The user while playing with OFXR: "how do I turn this off during play?" - its pause key belongs to its tray, which the
// package has not; and "the dashboard freezes" (SteamVR's compositor: "Failed to wait for GPU work" for 1.5 .. 2 s at each
// opening with OFXR, less without it).
// 0.2.14.3 (its source, src/common/implicit_layer.cpp ManualArmControl): the ini's control_event names a manual-reset event
// Local\OFXRBridgeArmStop-<digits> (set: OFXR stops; missing: OFXR stays off), and Local\OFXRBridgePause-<the same digits>
// (set: frame generation paused, the game's own frames go through; read each frame).
// 0.4.0 (2026-12-06 device run: "turned it off in the settings and it did not go off"): its layer still opens the pause
// event but never reads it (pause_requested() has no caller), and its stop is final for the session
// (openxr_layer.cpp SessionState::manual_stop_applied, "terminal for this XrSession"). Its way to turn generation off and on
// again is its control, the one its F10 menu uses: OFXR_GetControlSnapshotV1 / OFXR_RequestControlV1, exported by its
// layer's DLL "for optional producers ... while both modules share one process" (include/xrfg/provider_api.hpp). A request
// writes enabled= to ofxr_bridge.ini beside the DLL; its per-game profile puts enabled=1 back at the next start
// (src/layer/autonomous_runtime.hpp apply_runtime_settings), so Off stays this session's.
// The loader makes both events, unset, for the game's life (loader.cpp ofxrEnvironment) and names the pause in
// EVR_OFXR_PAUSE - the mark that OFXR is the package's copy; here the pause is set and the control asked for Off while the
// player chose Off in the game's VR settings (this session only) or while the session is not focused (SteamVR's dashboard
// over the game).
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <iterator>
#include <mutex>
namespace evr::ofxr {
// OFXR's own layouts (include/xrfg/provider_api.hpp, 0.4.0).
struct ControlV1 { std::uint32_t struct_size{sizeof(ControlV1)}; std::int32_t enabled{1},backend{},preset{1},scale{2},backward{},motion_vectors{}; };
struct SnapshotV1 { std::uint32_t struct_size{sizeof(SnapshotV1)}; std::uint32_t api_version{1}; ControlV1 desired{};
    std::uint64_t revision{}; std::uint32_t sessions{},pending{},bypass{},ready{},errors{}; std::int32_t last_error{}; };
static_assert(sizeof(ControlV1)==28 && sizeof(SnapshotV1)==72);   // 4+4+28, the revision at 40, 5x4+4 after it
inline std::atomic<bool> userOff{false},unfocused{false};
// The control's answer to the last change: -1 not found (OFXR's DLL not loaded, or an OFXR without it), 0 refused,
// 1 asked, 2 already so.
inline std::atomic<int> lastRequest{-1};
inline HANDLE pauseEvent(){
    static const HANDLE h=[]{wchar_t name[128]{};const DWORD n=GetEnvironmentVariableW(L"EVR_OFXR_PAUSE",name,DWORD(std::size(name)));
        return n&&n<std::size(name)?OpenEventW(EVENT_MODIFY_STATE|SYNCHRONIZE,FALSE,name):HANDLE(nullptr);}();
    return h;
}
inline bool available(){return pauseEvent()!=nullptr;}
inline int requestEnabled(bool on){
    using Get=int(*)(SnapshotV1*);using Request=int(*)(const ControlV1*);
    const HMODULE m=GetModuleHandleW(L"XR_APILAYER_XRFrameBridge_diagnostic.dll");if(!m)return -1;
    const auto get=reinterpret_cast<Get>(reinterpret_cast<void*>(GetProcAddress(m,"OFXR_GetControlSnapshotV1")));
    const auto request=reinterpret_cast<Request>(reinterpret_cast<void*>(GetProcAddress(m,"OFXR_RequestControlV1")));
    if(!get||!request)return -1;
    SnapshotV1 s{};if(!get(&s))return 0;
    if((s.desired.enabled!=0)==on)return 2;
    ControlV1 c=s.desired;c.struct_size=sizeof(ControlV1);c.enabled=on?1:0;   // the rest as OFXR has it
    return request(&c)?1:0;
}
// The event and the control as the two reasons want them; whether OFXR is paused now.
inline bool apply(){
    const HANDLE h=pauseEvent();if(!h)return false;
    static std::mutex order;std::scoped_lock lock(order);   // the game's thread and the settings' press: the last state wins
    const bool pause=userOff.load()||unfocused.load();
    if(pause)SetEvent(h);else ResetEvent(h);
    lastRequest=requestEnabled(!pause);
    return pause;
}
}
