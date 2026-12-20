#include "osc.hpp"
#include <windows.h>
#include <iostream>

int main(int argc, char** argv) {
    using namespace osdey;
    bool morse = false, live = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--morse") morse = true;
        else if (arg == "--osc") live = true;
        else return 2;
    }
    const auto cp = GetConsoleOutputCP();
    if (cp) SetConsoleOutputCP(CP_UTF8);
    Editor editor(morse);
    std::cout << (live ? "LIVE OSC" : "DRY RUN")
              << " | U D R L C (click), Q (quit)\n" << utf8(editor.label()) << '\n';
    const std::string keys = "UDRLC";
    char c;
    while (std::cin >> c && c != 'Q') {
        const auto index = keys.find(c);
        if (index == keys.npos) {
            std::cout << "Use uppercase U D R L C Q\n";
            continue;
        }
        const auto effect = editor.step(static_cast<Key>(index));
        std::cout << utf8(editor.label()) << " | " << utf8(editor.text())
                  << " | " << utf8(handle(effect, editor, live)) << '\n';
    }
    if (cp) SetConsoleOutputCP(cp);
}
