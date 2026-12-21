#include "osc.hpp"
#include "hold.hpp"
#include "override.hpp"
#include <winsock2.h>
#include "phrases.hpp"
#include <sstream>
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

void holdButton() {
    using namespace std::chrono;
    HoldButton button;
    auto sample = [&](int ms, bool down, float x = 0) {
        return button.sample(steady_clock::time_point{}+milliseconds(ms),x,0,down,seconds(1));
    };
    CHECK(sample(0,true) == Press::none);
    CHECK(sample(1500,true) == Press::none);
    CHECK(sample(1501,false) == Press::none);
    CHECK(sample(1600,true) == Press::none);
    CHECK(sample(2599,true) == Press::none);
    CHECK(button.progress(steady_clock::time_point{}+milliseconds(2599),seconds(1))==999);
    CHECK(sample(2600,true) == Press::hold);
    CHECK(button.progress(steady_clock::time_point{}+milliseconds(2600),seconds(1))==-1);
    CHECK(sample(4600,true) == Press::none);
    CHECK(sample(4700,false) == Press::none);
    CHECK(sample(4800,true) == Press::none);
    CHECK(sample(4900,false) == Press::tap);
    CHECK(sample(5000,true) == Press::none);
    CHECK(sample(5100,true,.6f) == Press::none);
    CHECK(sample(6500,false) == Press::none);
    CHECK(sample(6700,true) == Press::none);
    CHECK(sample(7700,false) == Press::hold);
}

void gestures() {
    using namespace std::chrono;
    HoldButton h;
    auto at=[&](int ms,bool pressed=false,float x=0,bool enabled=true){
        return h.gesture(steady_clock::time_point{}+milliseconds(ms),x,0,pressed,seconds(1),enabled);
    };
    CHECK(at(0)==Press::none && at(10,true)==Press::none && at(70)==Press::none);
    CHECK(at(369)==Press::none && at(370)==Press::tap);
    CHECK(at(500,true)==Press::none && at(550)==Press::none);
    CHECK(at(810,true)==Press::none && at(920)==Press::twice && at(930)==Press::none);
    CHECK(at(1000,true)==Press::none && at(1100)==Press::none);
    CHECK(at(1150,false,.8f)==Press::tap && at(1160)==Press::none);
    CHECK(at(1200,true)==Press::none && at(1300)==Press::none);
    CHECK(at(1400,true)==Press::none && at(2400,true)==Press::hold && at(2450)==Press::none);
    CHECK(at(2500,true,0,false)==Press::none && at(2590,false,0,false)==Press::tap);
    CHECK(at(3000,true)==Press::none && at(3100)==Press::none);
    h={};
    CHECK(at(3500)==Press::none);
}

void releaseAfterSend() {
    using namespace std::chrono;
    WaitForNeutral release;
    auto ready = [&](int ms,float x,bool pressed=false) {
        return release.ready(steady_clock::time_point{}+milliseconds(ms),x,0,pressed);
    };
    CHECK(!ready(0,1) && !ready(500,1));
    CHECK(!ready(510,0) && !ready(559,0));
    CHECK(!ready(560,1));
    CHECK(!ready(700,0,true) && !ready(710,0));
    CHECK(ready(760,0));
}

void characterRepeat() {
    using namespace std::chrono;
    Detector d;
    Editor e;
    auto sample = [&](int ms,float x,float y) {
        auto key = d.sample(x,y,false,e.canRepeatVertical(),steady_clock::time_point{}+milliseconds(ms));
        if (key) e.step(*key);
        return key;
    };
    CHECK(!sample(0,0,0) && sample(10,0,-1)==Key::down);
    CHECK(e.selected()==L"か行" && !d.repeatedStep());
    CHECK(!sample(359,0,-1) && sample(360,0,-1)==Key::down && d.repeatedStep());
    CHECK(!sample(500,0,-1) && e.selected()==L"さ行" && !d.repeatedStep());
    CHECK(!sample(510,0,0) && sample(520,1,0)==Key::right);
    CHECK(e.canRepeatVertical() && e.selected()==L"さ" && !sample(550,1,0));
    CHECK(!sample(560,0,0) && sample(570,0,-1)==Key::down);
    CHECK(!sample(919,0,-1) && sample(920,0,-1)==Key::down && d.repeatedStep());
    CHECK(e.selected()==L"す" && !sample(1219,0,-1));
    CHECK(sample(1220,0,-1)==Key::down && d.repeatedStep() && e.selected()==L"せ");
    CHECK(!sample(1240,0,0) && !sample(1250,0,0));
    CHECK(sample(1260,1,0)==Key::right && e.text()==L"せ");
    CHECK(!sample(1800,1,0) && e.canRepeatVertical());
    run(e,"UR");
    CHECK(!e.canRepeatVertical());
    e.phrases.push_back({L"うん",true});
    CHECK(e.openPhrases() && !e.canRepeatVertical());
    Editor alphabet;
    alphabet.step(Key::click);
    CHECK(alphabet.canRepeatVertical());
    Editor morse(true);
    morse.step(Key::click);
    CHECK(!morse.canRepeatVertical());
    Detector fast;
    auto configured = [&](int ms,float y) {
        return fast.sample(0,y,false,true,steady_clock::time_point{}+milliseconds(ms),milliseconds(150));
    };
    CHECK(!configured(0,0) && configured(10,1)==Key::up);
    CHECK(configured(360,1)==Key::up && !configured(509,1) && configured(510,1)==Key::up);
}

void directions() {
    Detector d;
    CHECK(!d.isArmed());
    CHECK(!d.sample(1,0,false));
    CHECK(!d.sample(0,0,false));
    CHECK(d.isArmed());
    CHECK(!d.sample(.69f,0,false));
    CHECK(!d.sample(.71f,.71f,false));
    CHECK(d.sample(.8f,.2f,false) == Key::right);
    CHECK(!d.isArmed());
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
    CHECK(e.above() == L"操作" && e.below() == L"か行");
    Editor preview(true);
    run(preview,"C");
    CHECK(preview.above() == L"短点" && preview.below() == L"長点");
    run(preview,"R");
    CHECK(preview.selected() == L"送信" && preview.above() == L"言語切替" && preview.below() == L"変換候補変更");
    CHECK(e.label() == root);
    run(e,"DRU");
    CHECK(e.above() == L"こ" && e.below() == L"か");
    CHECK(e.language() == L"JP");
    run(e,"RR");
    CHECK(e.text() == L"が" && e.label() == root);
    e = Editor();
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
    run(mix,"RRDRULURDDDRURUR");
    CHECK(mix.text() == L"あ " && mix.label() == L"EN   A–G");
    run(mix,"RRDRRDDRRUURURC");
    CHECK(mix.text() == L"あ AHNZ");
    CHECK(run(mix,"URDR") == Effect::unavailable);
    run(mix,"L");
    CHECK(mix.text() == L"あ AHN");
    CHECK(run(mix,"URR") == Effect::send);
    CHECK(handle(Effect::send,mix,Output::dry).find(L"DRY RUN") == 0);
    CHECK(mix.text() == L"あ AHN");
    Editor m(true);
    run(m,"CUDRUDLUUURDDDRUUUR");
    CHECK(m.text() == L"ASOS");
    CHECK(run(m,"DDDDR") == Effect::unavailable);
    CHECK(m.text() == L"ASOS");
    CHECK(run(m,"RR") == Effect::send);
    run(m,"RURRR");
    CHECK(m.text() == L"ASOSあ");
}

void editing() {
    Editor e(false,true);
    run(e,"LLRRRRDLRLL");
    CHECK(e.text() == L"あ");
    e.cancelNavigation();
    CHECK(e.text() == L"あ");
    Detector d;
    d.sample(0,0,false);
    CHECK(d.sample(-1,0,false) == Key::left);
    CHECK(!d.sample(-1,0,false));
    d.sample(0,0,false);
    CHECK(d.sample(-1,0,false) == Key::left);
    run(e,"L");
    CHECK(e.text().empty() && run(e,"URR") == Effect::none);
    auto& b = e.composition();
    for(wchar_t c : std::wstring(L"きょう")) b.append(c);
    CHECK(b.due > Buffer::Clock::now());
    auto old = b.revision;
    run(e,"L");
    b.accept(old,{L"今日"});
    CHECK(e.text() == L"きょ");
    b.append(L'う');
    b.accept(b.revision,{L"今日",L"京"});
    run(e,"URDRU");
    CHECK(e.text() == L"きょう" && e.above() == L"京");
    run(e,"DDR");
    CHECK(e.text() == L"京" && b.kana() == L"きょう");
    run(e,"URDRL");
    CHECK(e.text() == L"きょう");
    b.accept(b.revision,{L"今日"});
    run(e,"CRRCRR");
    CHECK(e.text() == L"今日Aあ");
    run(e,"LL");
    CHECK(e.text() == L"今日" && b.pending());
    run(e,"URDDR");
    CHECK(e.text() == L"今日" && !b.pending());
    run(e,"L");
    CHECK(e.text() == L"今");
    b.append(L'あ');
    old = b.revision;
    CHECK(run(e,"URR") == Effect::send);
    b.accept(old,{L"亜"});
    CHECK(e.text() == L"今あ");
    e.clearText();
    CHECK(e.text().empty() && b.live);
    Editor m(true);
    run(m,"CURUL");
    CHECK(m.text() == L"E");
    run(m,"L");
    CHECK(m.text().empty());
}

void shortcuts() {
    Editor e(false,true);
    std::istringstream data("I\tうん\r\nS\tおお！\r\n");
    e.phrases = readPhrases(data);
    CHECK(e.phrases.size()==2);
    std::istringstream invalid("X\tbad\n");
    CHECK(readPhrases(invalid).empty());
    run(e,"RR");
    CHECK(e.openPhrases() && e.inPhrases() && e.text()==L"あ");
    run(e,"LURUUR");
    CHECK(e.inPhrases() && e.selected()==L"→ 挿入 うん" && e.above()==L"→ 即送 おお！");
    run(e,"L");
    CHECK(!e.inPhrases() && e.text()==L"あ");
    run(e,"URUURR");
    CHECK(e.text()==L"あうん" && e.composition().kana()==L"あ");
    CHECK(run(e,"URUURUR")==Effect::quick);
    CHECK(e.payload(Effect::quick)==L"おお！" && e.text()==L"あうん");
    CHECK(handle(Effect::quick,e,Output::dry).find(L"DRY RUN")==0);
    CHECK(run(e,"URR")==Effect::send && e.payload(Effect::send)==L"あうん");
    Editor m(true);
    m.phrases=e.phrases;
    run(m,"CRUURR");
    CHECK(m.text()==L"うん");
    m.phrases.clear();
    CHECK(run(m,"RUUR")==Effect::unavailable);
}

void customSymbols() {
    Editor e;
    std::istringstream config("I\t★\r\nI\t！\r\nI\t😀\r\n");
    auto symbols = readSymbols(config);
    CHECK(symbols && e.setSymbols(std::move(*symbols)));
    CHECK(run(e,"DDDDDDR")==Effect::none);
    CHECK(e.selected()==L"★" && e.above()==L"😀" && e.below()==L"！");
    CHECK(run(e,"UR")==Effect::none && e.text()==L"😀");
    CHECK(run(e,"L")==Effect::none && e.text().empty());
    CHECK(!e.setSymbols({L"二文字"}));
    CHECK(e.setSymbols({}));
    CHECK(run(e,"DDDDDDR")==Effect::unavailable);
    CHECK(e.selected()==L"あ行");
    std::istringstream invalid("S\t★\r\n");
    CHECK(!readSymbols(invalid));
}

void loopback() {
    auto packet = [](const std::wstring& s) { return osdey::packet(s,Output::post); };
    CHECK(packet(L"").empty());
    CHECK(packet(std::wstring(145,L'あ')).empty());
    CHECK(!packet(std::wstring(144,L'あ')).empty());
    CHECK(packet(std::wstring(9,L'\n')).empty());
    CHECK(packet(std::wstring(L"A\0B",3)).empty());
    const auto bytes = packet(L"あA");
    const std::string expected("/chatbox/input\0\0,sTF\0\0\0\0\xe3\x81\x82" "A\0\0\0\0",32);
    CHECK(bytes == expected);
    const auto draft = osdey::packet(L"あがA", Output::draft);
    const std::string draftExpected("/chatbox/input\0\0,sFF\0\0\0\0\xe3\x81\x82\xe3\x81\x8c" "A\0",32);
    CHECK(draft == draftExpected);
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
    CHECK(transmit(draft,ntohs(a.sin_port)));
    n = recv(s,buf,sizeof(buf),0);
    CHECK(n == 32 && std::string(buf,n) == draftExpected);
    const auto start=std::chrono::steady_clock::time_point{};
    auto checkTyping=[&](bool on){
        int count=recv(s,buf,sizeof(buf),0);
        CHECK(count==20 && std::string(buf,20)==std::string(on ? "/chatbox/typing\0,T\0\0" : "/chatbox/typing\0,F\0\0",20));
    };
    auto quiet=[&]{
        u_long pending=0;
        CHECK(ioctlsocket(s,FIONREAD,&pending)==0 && !pending);
    };
    {
        Typing t(ntohs(a.sin_port));
        t.update(start,false,true);
        quiet();
        t.update(start,true,true);
        checkTyping(true);
        t.update(start+std::chrono::seconds(3),true,true);
        t.update(start+std::chrono::seconds(6),true,false);
        quiet();
        t.update(start+std::chrono::seconds(8),true,false);
        checkTyping(false);
        t.update(start+std::chrono::seconds(9),true,true);
        checkTyping(true);
        t.update(start+std::chrono::seconds(10),false,false);
        checkTyping(false);
        t.update(start+std::chrono::seconds(11),true,false);
        quiet();
        t.update(start+std::chrono::seconds(12),true,true);
        checkTyping(true);
    }
    checkTyping(false);
    closesocket(s);
    WSACleanup();
}

int main() {
    try {
        overrides();
        holdButton();
        gestures();
        releaseAfterSend();
        characterRepeat();
        directions();
        trees();
        editing();
        shortcuts();
        customSymbols();
        loopback();
        std::cout << "PASS: detector, trees, editing, OSC bytes and UDP loopback\n";
    } catch (const std::exception& e) {
        std::cerr << "FAILED: " << e.what() << '\n';
        return 1;
    }
}
