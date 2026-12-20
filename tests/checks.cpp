#include "osc.hpp"
#include "override.hpp"
#include <winsock2.h>
#include <iostream>
#include <stdexcept>
using namespace osdey;

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(#expr); } while (false)

Effect run(Editor& e, const std::string& path) {
    Effect last = Effect::none;
    for (char c : path) {
        CHECK(last == Effect::none);
        auto i = std::string("UDRLC").find(c);
        CHECK(i != std::string::npos);
        last = e.step(static_cast<Key>(i));
    }
    return last;
}

void overrides() {
    using namespace std::chrono;
    OverrideTrial trial;
    const auto t = steady_clock::time_point{} + seconds(1);
    CHECK(!trial.update(t,true,false));
    CHECK(!trial.update(t,false,true));
    CHECK(trial.update(t,true,true));
    CHECK(trial.update(t+seconds(9),false,true));
    CHECK(!trial.update(t+seconds(10),false,true));
    CHECK(trial.update(t+seconds(11),true,true));
    CHECK(!trial.update(t+seconds(12),true,true));
    CHECK(trial.update(t+seconds(13),true,true));
    CHECK(!trial.update(t+seconds(14),false,false));
    CHECK(!trial.update(t+seconds(15),false,true));
    CHECK(trial.update(t+seconds(16),true,true));
    trial.cancel();
    CHECK(!trial.update(t+seconds(17),false,true));
}

void directions() {
    Detector d;
    CHECK(!d.sample(1,0,false));
    CHECK(!d.sample(0,0,false));
    CHECK(!d.sample(.69f,0,false));
    CHECK(!d.sample(.71f,.71f,false));
    CHECK(d.sample(.8f,.2f,false) == Key::right);
    CHECK(!d.sample(.5f,0,false));
    CHECK(!d.sample(-1,0,false));
    CHECK(!d.sample(0,0,true));
    CHECK(!d.sample(.2f,0,false));
    CHECK(d.sample(0,.1f,true) == Key::click);
    CHECK(!d.sample(0,0,true));
    CHECK(!d.sample(0,1,false));
    CHECK(!d.sample(0,0,false));
    CHECK(!d.sample(0,-1,true));
    CHECK(!d.sample(0,0,false));
    CHECK(d.sample(0,-1,false) == Key::down);
}

void trees() {
    Editor e;
    const auto root = e.label();
    const std::wstring rows[] = {L"あいうえお", L"かきくけこ", L"さしすせそ", L"たちつてと",
        L"なにぬねの", L"はひふへほ", L"、。！？ー", L"まみむめも", L"やゆよ", L"らりるれろ", L"わをんっ"};
    auto verify = [&](std::string prefix, const std::wstring& letters) {
        for (size_t i = 0; i < letters.size(); ++i) {
            const auto next = e.text() + letters[i];
            CHECK(run(e, prefix + std::string(i,'D') + "R") == Effect::none);
            CHECK(e.text() == next && e.label() == root);
        }
    };
    for (size_t i = 0; i < std::size(rows); ++i) verify(std::string(i,'D') + "R", rows[i]);
    verify("RUR", L"ぁぃぅぇぉ");
    verify("DRUR", L"がぎぐげご");
    verify("DDRUR", L"ざじずぜぞ");
    verify("DDDRUR", L"だぢづでど");
    verify("DDDDDRUUR", L"ばびぶべぼ");
    verify("DDDDDRUR", L"ぱぴぷぺぽ");
    verify("UUUURUR", L"ゃゅょ");
    Editor alphabet;
    run(alphabet,"C");
    for (int i=0; i<26; ++i) {
        int group = (i>=7) + (i>=13) + (i>=19);
        int starts[] = {0,7,13,19};
        run(alphabet,std::string(group,'D') + "R" + std::string(i-starts[group],'D') + "R");
    }
    CHECK(alphabet.text() == L"ABCDEFGHIJKLMNOPQRSTUVWXYZ");
    Editor mix;
    run(mix,"RRLDRULURDDDRURUUR");
    CHECK(mix.text() == L"あ " && mix.label() == L"EN   A–G");
    run(mix,"RRDRRDDRRUURURC");
    CHECK(mix.text() == L"あ AHNZ");
    CHECK(run(mix,"URDR") == Effect::unavailable);
    run(mix,"URR");
    CHECK(mix.text() == L"あ AHN");
    CHECK(run(mix,"URUR") == Effect::send);
    CHECK(handle(Effect::send,mix,false).find(L"DRY RUN") == 0);
    CHECK(mix.text() == L"あ AHN");
    Editor m(true);
    run(m,"CUDRUDLUUURDDDRUUUR");
    CHECK(m.text() == L"ASOS");
    CHECK(run(m,"DDDDR") == Effect::unavailable);
    CHECK(m.text() == L"ASOS");
    CHECK(run(m,"RUR") == Effect::send);
    run(m,"RUURRR");
    CHECK(m.text() == L"ASOSあ");
}

void loopback() {
    CHECK(packet(L"").empty());
    CHECK(packet(std::wstring(145,L'あ')).empty());
    CHECK(!packet(std::wstring(144,L'あ')).empty());
    CHECK(packet(std::wstring(9,L'\n')).empty());
    CHECK(packet(std::wstring(L"A\0B",3)).empty());
    const auto bytes = packet(L"あA");
    const std::string expected("/chatbox/input\0\0,sTF\0\0\0\0\xe3\x81\x82" "A\0\0\0\0",32);
    CHECK(bytes == expected);
    WSADATA data{};
    CHECK(WSAStartup(MAKEWORD(2,2), &data) == 0);
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    CHECK(s != INVALID_SOCKET);
    DWORD timeout = 2000;
    CHECK(setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<char*>(&timeout),sizeof(timeout)) == 0);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int len = sizeof(a);
    CHECK(bind(s,reinterpret_cast<sockaddr*>(&a),len) == 0);
    CHECK(getsockname(s,reinterpret_cast<sockaddr*>(&a),&len) == 0);
    CHECK(transmit(bytes, ntohs(a.sin_port)));
    char buf[64];
    int n = recv(s,buf,sizeof(buf),0);
    CHECK(n == 32 && std::string(buf,n) == expected);
    closesocket(s);
    WSACleanup();
}

int main() {
    try {
        overrides();
        directions();
        trees();
        loopback();
        std::cout << "PASS: detector, trees, editing, OSC bytes and UDP loopback\n";
    } catch (const std::exception& e) {
        std::cerr << "FAILED: " << e.what() << '\n';
        return 1;
    }
}
