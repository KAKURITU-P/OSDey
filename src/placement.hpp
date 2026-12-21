#pragma once
#include <openvr.h>
#include <cmath>
#include <sstream>
#include <string>

namespace osdey {
enum class Anchor { billboard, controller, wrist, head };

// Offsets are in cm. +Z points toward the user for head and billboard.
struct Placement {
    Anchor anchor = Anchor::billboard;
    int x = 0, y = 12, z = 0, width = 27, alpha = 90;
    int pitch = 0, yaw = 0, roll = 0;

    bool parse(std::string value) {
        for (auto& c : value) if (c == ',') c = ' ';
        std::istringstream stream(value);
        std::string name;
        Placement next;
        if (!(stream >> name)) return false;
        if (name == "head") next = {Anchor::head,0,-20,-90,54,90};
        else if (name == "controller") next = {Anchor::controller,0,10,0,24,90};
        else if (name == "wrist") next = {Anchor::wrist,0,5,12,19,90};
        else if (name != "billboard") return false;
        stream >> std::ws;
        if (!stream.eof()) {
            if (!(stream >> next.x >> next.y >> next.z >> next.width >> next.alpha)) return false;
            stream >> std::ws;
            if (!stream.eof()) {
                if ((next.anchor != Anchor::controller && next.anchor != Anchor::wrist) ||
                    !(stream >> next.pitch >> next.yaw >> next.roll)) return false;
                stream >> std::ws;
                if (!stream.eof()) return false;
            }
        }
        if (next.x < -50 || next.x > 50 || next.y < -50 || next.y > 50 ||
            next.z < -150 || next.z > (next.anchor == Anchor::head ? -20 : 50) ||
            next.width < 10 || next.width > 80 || next.alpha < 10 || next.alpha > 100 ||
            next.pitch < -180 || next.pitch > 180 || next.yaw < -180 || next.yaw > 180 ||
            next.roll < -180 || next.roll > 180)
            return false;
        *this = next;
        return true;
    }
    vr::HmdMatrix34_t relative() const {
        // Keep the original wrist angle and apply rotations in controller coordinates.
        constexpr float radians = 0.01745329252f;
        const float pitchAngle = pitch*radians + (anchor == Anchor::wrist ? 0.87f : 0.f);
        const float cp = std::cos(pitchAngle), sp = std::sin(pitchAngle);
        const float cy = std::cos(yaw*radians), sy = std::sin(yaw*radians);
        const float cr = std::cos(roll*radians), sr = std::sin(roll*radians);
        return {{{cy*cr-sy*sp*sr,-cy*sr-sy*sp*cr,sy*cp,x*.01f},
                 {cp*sr,cp*cr,sp,y*.01f},
                 {-sy*cr-cy*sp*sr,sy*sr-cy*sp*cr,cy*cp,z*.01f}}};
    }
};

struct Vec {
    float x,y,z;
    Vec operator+(Vec v) const { return {x+v.x,y+v.y,z+v.z}; }
    Vec operator-(Vec v) const { return {x-v.x,y-v.y,z-v.z}; }
    Vec operator*(float k) const { return {x*k,y*k,z*k}; }
    Vec cross(Vec v) const { return {y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x}; }
    bool normalize(float minLength = 0.0001f) {
        const float n = std::sqrt(x*x+y*y+z*z);
        if (!std::isfinite(n) || n < minLength) return false;
        *this = *this * (1.f/n);
        return true;
    }
};
inline Vec column(const vr::HmdMatrix34_t& m, int i) {
    return {m.m[0][i],m.m[1][i],m.m[2][i]};
}
inline bool facing(const Placement& p, const vr::HmdMatrix34_t& head,
                   const vr::HmdMatrix34_t& hand, vr::HmdMatrix34_t& out) {
    const Vec origin = column(hand,3) + column(head,0)*(p.x*.01f)
        + column(head,1)*(p.y*.01f) + column(head,2)*(p.z*.01f);
    Vec normal = column(head,3)-origin;
    if (!normal.normalize(.10f)) return false;
    Vec right = column(head,1).cross(normal);
    if (!right.normalize(.02f)) {
        right = column(head,0);
        Vec up = normal.cross(right);
        if (!up.normalize()) return false;
        right = up.cross(normal);
    }
    const Vec up = normal.cross(right);
    out = {{{right.x,up.x,normal.x,origin.x},
            {right.y,up.y,normal.y,origin.y},
            {right.z,up.z,normal.z,origin.z}}};
    return true;
}
}
