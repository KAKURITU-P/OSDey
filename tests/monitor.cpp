#include "monitor.hpp"
#include "input.hpp"
#include <iostream>

using namespace osdey;
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    MonitorWriter writer(argv[1]);
    auto now = std::chrono::steady_clock::now();
    LONG id;
    while (std::cin >> id) {
        now += std::chrono::milliseconds(40);
        const auto event = id>=10 ? MonitorEvent::none : static_cast<MonitorEvent>(id);
        if (!writer.wantsFrame(now,event)) {
            std::cout << "idle" << std::endl;
            continue;
        }
        LONG flags = monitorAxis|monitorButton|monitorEditing;
        float x = .1f, y = .85f;
        int hold = -1, language = 0, output = 0;
        if (id==10) {
            flags |= monitorArmed;
            x = y = 0;
        } else if (id==11) {
            flags = monitorAxis|monitorButton|monitorDashboard;
            x = y = 0;
        } else if (id==12) {
            flags = 0;
            x = y = 0;
        } else if (event==MonitorEvent::none) {
            flags = monitorLeft|monitorAxis|monitorButton;
            x = .82f;
            y = 0;
            language = 1;
        } else if (event==MonitorEvent::hold) {
            flags = monitorLeft|monitorAxis|monitorButton|monitorPressed;
            x = y = 0;
            hold = 650;
            language = 2;
            output = 2;
        }
        writer.publish(now,{flags,x,y,hold,language,output,0,0,Detector::neutralRadius,
            Detector::directionThreshold,Detector::dominanceMargin,Detector::repeatThreshold});
        std::cout << "sent" << std::endl;
    }
}
