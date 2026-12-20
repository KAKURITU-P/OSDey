#pragma once
#include <optional>
#include <string>

namespace osdey {
enum class Key { up, down, right, left, click };
enum class Effect { none, send, unavailable };

class Detector {
    bool armed = false;
public:
    std::optional<Key> sample(float x, float y, bool pressed);
};

class Buffer {
    std::wstring text;
public:
    void append(wchar_t c) { text += c; }
    void erase() { if (!text.empty()) text.pop_back(); } // Current trees only emit BMP characters.
    const std::wstring& value() const { return text; }
};

class Editor {
    bool morse;
    bool english = false;
    Buffer buffer;
    int row = -1;
    int branch = -1;
    int cursor = 0;
    std::string code;
    bool operations() const;
    int count() const;
    void reset();
    Effect select();
public:
    explicit Editor(bool useMorse = false) : morse(useMorse) {}
    Effect step(Key key);
    std::wstring label() const;
    const std::wstring& text() const { return buffer.value(); }
};
}
