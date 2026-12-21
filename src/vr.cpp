#include "osc.hpp"
#include "hold.hpp"
#include "monitor.hpp"
#include "mozc.hpp"
#include "phrases.hpp"
#include "texture.hpp"
#include "placement.hpp"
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

enum class Display { full, compact, minimal, hidden };

MonitorEvent directionEvent(Key key,bool repeated) {
    switch (key) {
        case Key::up: return repeated ? MonitorEvent::repeatUp : MonitorEvent::up;
        case Key::down: return repeated ? MonitorEvent::repeatDown : MonitorEvent::down;
        case Key::left: return MonitorEvent::left;
        case Key::right: return MonitorEvent::right;
        case Key::click: return MonitorEvent::tap;
    }
    return MonitorEvent::none;
}

int run(const std::string& side, bool morse, Output mode, bool allowTest, Display display, bool diag,
        int holdMs, int repeatMs, bool haptics, bool managed, bool live, bool raw, bool shortcuts, bool showTyping, Placement placement,
        const std::string& monitorToken) {
    wchar_t path[32768];
    const auto n = GetModuleFileNameW(nullptr,path,32768);
    if (!n || n >= 32768) throw std::runtime_error("Executable path unavailable");
    auto manifest = std::filesystem::path(path).parent_path() / "actions" / "actions.json";
    EVRInitError err;
    auto* system = VR_Init(&err, VRApplication_Overlay);
    check(err, "VR_Init");
    OverlayTexture texture(raw);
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

    VRActionHandle_t pulse{};
    if (haptics && input->GetActionHandle((set+"/out/pulse").c_str(), &pulse))
        pulse = 0;
    auto vibrate = [&](bool entering) {
        if (!pulse) return;
        auto buzz = [&](float delay, float duration) {
            input->TriggerHapticVibrationAction(pulse,delay,duration,130,0.45f,active.ulRestrictedToDevice);
        };
        buzz(0, entering ? .045f : .16f);
        if (entering) buzz(.12f,.045f);
    };
    auto& id = session.overlay;
    bool layoutChanged = true;
    TrackedDeviceIndex_t attached = k_unTrackedDeviceIndexInvalid;
    std::string commands;
    auto placeOverlay = [&](VRInputValueHandle_t origin) {
        if (!id) check(osd->CreateOverlay("org.osdey.phase0","OSDey",&id),"CreateOverlay");
        const bool head = placement.anchor == Anchor::head;
        const bool billboard = placement.anchor == Anchor::billboard;
        TrackedDeviceIndex_t target = k_unTrackedDeviceIndex_Hmd;
        HmdMatrix34_t pose = placement.relative();
        if (!head) {
            InputOriginInfo_t info{};
            if (!origin || input->GetOriginTrackedDeviceInfo(origin,&info,sizeof(info)) != VRInputError_None ||
                info.devicePath != active.ulRestrictedToDevice ||
                info.trackedDeviceIndex == k_unTrackedDeviceIndex_Hmd ||
                info.trackedDeviceIndex >= k_unMaxTrackedDeviceCount) return false;
            target = info.trackedDeviceIndex;
            TrackedDevicePose_t poses[k_unMaxTrackedDeviceCount]{};
            const auto space = TrackingUniverseStanding;
            system->GetDeviceToAbsoluteTrackingPose(space,0,poses,k_unMaxTrackedDeviceCount);
            const auto& controller = poses[target];
            if (!controller.bDeviceIsConnected || !controller.bPoseIsValid) return false;
            if (billboard) {
                const auto& hmd = poses[k_unTrackedDeviceIndex_Hmd];
                if (!hmd.bPoseIsValid || !facing(placement,hmd.mDeviceToAbsoluteTracking,
                                                controller.mDeviceToAbsoluteTracking,pose)) return false;
                check(osd->SetOverlayTransformAbsolute(id,space,&pose),"billboard");
            }
        }
        if (!billboard && (layoutChanged || attached != target))
            check(osd->SetOverlayTransformTrackedDeviceRelative(id,target,&pose),"attach");
        attached = target;
        if (layoutChanged) {
            const bool card = !diag && (display == Display::compact || display == Display::minimal);
            const float scale = card ? float(cardWidth)/width : 1.0f;
            check(osd->SetOverlayWidthInMeters(id,placement.width*.01f*scale),"width");
            check(osd->SetOverlayAlpha(id,placement.alpha*.01f),"alpha");
            layoutChanged = false;
        }
        return true;
    };
    SetConsoleCtrlHandler(stop,TRUE);
    std::cout << side << (mode == Output::dry ? " DRY RUN" : mode == Output::draft ? " DRAFT" : " POST") << " | D: display | Q: quit";
    if (allowTest) std::cout << " | B: toggle 10s override request (not proof of blocking)";
    std::cout << std::endl;
    Mozc mozc(live && !diag);
    Editor editor(morse,mozc.available());
    editor.phrases = loadPhrases();
    loadSymbols(editor);
    Detector detector;
    MonitorWriter monitor(monitorToken);
    OverrideTrial trial;
    HoldButton hold;
    const bool legacy = diag || allowTest;
    Typing typing;
    bool fromStandby = false;
    bool editing = false;
    std::optional<WaitForNeutral> afterSend;
    bool shown = false;
    auto setEditing = [&](bool enable) {
        active.nPriority = enable ? k_nActionSetOverlayGlobalPriorityMin : 0;
        check(input->UpdateActionState(&active,sizeof(active),1),"change priority");
        fromStandby = false;
        afterSend.reset();
        editing = enable;
        hold = {};
        detector = {};
        editor.cancelNavigation();
        vibrate(enable);
    };
    bool ready = false;
    bool clickAvailable = false;
    auto nextReport = Clock::now();
    std::wstring report;
    const std::wstring hand = side == "left" ? L"L " : L"R ";
    std::wstring last, notice;
    auto noticeUntil = Clock::time_point::min();
    while (!stopping) {
        VREvent_t event{};
        while (system->PollNextEvent(&event,sizeof(event))) {
            if (event.eventType == VREvent_Quit) {
                system->AcknowledgeQuit_Exiting();
                return 0;
            }
        }
        bool toggle = false;
        int c = 0;
        if (managed) {
            // The manager owns the write end. Exit if it closes or crashes.
            HANDLE pipe = GetStdHandle(STD_INPUT_HANDLE);
            DWORD pending = 0, read = 0;
            if (!PeekNamedPipe(pipe,nullptr,0,nullptr,&pending,nullptr)) break;
            if (pending) {
                char chunk[512];
                if (!ReadFile(pipe,chunk,std::min<DWORD>(pending,sizeof(chunk)),&read,nullptr)) break;
                commands.append(chunk,read);
            }
            if (commands.size() > 4096) break;
            while (!commands.empty()) {
                if (commands[0] != 'P') {
                    c = commands[0];
                    commands.erase(0,1);
                    break;
                }
                const auto end = commands.find('\n');
                if (end == std::string::npos) break;
                if (placement.parse(commands.substr(1,end-1))) layoutChanged = true;
                commands.erase(0,end+1);
            }
        } else if (_kbhit()) c = _getch();
        if (c) {
            if (c == 'q' || c == 'Q') break;
            if (c == 'd' || c == 'D') {
                switch (display) {
                case Display::full: display = Display::compact; break;
                case Display::compact: display = Display::minimal; break;
                case Display::minimal: display = Display::hidden; break;
                case Display::hidden: display = Display::full; break;
                }
                layoutChanged = true;
                if (display == Display::hidden && shown) {
                    check(osd->HideOverlay(id),"HideOverlay");
                    shown = false;
                }
                last.clear();
            }
            toggle = allowTest && (c == 'b' || c == 'B');
        }
        const bool allowed = (toggle || active.nPriority) && ready && clickAvailable &&
                             !osd->IsDashboardVisible() && overrideEnabled();
        if (toggle && !allowed) std::cout << "Override refused: check bindings and settings\n";
        const bool test = trial.update(Clock::now(),toggle,allowed);
        if (legacy && test != (active.nPriority != 0)) {
            detector = {};
            editor.cancelNavigation();
            notice.clear();
        }
        if (legacy) active.nPriority = test ? k_nActionSetOverlayGlobalPriorityMin : 0;
        check(input->UpdateActionState(&active,sizeof(active),1),"UpdateActionState");
        InputAnalogActionData_t stick{};
        InputDigitalActionData_t button{};
        check(input->GetAnalogActionData(axis,&stick,sizeof(stick),active.ulRestrictedToDevice),"axis");
        check(input->GetDigitalActionData(click,&button,sizeof(button),active.ulRestrictedToDevice),"button");
        const bool dashboard = osd->IsDashboardVisible();
        ready = stick.bActive && !dashboard;
        clickAvailable = button.bActive;
        const bool pressed = clickAvailable && button.bState;
        if (!clickAvailable) trial.cancel();
        MonitorEvent recognized = MonitorEvent::none;
        bool activity = false;
        bool endTyping = false;
        if (!legacy) {
            const bool available = ready && clickAvailable;
            const auto press = available && !afterSend
                ? hold.gesture(Clock::now(),stick.x,stick.y,pressed,std::chrono::milliseconds(holdMs),shortcuts && !editor.phrases.empty())
                : Press::none;
            if (!available || (editing && !allowed)) {
                if (editing) setEditing(false);
                hold = {};
                notice.clear();
            } else if (afterSend) {
                if (afterSend->ready(Clock::now(),stick.x,stick.y,pressed)) setEditing(false);
            } else if (press == Press::hold) {
                if (editing || overrideEnabled()) {
                    recognized = MonitorEvent::hold;
                    setEditing(!editing);
                    notice.clear();
                } else {
                    notice = L"SteamVR override OFF";
                    noticeUntil = Clock::now() + std::chrono::milliseconds(1500);
                    vibrate(false);
                }
            } else if (press == Press::twice) {
                if (editing || overrideEnabled()) {
                    if (!editing) {
                        setEditing(true);
                        fromStandby = true;
                    }
                    detector = {};
                    if (editor.openPhrases()) recognized = MonitorEvent::twice;
                    notice.clear();
                } else {
                    notice = L"SteamVR override OFF";
                    noticeUntil = Clock::now() + std::chrono::milliseconds(1500);
                    vibrate(false);
                }
            } else if (editing) {
                const auto key = detector.sample(stick.x,stick.y,pressed,editor.canRepeatVertical() && press != Press::tap,
                                                 Clock::now(),std::chrono::milliseconds(repeatMs));
                if (pulse && detector.repeatedStep())
                    input->TriggerHapticVibrationAction(pulse,0,.020f,130,.30f,active.ulRestrictedToDevice);
                if (press == Press::tap) {
                    recognized = MonitorEvent::tap;
                    editor.step(Key::click);
                    fromStandby = false;
                    notice.clear();
                }
                if (key && *key != Key::click) recognized = directionEvent(*key,detector.repeatedStep());
                if (key && fromStandby && *key == Key::left) {
                    setEditing(false);
                    notice.clear();
                } else if (key && *key != Key::click) {
                    const bool phrase = editor.inPhrases();
                    const auto effect = editor.step(*key);
                    if (!editor.inPhrases()) fromStandby = false;
                    endTyping = effect == Effect::send || effect == Effect::quick;
                    activity = !endTyping && (!phrase || *key == Key::right);
                    bool sent = false;
                    notice = handle(effect,editor,mode,&sent);
                    noticeUntil = Clock::now() + std::chrono::milliseconds(1500);
                    if (effect == Effect::quick) {
                        if (sent && editor.text().empty()) afterSend.emplace();
                    } else if (sent || (effect == Effect::send && mode == Output::dry &&
                                 !packet(editor.text(), mode).empty())) {
                        if (sent && mode == Output::post) editor.clearText();
                        afterSend.emplace();
                    }
                }
            }
        } else if (!ready) {
            trial.cancel();
            detector = {};
            editor.cancelNavigation();
            notice.clear();
        } else if (auto key = detector.sample(stick.x,stick.y,pressed)) {
            recognized = directionEvent(*key,false);
            const auto effect = editor.step(*key);
            notice = handle(effect,editor,mode);
            noticeUntil = Clock::now() + std::chrono::milliseconds(1500);
        }
        typing.update(Clock::now(), showTyping && mode == Output::post && editing && !endTyping && !afterSend, activity);
        if (const auto now = Clock::now(); monitor.wantsFrame(now,recognized)) {
            LONG flags = 0;
            if (side=="left") flags |= monitorLeft;
            if (stick.bActive && std::isfinite(stick.x) && std::isfinite(stick.y)) flags |= monitorAxis;
            if (clickAvailable) flags |= monitorButton;
            if (pressed) flags |= monitorPressed;
            if (editing) flags |= monitorEditing;
            if (dashboard) flags |= monitorDashboard;
            if (editing && !afterSend && detector.isArmed()) flags |= monitorArmed;
            const auto language = editor.inputLanguage();
            monitor.publish(now,{flags, flags&monitorAxis ? stick.x : 0.f, flags&monitorAxis ? stick.y : 0.f,
                hold.progress(now,std::chrono::milliseconds(holdMs)), language==L"JP" ? 0L : language==L"Morse" ? 2L : 1L,
                static_cast<LONG>(mode), 0, 0, Detector::neutralRadius, Detector::directionThreshold,
                Detector::dominanceMargin, Detector::repeatThreshold});
        }
        mozc.update(editor.composition());
        if (!mozc.available()) editor.composition().live = false;
        std::wstring status = hand;
        if (dashboard) status += L"DASHBOARD";
        else if (!stick.bActive) status += L"NO AXIS";
        else if (!clickAvailable) status += L"AXIS ONLY";
        else if (!legacy) status += editing ? L"INPUT" : L"STANDBY";
        else status += test ? L"OVERRIDE REQUEST" : L"READ";
        status += mode == Output::dry ? L" / DRY RUN" : mode == Output::draft ? L" / DRAFT" : L" / POST";
        if (texture.usesRaw()) status += L" / RAW";
        if (live && !diag && !mozc.available()) status += L" / KANA ONLY";
        else if (editor.composition().pending()) status += L" / 未確定";
        const bool showingNotice = !notice.empty() && Clock::now() < noticeUntil;
        const bool requested = display != Display::hidden &&
            (legacy || editing || (showingNotice && ready && clickAvailable));
        const bool visible = requested && placeOverlay(stick.activeOrigin);
        if (requested && !visible) status += L" / NO POSE";
        if (!visible && shown) {
            check(osd->HideOverlay(id),"HideOverlay");
            shown = false;
        }
        const bool full = display == Display::full;
        const bool useCard = !diag && display != Display::hidden;
        const auto* phrase = editor.selectedPhrase();
        OverlayCard card;
        card.minimal = display == Display::minimal && !phrase;
        card.state = mode == Output::post ? L"OSC" : mode == Output::draft ? L"下書き" : L"練習";
        if (showingNotice) card.state = notice;
        else if (editor.composition().pending() && !card.minimal) card.state += L"  未確定";
        if (phrase)
            card.action = !phrase->immediate ? L"→ 挿入" : mode == Output::post ? L"→ 即送"
                        : mode == Output::draft ? L"→ 下書き" : L"→ 即送テスト";
        const auto reading = editor.choosing() && display != Display::minimal
            ? editor.composition().kana() : std::wstring{};
        auto label = useCard ? (phrase ? phrase->text : editor.selected())
            : editor.inPhrases() || editor.choosing() ? editor.selected() : editor.label();
        Neighbors neighbors;
        if (full) neighbors = {editor.above(), editor.below()};
        const auto header = editor.inputLanguage() + L"   " + (showingNotice ? notice : status);
        if (diag && Clock::now() >= nextReport) {
            nextReport = Clock::now() + std::chrono::milliseconds(100);
            auto percent = [](float v) { return std::to_wstring(int(v * 100)); };
            report = L"X=" + percent(stick.x) + L" Y=" + percent(stick.y)
                   + L" C=" + (clickAvailable ? (pressed ? L"1" : L"0") : L"-")
                   + (detector.isArmed() ? L" READY" : L" WAIT");
        }
        auto current = status + L"\n" + header + L"\n" + label + L"\n" + editor.text() + report + L"\n" + reading + card.state + card.action;
        if (full) current += L"\n" + neighbors.above + L"\n" + neighbors.below;
        if (current != last || (visible && !shown)) {
            std::cout << utf8(status) << " | " << utf8(editor.inPhrases() ? L"定型文" : editor.choosing() ? L"候補" : label);
            if (showingNotice) std::cout << " | " << utf8(notice);
            if (diag) std::cout << " | " << utf8(report);
            std::cout << std::endl;
            if (visible) {
                auto& pixels = render(useCard ? editor.inputLanguage() : header,label,
                                     diag ? report : editor.text(),full ? &neighbors : nullptr,reading,
                                     useCard ? &card : nullptr);
                const int rows = full ? fullHeight : useCard && card.minimal ? minimalHeight : height;
                check(texture.submit(system,osd,id,pixels,rows,useCard && !full ? cardWidth : width),"Overlay texture");
                if (!shown) check(osd->ShowOverlay(id),"ShowOverlay");
                shown = true;
            }
            last = current;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }
    return 0;
}
}

struct ConsoleEncoding {
    UINT previous = GetConsoleOutputCP();
    ConsoleEncoding() { if (previous) SetConsoleOutputCP(CP_UTF8); }
    ~ConsoleEncoding() { if (previous) SetConsoleOutputCP(previous); }
};

int main(int argc,char** argv) {
    ConsoleEncoding encoding;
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
        std::string side, monitorToken;
        Output mode = Output::dry;
        bool morse=false, test=false, diag=false;
        Display display = Display::compact;
        Placement placement;
        int holdMs = 1000, repeatMs = 300;
        bool shortcuts = true, showTyping = false;
        bool managed = false, haptics = true, live = true, raw = false;
        for (int i=1; i<argc; ++i) {
            std::string arg = argv[i];
            if ((arg == "left" || arg == "right") && side.empty()) side = arg;
            else if (arg == "--raw-overlay") raw=true;
            else if (arg == "--kana-only") live=false;
            else if (arg == "--morse") morse=true;
            else if (arg == "--typing") showTyping=true;
            else if (arg == "--no-double-click") shortcuts=false;
            else if (arg == "--osc" && mode == Output::dry) mode = Output::post;
            else if (arg == "--draft" && mode == Output::dry) mode = Output::draft;
            else if (arg == "--allow-test") test=true;
            else if (arg == "--hidden") display = Display::hidden;
            else if (arg == "--display" && i+1 < argc) {
                const std::string value = argv[++i];
                if (value == "full") display = Display::full;
                else if (value == "compact") display = Display::compact;
                else if (value == "minimal") display = Display::minimal;
                else if (value == "hidden") display = Display::hidden;
                else return 2;
            }
            else if (arg == "--diag") diag=true;
            else if (arg == "--managed") managed=true;
            else if (arg == "--monitor-map" && i+1 < argc) monitorToken=argv[++i];
            else if (arg == "--anchor" && i+1 < argc) {
                if (!placement.parse(argv[++i])) return 2;
            }
            else if (arg == "--no-haptics") haptics=false;
            else if (arg == "--repeat-ms" && i+1 < argc) {
                const std::string value = argv[++i];
                if (value.empty() || value.size() > 3 || value.find_first_not_of("0123456789") != value.npos) return 2;
                repeatMs = std::stoi(value);
                if (repeatMs < 150 || repeatMs > 600) return 2;
            }
            else if (arg == "--hold-ms" && i+1 < argc) {
                const std::string value = argv[++i];
                if (value.empty() || value.size() > 4 || value.find_first_not_of("0123456789") != value.npos) return 2;
                holdMs = std::stoi(value);
                if (holdMs < 500 || holdMs > 2000) return 2;
            }
            else return 2;
        }
        if (side.empty() || (diag && (mode != Output::dry || test))) {
            std::cerr << "Choose left or right. Use --diag without --draft, --osc or --allow-test.\n";
            return 2;
        }
        const auto lock = CreateMutexW(nullptr,FALSE,L"Local\\OSDey_VR_Session");
        if (!lock || GetLastError() == ERROR_ALREADY_EXISTS) {
            std::cerr << "OSDey is already running or unavailable.\n";
            return 3;
        }
        return run(side,morse,mode,test,display,diag,holdMs,repeatMs,haptics,managed,live,raw,shortcuts,showTyping,placement,managed ? monitorToken : std::string{});
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
