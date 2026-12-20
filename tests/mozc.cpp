#include "mozc.hpp"
#include "osc.hpp"
#include <iostream>
using namespace osdey;

int main() {
    Mozc engine(true);
    Editor e(false,true);
    auto& b = e.composition();
    auto wait = [&] {
        for (int i=0; i<600 && engine.available() && !b.size(); ++i) {
            engine.update(b);
            Sleep(10);
        }
        std::cout << utf8(e.text()) << " (" << b.size() << ")\n";
        return b.size()>1;
    };
    for (auto c : std::wstring(L"きょうはさむい")) b.append(c);
    if (!wait() || e.text()!=L"今日は寒い") return 1;
    if (packet(e.text(),Output::dry)!=packet(L"今日は寒い",Output::dry)) return 2;
    e.step(Key::left);
    if (e.text()!=L"きょうはさむ" || !wait()) return 3;
    b.append(L'い');
    if (!wait() || e.text()!=L"今日は寒い") return 4;
    e.step(Key::up);
    e.step(Key::right);
    e.step(Key::down);
    e.step(Key::right);
    e.step(Key::down);
    if (e.text()==L"今日は寒い") return 5;
    e.step(Key::left);
    if (e.text()!=L"きょうはさむい") return 6;
    return 0;
}
