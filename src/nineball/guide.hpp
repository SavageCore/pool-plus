// The aim guide ([aim] guide): while you aim, where the cue ball is going and where the ball it meets
// is going. Pure geometry and the fitted simulation of aim.hpp, so tests\rules_test.cpp can run it.
//
// The cue ball is followed from your aim (the cue heading, travel = heading - 180) at the guide's
// power, off up to `bounces` cushions, to the first ball it meets (or until it stops). If it meets a
// ball, that ball is followed from the contact point along the line of centres (what a ball-ball
// contact gives, spin kept aside), at a power high enough to reach a pocket or a cushion, with the
// rest of the table in its way; its line is kept up to its first cushion or ball, or to the pocket it
// goes into. A path that runs into a pocket ends at the pocket's centre and says which.

#pragma once

#include "aim.hpp"

namespace nb {

// Enough for the object ball to reach a pocket or a cushion from anywhere on the table.
inline constexpr float kGuideObjectPower = 7.0f;

struct GuidePath {
    XY at[kPathMax];
    uint8_t evt[kPathMax] = {};  // as SimPath: 0 start or end, 1 cushion, 2 ball
    int n = 0;
    int pocket = -1;     // the pocket the ball went into, -1 none
    bool mouth = false;  // the cue ball ended in a pocket's mouth (it may go in)
    void add(XY p, uint8_t e = 0) {
        if (n >= kPathMax) return;
        if (n > 0 && std::fabs(p.x - at[n - 1].x) < 1e-5f && std::fabs(p.y - at[n - 1].y) < 1e-5f) return;
        at[n] = p;
        evt[n++] = e;
    }
};

struct AimGuide {
    bool ok = false;  // at least one path to draw
    int target = -1;  // the first ball the cue ball meets, -1 none
    float cut = 0;    // degrees between the cue ball's path and that ball's (0 = a full hit)
    GuidePath cue;    // the cue ball, to the contact (or to where it stops)
    GuidePath object; // the ball it meets, from the contact on
};

// `balls` in table coordinates as in aim.hpp (the cue ball is slot 0), on[] which slots are on the bed,
// `heading` the cue heading (+0xBD0A4), `power` the power to follow the cue ball at.
inline AimGuide aimGuide(const XY* balls, const bool* on, float heading, float power, int bounces = 2) {
    AimGuide g;
    if (!on[0]) return g;
    int mc = bounces > 0 ? bounces - 1 : 0;  // simulate() stops on the (maxCush + 1)th cushion
    SimPath cp;
    SimOut s = simulate(balls, on, heading, power, kSimCueOnly, mc, nullptr, &cp);
    for (int i = 0; i < cp.n; i++) g.cue.add(cp.at[i], cp.evt[i]);
    g.cue.mouth = s.mouthBefore || s.cueIn;
    if (s.cueIn && s.cuePocket >= 0) {
        g.cue.pocket = s.cuePocket;
        g.cue.add(kPocket[s.cuePocket]);
    }
    if (s.first < 0) {
        g.ok = g.cue.n > 1;
        return g;
    }
    g.target = s.first;
    // The ball first hit, from the contact: the cue ball's centre there is one diameter from it, so
    // the line of centres is the direction it leaves in. The cue ball itself is taken off the table.
    XY tmp[kBalls];
    bool ton[kBalls] = {};
    for (int i = 0; i < kBalls; i++) tmp[i] = balls[i];
    tmp[0] = balls[s.first];
    ton[0] = true;
    for (int i = 1; i < kBalls; i++)
        if (i != s.first && on[i]) {
            tmp[i] = balls[i];
            ton[i] = true;
        }
    XY contact = g.cue.at[g.cue.n - 1];
    float dx = balls[s.first].x - contact.x, dy = balls[s.first].y - contact.y;
    if (dx * dx + dy * dy < 1e-8f) {
        g.ok = g.cue.n > 1;
        return g;
    }
    // The cut: the cue ball's direction at the contact (its last leg) against the ball's.
    XY in = g.cue.n >= 2 ? XY{g.cue.at[g.cue.n - 1].x - g.cue.at[g.cue.n - 2].x, g.cue.at[g.cue.n - 1].y - g.cue.at[g.cue.n - 2].y}
                        : XY{dx, dy};
    float il = std::sqrt(in.x * in.x + in.y * in.y), ol = std::sqrt(dx * dx + dy * dy);
    float c = (in.x * dx + in.y * dy) / (il * ol);
    g.cut = std::acos(c < -1 ? -1 : c > 1 ? 1 : c) * 180.0f / kPi;
    // A full simulation for the ball hit: it goes into a pocket as one (kSimCueOnly stops at the mouth).
    SimPath op;
    SimOut o = simulate(tmp, ton, headingFor(dx, dy), kGuideObjectPower, kSimFull, 99, nullptr, &op);
    int keep = op.n;
    if (o.pocketOf[0] < 0)
        for (int i = 0; i < op.n; i++)
            if (op.evt[i] != 0) {
                keep = i + 1;  // up to its first cushion or ball
                break;
            }
    for (int i = 0; i < keep; i++) g.object.add(op.at[i], op.evt[i]);
    if (o.pocketOf[0] >= 0) {
        g.object.pocket = o.pocketOf[0];
        g.object.add(kPocket[o.pocketOf[0]]);
    }
    g.ok = g.cue.n > 1 || g.object.n > 1;
    return g;
}

}  // namespace nb
