#include "osc.hpp"
#include <winsock2.h>
#include <windows.h>
#include <algorithm>

namespace osdey {
std::string utf8(const std::wstring& input) {
    auto convert = [&](char* buf, int capacity) {
        return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, input.data(),
                                   int(input.size()), buf, capacity, nullptr, nullptr);
    };
    const int n = convert(nullptr, 0);
    if (!n) return {};
    std::string out(n, '\0');
    if (convert(out.data(), n) != n) return {};
    return out;
}

std::string packet(const std::wstring& text, Output mode) {
    if (text.empty() || text.size() > 144 || text.find(L'\0') != text.npos ||
        std::count(text.begin(), text.end(), L'\n') >= 9) return {};
    const auto body = utf8(text);
    if (body.empty()) return {};
    std::string bytes;
    auto add = [&](const std::string& s) {
        bytes += s;
        bytes.append(4 - bytes.size() % 4, '\0');
    };
    add("/chatbox/input");
    add(mode == Output::post ? ",sTF" : ",sFF"); // True only for explicit posting.
    add(body);
    return bytes;
}

bool transmit(const std::string& bytes, unsigned short port) {
    if (bytes.empty()) return false;
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2,2), &data)) return false;
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    bool ok = false;
    if (sock != INVALID_SOCKET) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(port);
        ok = sendto(sock, bytes.data(), int(bytes.size()), 0,
                    reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == int(bytes.size());
        closesocket(sock);
    }
    WSACleanup();
    return ok;
}

std::string typingPacket(bool on) {
    std::string data("/chatbox/typing\0",16);
    data.append(on ? ",T\0\0" : ",F\0\0",4);
    return data;
}

void Typing::update(Clock::time_point now, bool eligible, bool activity) {
    if (eligible && activity) until = now + std::chrono::seconds(5);
    const bool target = eligible && (active || activity) && now < until;
    if (target == active) return;
    const bool sent = transmit(typingPacket(target),port);
    active = target && sent;
}

std::wstring handle(Effect effect, const Editor& editor, Output mode, bool* accepted) {
    if (accepted) *accepted = false;
    if (effect == Effect::unavailable) return L"未対応 / 無効な符号";
    if (effect != Effect::send && effect != Effect::quick) return {};
    const auto data = packet(editor.payload(effect), mode);
    if (data.empty()) return L"送信不可（長さ・行数・文字）";
    if (mode == Output::dry) return L"DRY RUN  " + std::to_wstring(data.size()) + L" bytes";
    if (!transmit(data, 9000)) return L"UDP送出失敗";
    if (accepted) *accepted = true;
    return mode == Output::draft ? L"下書き送出（到達未確認）" : L"投稿送出（到達未確認）";
}
}
