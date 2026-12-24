#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

// Engine-free rules of a Skyrim cart tethered to its horse (SkyrimCart.cpp), for PrisonerCarriage01.nif, the only model
// Skyrim tethers. Game units; the reference's origin is on the ground under the front axle, +Y forward. Headings are
// clockwise from north.
namespace fusionpapyrus::skyrim::cart {
struct Vec
{
    float x{}, y{}, z{};
};

constexpr float kWheelbase = 214.85F;  // WheelBackLeft's y
// From the front axle to the horse between the shafts, as MQ101's markers place the two (0CCB5B's set aside).
constexpr float kHitch = 242.0F;
constexpr float kHitchSpeed = 120.0F;  // how fast a horse that starts nearer or farther is taken up, per second
constexpr float kReach = 1500.0F;      // a horse farther than this was moved without its cart, or the reverse
constexpr float kMostSteer = 1.2F;

inline Vec Forward(float a_heading) { return { std::sin(a_heading), std::cos(a_heading), 0.0F }; }

// A point of the cart's own frame, in the world.
inline Vec ToWorld(Vec a_origin, float a_heading, float a_pitch, Vec a_local)
{
    const Vec ahead = Forward(a_heading);
    const float along = a_local.y * std::cos(a_pitch) - a_local.z * std::sin(a_pitch);
    return { a_origin.x + ahead.y * a_local.x + ahead.x * along, a_origin.y - ahead.x * a_local.x + ahead.y * along,
        a_origin.z + a_local.y * std::sin(a_pitch) + a_local.z * std::cos(a_pitch) };
}

struct Pulled
{
    Vec front;       // the front axle; z is the caller's
    Vec rear;
    float heading{};
    float steer{};   // the front bar's turn from the cart's nose, clockwise
    float travel{};  // how far the front wheels rolled, negative backwards
};

// One frame of a four-wheeled cart on a drawbar: the front axle is drawn along the bar, the rear axle follows it
// without slipping sideways. `a_hitch` is the bar's present length (0: take it up where the horse stands).
inline std::optional<Pulled> Pull(Vec a_front, float a_heading, Vec a_horse, float& a_hitch, float a_delta)
{
    const float x = a_horse.x - a_front.x, y = a_horse.y - a_front.y, distance = std::hypot(x, y);
    if (distance < 1.0F || distance > kReach) {
        a_hitch = 0.0F;
        return std::nullopt;
    }
    constexpr float kMoved = 200.0F;  // no horse runs this far in a frame: it or the cart was placed anew
    if (a_hitch <= 0.0F || std::abs(distance - a_hitch) > kMoved) a_hitch = distance;
    const float step = kHitchSpeed * a_delta;
    a_hitch += std::clamp(kHitch - a_hitch, -step, step);

    const Vec ahead = Forward(a_heading);
    const Vec rear{ a_front.x - ahead.x * kWheelbase, a_front.y - ahead.y * kWheelbase };
    Pulled out;
    out.travel = distance - a_hitch;
    out.front = { a_front.x + x / distance * out.travel, a_front.y + y / distance * out.travel };
    out.heading = std::atan2(out.front.x - rear.x, out.front.y - rear.y);
    const Vec turned = Forward(out.heading);
    out.rear = { out.front.x - turned.x * kWheelbase, out.front.y - turned.y * kWheelbase };
    out.steer = std::clamp(std::remainder(std::atan2(x, y) - out.heading, 2.0F * 3.14159265F), -kMostSteer, kMostSteer);
    return out;
}

// Nose up is positive.
inline float Pitch(float a_frontZ, float a_rearZ) { return std::atan2(a_frontZ - a_rearZ, kWheelbase); }
}
