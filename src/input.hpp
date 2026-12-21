#pragma once
#include <optional>
#include <vector>
#include <chrono>
#include <string>

namespace osdey {
enum class Key { up, down, right, left, click };
enum class Effect { none, send, quick, unavailable };

class Detector {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr float neutralRadius = 0.30f;
    static constexpr float directionThreshold = 0.70f;
    static constexpr float dominanceMargin = 0.15f;
    static constexpr float repeatThreshold = 0.55f;
private:
    bool armed = false;
    std::optional<Key> held;
    Clock::time_point repeatAt{};
    bool repeated = false;
    std::optional<Key> detect(float x,float y,bool pressed);
public:
    bool isArmed() const { return armed; }
    std::optional<Key> sample(float x,float y,bool pressed,bool allowRepeat = false,
                              Clock::time_point now = Clock::now(),
                              std::chrono::milliseconds repeatInterval = std::chrono::milliseconds(300));
    bool repeatedStep() const { return repeated; }
};

class Buffer {
    struct Span {
        size_t offset;
        std::wstring kana, suffix;
        std::vector<std::wstring> options;
        size_t selected;
    };
    std::vector<Span> history;
    std::wstring fixed, reading, tail, text;
    std::vector<std::wstring> choices;
    size_t choice = 0;
    void changed();
    void refresh();
public:
    bool live = false;
    bool selecting = false;
    unsigned long long revision = 0;
    using Clock = std::chrono::steady_clock;
    Clock::time_point due = Clock::time_point::max();
    void append(wchar_t c);
    void insertLiteral(const std::wstring& s) {
        (reading.empty() ? fixed : tail) += s;
        refresh();
    }
    void erase();
    void commit();
    void freeze();
    bool choose();
    void accept(unsigned long long id, std::vector<std::wstring> values);
    const std::wstring& kana() const { return reading; }
    int size() const { return int(choices.size()); }
    int index() const { return int(choice); }
    void preview(int i) { choice = i; refresh(); }
    std::wstring option(int i) const { return choices.at(i); }
    void raw() { changed(); freeze(); }
    bool pending() const { return !reading.empty(); }
    const std::wstring& value() const { return text; }
};

struct Phrase { std::wstring text; bool immediate = false; };
class Editor {
    bool browsing = false;
    std::wstring outgoing;
    bool morse;
    bool english = false;
    Buffer buffer;
    int row = -1;
    int branch = -1;
    int cursor = 0;
    std::string code;
    std::vector<std::wstring> symbols{L"、",L"。",L"！",L"？",L"ー"};
    bool operations() const;
    bool symbolMenu() const;
    int count() const;
    void reset();
    std::wstring item(int index) const;
    Effect select();
public:
    std::vector<Phrase> phrases;
    bool openPhrases();
    bool setSymbols(std::vector<std::wstring> values);
    bool inPhrases() const { return browsing; }
    const Phrase* selectedPhrase() const { return browsing ? &phrases[cursor] : nullptr; }
    const std::wstring& payload(Effect effect) const {
        return effect == Effect::quick ? outgoing : text();
    }
    explicit Editor(bool useMorse = false, bool live = false) : morse(useMorse) { buffer.live = live; }
    void cancelNavigation() { reset(); }
    Buffer& composition() { return buffer; }
    bool choosing() const { return buffer.selecting; }
    bool canRepeatVertical() const;
    Effect step(Key key);
    std::wstring inputLanguage() const;
    std::wstring language() const;
    std::wstring label() const;
    std::wstring selected() const { return item(cursor); }
    std::wstring above() const;
    std::wstring below() const;
    void clearText() {
        const bool live = buffer.live;
        const auto id = buffer.revision;
        buffer = {};
        buffer.live = live;
        buffer.revision = id + 1;
        reset();
    }
    const std::wstring& text() const { return buffer.value(); }
};
}
