#include "input.hpp"
#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

namespace osdey {
using std::wstring;
using std::vector;
namespace {
struct Branch { wstring name, letters; };
struct Row { wstring name, letters; vector<Branch> extra; };
const vector<Row> kana = {
    {L"あ行", L"あいうえお", {{L"小文字", L"ぁぃぅぇぉ"}}},
    {L"か行", L"かきくけこ", {{L"濁音", L"がぎぐげご"}}},
    {L"さ行", L"さしすせそ", {{L"濁音", L"ざじずぜぞ"}}},
    {L"た行", L"たちつてと", {{L"濁音", L"だぢづでど"}}},
    {L"な行", L"なにぬねの", {}},
    {L"は行", L"はひふへほ", {{L"濁音", L"ばびぶべぼ"}, {L"半濁音", L"ぱぴぷぺぽ"}}},
    {L"記号", L"", {}},
    {L"ま行", L"まみむめも", {}},
    {L"や行", L"やゆよ", {{L"小文字", L"ゃゅょ"}}},
    {L"ら行", L"らりるれろ", {}},
    {L"わ行", L"わをんっ", {}}
};
const vector<Row> latin = {
    {L"A–G", L"ABCDEFG", {}}, {L"H–M", L"HIJKLM", {}},
    {L"N–S", L"NOPQRS", {}}, {L"T–Z", L"TUVWXYZ", {}}
};
const vector<wstring> commands = {L"送信", L"変換候補変更", L"変換確定", L"空白",
                                   L"定型文", L"言語切替"};
constexpr std::string_view codes[] = {
    ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---",
    "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-",
    "..-", "...-", ".--", "-..-", "-.--", "--.."
};
wchar_t decode(const std::string& code) {
    for (int i = 0; i < 26; ++i) if (codes[i] == code) return wchar_t(L'A' + i);
    return 0;
}
}

std::optional<Key> Detector::sample(float x,float y,bool pressed,bool allowRepeat,Clock::time_point now,
                                    std::chrono::milliseconds repeatInterval) {
    repeated = false;
    const auto key = detect(x,y,pressed);
    if (!allowRepeat || key) {
        held.reset();
        if (allowRepeat && (key == Key::up || key == Key::down)) {
            held = key;
            repeatAt = now + std::chrono::milliseconds(350);
        }
        return key;
    }
    if (!held) return {};
    const float along = *held == Key::up ? y : -y;
    if (pressed || !std::isfinite(x) || !std::isfinite(y) || along < repeatThreshold || along-std::abs(x) < dominanceMargin) {
        held.reset();
        return {};
    }
    if (now < repeatAt) return {};
    repeatAt = now + repeatInterval;
    repeated = true;
    return held;
}

std::optional<Key> Detector::detect(float x,float y,bool pressed) {
    const float ax = std::abs(x), ay = std::abs(y);
    if (!std::isfinite(ax) || !std::isfinite(ay)) {
        armed = false;
        return {};
    }
    const bool neutral = std::hypot(x,y) <= neutralRadius;
    if (pressed) {
        const bool accept = armed && neutral;
        armed = false;
        if (accept) return Key::click;
    } else if (neutral) {
        armed = true;
    } else if (armed && std::max(ax,ay) >= directionThreshold) {
        if (std::abs(ax-ay) < dominanceMargin) return {};
        armed = false;
        if (ax > ay) return x > 0 ? Key::right : Key::left;
        return y > 0 ? Key::up : Key::down;
    }
    return {};
}

void Buffer::refresh() {
    text = fixed + (choices.empty() ? reading : choices[choice]) + tail;
}

void Buffer::freeze() {
    ++revision;
    due = Clock::time_point::max();
}

void Buffer::changed() {
    freeze();
    choices.clear();
    choice = 0;
    selecting = false;
    if (live && reading.size() >= 3 && reading.size() <= 144)
        due = Clock::now() + std::chrono::milliseconds(250);
    refresh();
}

void Buffer::append(wchar_t c) {
    if (live && ((c >= L'ぁ' && c <= L'ん') || c == L'ー')) {
        // Keep earlier readings editable across Latin text and punctuation.
        if (!tail.empty()) {
            history.push_back({fixed.size(),reading,tail,choices,choice});
            fixed = text;
            reading.clear();
            tail.clear();
        }
        reading += c;
        changed();
    } else {
        if (reading.empty()) fixed += c;
        else tail += c;
        refresh();
    }
}

void Buffer::erase() {
    if (!tail.empty()) {
        auto last = tail.back();
        tail.pop_back();
        if (last >= 0xdc00 && last <= 0xdfff && !tail.empty() &&
            tail.back() >= 0xd800 && tail.back() <= 0xdbff) tail.pop_back();
    }
    else if (!reading.empty()) {
        reading.pop_back();
        if (reading.empty() && !history.empty()) {
            auto previous = std::move(history.back());
            history.pop_back();
            fixed.resize(previous.offset);
            reading = std::move(previous.kana);
            tail = std::move(previous.suffix);
            choices = std::move(previous.options);
            choice = previous.selected;
            freeze();
            refresh();
            return;
        }
        changed();
        return;
    } else if (!fixed.empty()) {
        const auto last = fixed.back();
        fixed.pop_back();
        if (last >= 0xdc00 && last <= 0xdfff && !fixed.empty() &&
            fixed.back() >= 0xd800 && fixed.back() <= 0xdbff) fixed.pop_back();
    }
    refresh();
}

void Buffer::commit() {
    history.clear();
    fixed = text;
    reading.clear();
    tail.clear();
    changed();
}

bool Buffer::choose() {
    if (!live || reading.empty() || reading.size() > 144) return false;
    if (choices.empty()) {
        choices.push_back(reading);
        due = Clock::now();
    }
    selecting = true;
    return true;
}

void Buffer::accept(unsigned long long id, vector<wstring> values) {
    if (id != revision || reading.empty() || values.empty()) return;
    if (std::find(values.begin(),values.end(),reading) == values.end()) values.push_back(reading);
    choices = std::move(values);
    choice = 0;
    refresh();
}

void Editor::reset() {
    browsing = false;
    buffer.selecting = false;
    row = branch = -1;
    cursor = 0;
    code.clear();
}

bool Editor::operations() const {
    return row == int((english ? latin : kana).size());
}

bool Editor::symbolMenu() const {
    constexpr int symbolRow = 6;
    return !english && row == symbolRow;
}

bool Editor::setSymbols(vector<wstring> values) {
    if (values.size()>32) return false;
    for (const auto& symbol : values) {
        if (symbol.size()==2 && symbol[0]>=0xd800 && symbol[0]<=0xdbff &&
            symbol[1]>=0xdc00 && symbol[1]<=0xdfff) continue;
        if (symbol.size()!=1) return false;
        const auto c = symbol.front();
        if (c<=32 || (c>=127 && c<=159) || (c>=0xd800 && c<=0xdfff)) return false;
    }
    symbols = std::move(values);
    return true;
}

bool Editor::canRepeatVertical() const {
    if (browsing || choosing() || operations() || (english && morse)) return false;
    return !symbolMenu();
}

int Editor::count() const {
    if (browsing) return int(phrases.size());
    if (choosing()) return buffer.size();
    const auto& rows = english ? latin : kana;
    if (row < 0) return int(rows.size()) + 1;
    if (operations()) return int(commands.size());
    if (symbolMenu()) return int(symbols.size());
    const Row& r = rows[row];
    return branch < 0 ? int(r.letters.size() + r.extra.size())
                      : int(r.extra[branch].letters.size());
}

wstring Editor::language() const {
    if (browsing) return L"定型文";
    if (choosing()) return L"候補";
    return inputLanguage();
}

wstring Editor::inputLanguage() const {
    return !english ? L"JP" : morse ? L"Morse" : L"EN";
}

wstring Editor::label() const {
    return language() + L"   " + item(cursor);
}

wstring Editor::above() const {
    if (!choosing() && english && morse && !operations()) return L"短点";
    const int n = count();
    return item((cursor+n-1)%n);
}

wstring Editor::below() const {
    if (!choosing() && english && morse && !operations()) return L"長点";
    return item((cursor+1)%count());
}

wstring Editor::item(int index) const {
    const auto& rows = english ? latin : kana;
    if (browsing) return (phrases[index].immediate ? L"→ 即送 " : L"→ 挿入 ") + phrases[index].text;
    if (choosing()) return buffer.option(index);
    if (operations()) return commands[index];
    if (symbolMenu()) return symbols[index];
    if (english && morse) {
        if (code.empty()) return L"Root";
        wchar_t c = decode(code);
        return wstring(code.begin(), code.end()) + L"  " + (c ? c : L'?');
    }
    if (row < 0) return (index == int(rows.size()) ? L"操作" : rows[index].name);
    const Row& r = rows[row];
    if (branch >= 0) return wstring(1,r.extra[branch].letters[index]);
    if (index < int(r.letters.size())) return wstring(1,r.letters[index]);
    return r.extra[index - r.letters.size()].name;
}

bool Editor::openPhrases() {
    if (phrases.empty()) return false;
    reset();
    row = int((english ? latin : kana).size());
    browsing = true;
    return true;
}

Effect Editor::select() {
    Effect result = Effect::none;
    if (row < 0) {
        row = cursor;
        if (symbolMenu() && symbols.empty()) {
            reset();
            return Effect::unavailable;
        }
        cursor = 0;
        return result;
    }
    if (browsing) {
        const auto& phrase = phrases[cursor];
        if (phrase.immediate) {
            outgoing = phrase.text;
            result = Effect::quick;
        } else buffer.insertLiteral(phrase.text);
    } else if (operations()) {
        switch (cursor) {
        case 0:
            if (!text().empty()) {
                buffer.freeze();
                result = Effect::send;
            }
            break;
        case 1:
            if (buffer.choose()) {
                cursor = buffer.index();
                return result;
            }
            result = Effect::unavailable;
            break;
        case 2:
            if (buffer.pending()) buffer.commit();
            else result = Effect::unavailable;
            break;
        case 3: buffer.append(L' '); break;
        case 4:
            if (openPhrases()) return result;
            result = Effect::unavailable;
            break;
        case 5: english = !english; break;
        default: result = Effect::unavailable;
        }
    } else if (symbolMenu()) {
        const auto& symbol = symbols[cursor];
        if (symbol==L"ー") buffer.append(L'ー');
        else buffer.insertLiteral(symbol);
    } else {
        const Row& r = (english ? latin : kana)[row];
        if (branch >= 0) buffer.append(r.extra[branch].letters[cursor]);
        else if (cursor < int(r.letters.size())) buffer.append(r.letters[cursor]);
        else {
            branch = cursor - int(r.letters.size());
            cursor = 0;
            return result;
        }
    }
    reset();
    return result;
}

Effect Editor::step(Key key) {
    outgoing.clear();
    if (choosing() && key != Key::click) {
        if (key == Key::left) { buffer.raw(); reset(); }
        else if (key == Key::right) { buffer.freeze(); reset(); }
        else {
            cursor = (cursor + count() + (key == Key::up ? -1 : 1)) % count();
            buffer.preview(cursor);
        }
    } else if (key == Key::click || key == Key::left) {
        if (key == Key::left && row < 0 && cursor == 0 && code.empty()) buffer.erase();
        if (key == Key::click) english = !english;
        reset();
    } else if (english && morse && !operations()) {
        if (key == Key::right) {
            if (code.empty()) row = int(latin.size());
            else {
                const auto c = decode(code);
                reset();
                if (!c) return Effect::unavailable;
                buffer.append(c);
            }
        } else {
            if (code.size() == 4) {
                reset();
                return Effect::unavailable;
            }
            code += key == Key::up ? '.' : '-';
        }
    } else if (key == Key::right) return select();
    else {
        const int n = count();
        cursor = (cursor + n + (key == Key::up ? -1 : 1)) % n;
    }
    return Effect::none;
}
}
