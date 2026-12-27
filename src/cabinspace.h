#pragma once

// The tank's inside as something solid (docs/research/tank-cabin.md): a tree over the triangles of the file's "tank" mesh, asked by the head, the free hands
// and the toy (cabinrules.h). Pure: no game, no Direct3D. Offline test: cabinspacetest.
//
// Ray, Near, Slide and Follow take no memory and change nothing in here: any number of threads may ask at once.

#include <cstdint>
#include <vector>

#include "cabinfile.h"
#include "cabintypes.h"

namespace cabinspace {

struct Hit {
    float away = 0.0f;       // metres from where it was asked
    cabin::V3 at, normal;    // the point of the face, and the face's normal turned towards the asker
    int section = -1;
};

// Something moved every picture (a free hand, the toy, the head) and held back by the steel: Follow's, one for each. Plain data.
//   A fresh start: at and hand both a place that is surely inside the cabin (the head's), known true, all else as it is made: at the next Follow it goes from
//   there to the hand, so it never begins behind a wall. With known false it begins at the hand's own place, or the nearest free one, whichever side of a wall.
//   Let go of a hold: a new one, at where the palm was drawn, hand the real palm's place, known true: it glides from there to the hand by itself.
struct Ball {
    cabin::V3 at;            // its middle: what is drawn
    cabin::V3 hand;          // where the hand itself was in the picture before (to within a millimetre, while the steel holds it off)
    float radius = 0.0f;     // how big it is by now: put into something it is as big as fits there, and grows to its own size as it comes out
    bool known = false;
    // Follow's own: the way it came (each crumb straight from the one before, nothing between), and the way it is on.
    static constexpr int kCrumbs = 36, kCorners = 20;
    cabin::V3 crumb[kCrumbs], corner[kCorners];
    int crumbs = 0, look = 0;
    int back = -1, goal = -1;     // back over the crumbs: the one it is going to now, and the last of them; -1: not that, or that part is done
    int corners = 0, step = 0;    // then by the corners from `step` on
    bool own = false;             // a way it has found for itself, back or round something: till it can go straight again the hand's moves don't take it along
    unsigned looked = 0;          // for how many pictures it has looked for such a one
    int tried = 0, done = 0;      // the next of the ways all round to try, and how many of them it has since
    int same = 0;                 // hand and ball last moved: so many pictures ago
    int ways = 0;                 // how many it has found for the place the hand was at then:
    cabin::V3 asked;
};

class Space {
public:
    // The file's mesh of that name. False: none there.
    bool Make(const cabinfile::View& file, const char* mesh = "tank");
    // A mesh of one's own (three floats a corner, three indices a triangle): the tests'.
    bool Make(const float* corners, uint32_t cornerCount, const uint32_t* indices, uint32_t indexCount);
    bool Ready() const { return !nodes_.empty(); }
    // The nearest face the way goes through, from either side; way: a unit.
    bool Ray(const cabin::V3& from, const cabin::V3& way, float most, Hit& hit) const;
    // The nearest point of any face within `most`.
    bool Near(const cabin::V3& at, float most, Hit& hit) const;
    // A ball moved from a free place to another: as far as it goes, then along what it touches. Where it ends no face is nearer than its radius (0.5 mm of
    // play), however far and fast it was moved, and it never comes out behind a wall. From a place that isn't free: the nearest free one first.
    cabin::V3 Slide(const cabin::V3& from, const cabin::V3& to, float radius) const;
    // ... and the way it took, corner by corner, straight from one to the next (corner[0]: where it began), for the tests: how many, `most` at the most.
    int Way(const cabin::V3& from, const cabin::V3& to, float radius, cabin::V3* corner, int most) const;
    // One picture of a Ball: the hand is at `hand` now; the ball's new place (ball.at). Slide knows where the hand is, not how far it has moved: with the hand
    // deep behind a panel the nearest free place hangs behind every bolt and leaps at every edge. The ball goes along with the hand's own move, over bumps and
    // round edges, stays where it is while the hand is still (trembling by less than a millimetre is still), and goes no further in a picture than the hand
    // did, plus a small share (what it lacks to the hand it makes up through free air at 0.4 to 2.5 m/s). seconds: since the last picture.
    cabin::V3 Follow(Ball& ball, const cabin::V3& hand, float radius, float seconds) const;

private:
    struct Node {
        float least[3];
        uint32_t first;          // a leaf's four faces; or the first of its two children, the other one behind it
        float most[3];
        uint32_t count;          // how many faces the leaf has, 1 to 4; 0: it has children
    };
    struct Four {                // four faces side by side, as they are reckoned with: a corner, the two edges from it, their products, the normal
        float a[3][4], b[3][4], c[3][4], n[3][4];
        float bb[4], bc[4], cc[4];          // edge times edge
        float whole[4];                     // 1 / (bb cc - bc bc)
        float perB[4], perC[4], perD[4];    // 1 / the square of each edge's length: b, c, and the third
        int32_t section[4];
    };
    friend struct Steel;         // cabinspace.cpp
    std::vector<Node> nodes_;
    std::vector<Four> fours_;
};

}  // namespace cabinspace
