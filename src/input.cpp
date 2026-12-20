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
    {L"記号", L"、。！？ー", {}},
    {L"ま行", L"まみむめも", {}},
    {L"や行", L"やゆよ", {{L"小文字", L"ゃゅょ"}}},
    {L"ら行", L"らりるれろ", {}},
    {L"わ行", L"わをんっ", {}}
};
const vector<Row> latin = {
    {L"A–G", L"ABCDEFG", {}}, {L"H–M", L"HIJKLM", {}},
    {L"N–S", L"NOPQRS", {}}, {L"T–Z", L"TUVWXYZ", {}}
};
const vector<wstring> commands = {L"削除", L"変換確定", L"変換候補変更", L"空白",
                                   L"定型文", L"言語切替", L"送信"};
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

std::optional<Key> Detector::sample(float x, float y, bool pressed) {
    const float ax = std::abs(x), ay = std::abs(y);
    if (!std::isfinite(ax) || !std::isfinite(ay)) {
        armed = false;
        return {};
    }
    const bool neutral = std::hypot(x,y) <= 0.30f;
    if (pressed) {
        const bool accept = armed && neutral;
        armed = false;
        if (accept) return Key::click;
    } else if (neutral) {
        armed = true;
    } else if (armed && std::max(ax,ay) >= 0.70f) {
        if (std::abs(ax-ay) < 0.15f) return {};
        armed = false;
        if (ax > ay) return x > 0 ? Key::right : Key::left;
        return y > 0 ? Key::up : Key::down;
    }
    return {};
}

void Editor::reset() {
    row = branch = -1;
    cursor = 0;
    code.clear();
}

bool Editor::operations() const {
    return row == int((english ? latin : kana).size());
}

int Editor::count() const {
    const auto& rows = english ? latin : kana;
    if (row < 0) return int(rows.size()) + 1;
    if (operations()) return int(commands.size());
    const Row& r = rows[row];
    return branch < 0 ? int(r.letters.size() + r.extra.size())
                      : int(r.extra[branch].letters.size());
}

wstring Editor::label() const {
    const auto& rows = english ? latin : kana;
    wstring prefix = !english ? L"JP   " : morse ? L"Morse   " : L"EN   ";
    if (operations()) return prefix + commands[cursor];
    if (english && morse) {
        if (code.empty()) return prefix + L"Root";
        wchar_t c = decode(code);
        return prefix + wstring(code.begin(), code.end()) + L"  " + (c ? c : L'?');
    }
    if (row < 0) return prefix + (cursor == int(rows.size()) ? L"操作" : rows[cursor].name);
    const Row& r = rows[row];
    if (branch >= 0) return prefix + r.extra[branch].letters[cursor];
    if (cursor < int(r.letters.size())) return prefix + r.letters[cursor];
    return prefix + r.extra[cursor - r.letters.size()].name;
}

Effect Editor::select() {
    Effect result = Effect::none;
    if (row < 0) {
        row = cursor;
        cursor = 0;
        return result;
    }
    if (operations()) {
        switch (cursor) {
        case 0: buffer.erase(); break;
        case 3: buffer.append(L' '); break;
        case 5: english = !english; break;
        case 6: if (!text().empty()) result = Effect::send; break;
        default: result = Effect::unavailable;
        }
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
    if (key == Key::click || key == Key::left) {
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
