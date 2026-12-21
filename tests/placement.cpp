#include "placement.hpp"
#include <iostream>
using namespace osdey;
#define CHECK(x) do { if (!(x)) { std::cerr << #x << '\n'; return 1; } } while(false)
int main() {
    Placement p;
    CHECK(p.parse("head"));
    CHECK(std::abs(p.relative().m[2][3]+.9f)<.001f);
    CHECK(!p.parse("head,0,0,0,50,90"));
    CHECK(p.anchor == Anchor::head);
    CHECK(p.parse("wrist"));
    CHECK(p.relative().m[1][2] > .7f);
    CHECK(p.parse("controller"));
    CHECK(p.relative().m[1][2] == 0);
    CHECK(p.parse("controller,0,10,0,24,90,0,90,0"));
    CHECK(p.relative().m[0][2] > .99f && std::abs(p.relative().m[1][3]-.1f)<.001f);
    CHECK(p.parse("controller,0,10,0,24,90,30,0,0"));
    CHECK(std::abs(p.relative().m[1][2]-.5f)<.001f);
    CHECK(p.parse("controller,0,10,0,24,90,0,0,90"));
    CHECK(p.relative().m[1][0] > .99f);
    CHECK(!p.parse("controller,0,10,0,24,90,0,0,181"));
    CHECK(!p.parse("head,0,-20,-90,54,90,0,0,0"));
    CHECK(!p.parse("unknown"));
    CHECK(!p.parse("billboard,0,10,0,20,101"));
    CHECK(!p.parse("billboard,0,10,0,20"));
    CHECK(p.parse("billboard,0,12,0,27,90"));
    vr::HmdMatrix34_t head{{{1,0,0,0},{0,1,0,0},{0,0,1,0}}};
    auto hand = head;
    vr::HmdMatrix34_t out{};
    for (float side : {-.25f,.25f}) {
        hand.m[0][3] = side;
        hand.m[1][3] = -.12f;
        hand.m[2][3] = -.5f;
        CHECK(facing(p,head,hand,out));
        CHECK(std::abs(out.m[1][3])<.001f);
        CHECK(out.m[0][3] == side && out.m[0][2]*side < 0);
        CHECK(out.m[2][2] > .8f && out.m[0][0] > .8f);
        CHECK(std::abs(column(out,0).cross(column(out,1)).z-out.m[2][2]) < .001f);
    }
    hand = head;
    CHECK(facing(p,head,hand,out));
    p.y = 0;
    CHECK(!facing(p,head,hand,out));
    head.m[0][0]=0; head.m[2][0]=-1;
    head.m[0][2]=1; head.m[2][2]=0;
    hand.m[0][3]=-.5f;
    CHECK(facing(p,head,hand,out));
    CHECK(out.m[0][2] > .99f && out.m[2][0] < -.99f);
}
