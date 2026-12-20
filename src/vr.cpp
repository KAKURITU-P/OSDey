#include "osc.hpp"
#include "osd.hpp"
#include "override.hpp"
#include <openvr.h>
#include <windows.h>
#include <conio.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
using namespace osdey;
using namespace vr;
using Clock = std::chrono::steady_clock;
std::atomic_bool stopping{false};
BOOL WINAPI stop(DWORD event) {
    if (event != CTRL_C_EVENT && event != CTRL_BREAK_EVENT) return FALSE;
    stopping = true;
    return TRUE;
}
template<class T> void check(T error, const char* operation) {
    if (error != 0) throw std::runtime_error(std::string(operation) + ": " + std::to_string(error));
}

struct Session {
    VROverlayHandle_t overlay = k_ulOverlayHandleInvalid;
    VRActiveActionSet_t active{};
    ~Session() {
        if (active.ulActionSet && VRInput()) {
            active.nPriority = 0;
            VRInput()->UpdateActionState(&active, sizeof(active), 1);
        }
        if (overlay && VROverlay()) {
            VROverlay()->HideOverlay(overlay);
            VROverlay()->DestroyOverlay(overlay);
        }
        VR_Shutdown();
    }
};

bool overrideEnabled() {
    EVRSettingsError err = VRSettingsError_None;
    return VRSettings() && VRSettings()->GetBool(k_pch_SteamVR_Section,
        k_pch_SteamVR_AllowGlobalActionSetPriority, &err) && err == VRSettingsError_None;
}

int run(const std::string& side, bool morse, bool live, bool allowTest, bool hidden) {
    wchar_t path[32768];
    const auto n = GetModuleFileNameW(nullptr,path,32768);
    if (!n || n >= 32768) throw std::runtime_error("Executable path unavailable");
    auto manifest = std::filesystem::path(path).parent_path() / "actions" / "actions.json";
    EVRInitError err;
    auto* system = VR_Init(&err, VRApplication_Overlay);
    check(err, "VR_Init");
    Session session;
    auto* input = VRInput();
    auto* osd = VROverlay();
    if (!system || !input || !osd) throw std::runtime_error("OpenVR interface unavailable");
    check(input->SetActionManifestPath(manifest.u8string().c_str()), "SetActionManifestPath");
    auto& active = session.active;
    const auto set = "/actions/" + side;
    check(input->GetInputSourceHandle(("/user/hand/" + side).c_str(),&active.ulRestrictedToDevice), "hand");
    if (!active.ulRestrictedToDevice) throw std::runtime_error("Missing device restriction");
    check(input->GetActionSetHandle(set.c_str(),&active.ulActionSet), "action set");
    VRActionHandle_t axis{}, click{};
    check(input->GetActionHandle((set+"/in/position").c_str(), &axis), "position");
    check(input->GetActionHandle((set+"/in/click").c_str(), &click), "click");

    auto& id = session.overlay;
    if (!hidden) {
        check(osd->CreateOverlay("org.osdey.phase0","OSDey",&id),"CreateOverlay");
        HmdMatrix34_t pose{{{1,0,0,0},{0,1,0,-0.20f},{0,0,1,-0.9f}}};
        check(osd->SetOverlayTransformTrackedDeviceRelative(id,k_unTrackedDeviceIndex_Hmd,&pose),"pose");
        check(osd->SetOverlayWidthInMeters(id,0.54f),"width");
        check(osd->SetOverlayAlpha(id,0.90f),"alpha");
    }
    SetConsoleCtrlHandler(stop,TRUE);
    std::cout << side << (live ? " LIVE OSC" : " DRY RUN") << " | Q: quit";
    if (allowTest) std::cout << " | B: toggle 10s override request (not proof of blocking)";
    std::cout << std::endl;
    Editor editor(morse);
    Detector detector;
    OverrideTrial trial;
    bool ready = false;
    std::wstring last, notice;
    while (!stopping) {
        VREvent_t event{};
        while (system->PollNextEvent(&event,sizeof(event))) {
            if (event.eventType == VREvent_Quit) {
                system->AcknowledgeQuit_Exiting();
                return 0;
            }
        }
        bool toggle = false;
        if (_kbhit()) {
            const int c = _getch();
            if (c == 'q' || c == 'Q') break;
            toggle = allowTest && (c == 'b' || c == 'B');
        }
        const bool allowed = (toggle || active.nPriority) && ready &&
                             !osd->IsDashboardVisible() && overrideEnabled();
        if (toggle && !allowed) std::cout << "Override refused: check bindings and settings\n";
        const bool test = trial.update(Clock::now(),toggle,allowed);
        if (test != (active.nPriority != 0)) {
            detector = {};
            editor.step(Key::left);
            notice.clear();
        }
        active.nPriority = test ? k_nActionSetOverlayGlobalPriorityMin : 0;
        check(input->UpdateActionState(&active,sizeof(active),1),"UpdateActionState");
        InputAnalogActionData_t stick{};
        InputDigitalActionData_t button{};
        check(input->GetAnalogActionData(axis,&stick,sizeof(stick),active.ulRestrictedToDevice),"axis");
        check(input->GetDigitalActionData(click,&button,sizeof(button),active.ulRestrictedToDevice),"button");
        ready = stick.bActive && button.bActive && !osd->IsDashboardVisible();
        if (!ready) {
            trial.cancel();
            detector = {};
            editor.step(Key::left);
            notice.clear();
        } else if (auto key = detector.sample(stick.x,stick.y,button.bState)) {
            const auto effect = editor.step(*key);
            notice = handle(effect,editor,live);
        }
        std::wstring status = !ready ? L"INACTIVE" : test ? L"OVERRIDE REQUEST" : L"READ";
        status += live ? L"  /  OSC ON" : L"  /  DRY RUN";
        auto label = notice.empty() ? editor.label() : notice;
        auto current = status + L"\n" + label + L"\n" + editor.text();
        if (current != last) {
            std::cout << utf8(status) << " | " << utf8(label) << std::endl;
            if (!hidden) {
                auto pixels = render(status,label,editor.text());
                check(osd->SetOverlayRaw(id,pixels.data(),width,height,4),"SetOverlayRaw");
                if (last.empty()) check(osd->ShowOverlay(id),"ShowOverlay");
            }
            last = current;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }
    return 0;
}
}

int main(int argc,char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--probe") {
            auto pixels = render(L"DRY RUN", L"JP   あ行", L"あがA");
            if (std::all_of(pixels.begin(),pixels.end(),[](auto p){return p == 0xff000000u;}))
                throw std::runtime_error("blank bitmap");
            std::cout << "GDI bitmap nonblank; runtime installed=" << vr::VR_IsRuntimeInstalled()
                      << " HMD reported=" << vr::VR_IsHmdPresent() << '\n';
            vr::EVRInitError error;
            auto* system = vr::VR_Init(&error, vr::VRApplication_Background);
            if (system && error == vr::VRInitError_None) {
                int controllers = 0;
                for (uint32_t i=0; i<vr::k_unMaxTrackedDeviceCount; ++i)
                    if (system->IsTrackedDeviceConnected(i) &&
                        system->GetTrackedDeviceClass(i) == vr::TrackedDeviceClass_Controller)
                        ++controllers;
                std::cout << "Connected controllers=" << controllers << '\n';
                vr::VR_Shutdown();
            } else std::cout << "Background check: " << vr::VR_GetVRInitErrorAsSymbol(error) << '\n';
            return 0;
        }
        std::string side;
        bool morse=false, live=false, test=false, hidden=false;
        for (int i=1; i<argc; ++i) {
            std::string arg = argv[i];
            if ((arg == "left" || arg == "right") && side.empty()) side = arg;
            else if (arg == "--morse") morse=true;
            else if (arg == "--osc") live=true;
            else if (arg == "--allow-test") test=true;
            else if (arg == "--hidden") hidden=true;
            else return 2;
        }
        if (side.empty()) return 2;
        return run(side,morse,live,test,hidden);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
