// The scout's look's in-world markers (src/objmarks.h, the owner 2026-12-06): the client Lua's objectives line read, each objective's direction
// from the head camera, its marker's panel and its picture. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  the line: flags and M-COMs with team, state and place; "-" none; a broken entry skipped, a broken line refused; the request's
//      " HTTP/1.1" not read; Rush's M-COMs lettered A, B across the map
//   2  a world point into the head camera's axes: a level head looking along -z, and one turned 90 degrees left
//   3  the marker's panel: 6 m along the objective's direction, 0.50 m wide (4.8 degrees), turned to the eyes; none under 4 m away
//   3b out of the view (45 degrees off, beside, behind, above): at the view's edge on the side to turn to, an arrow that way; no jump as the head turns
//   3c several at one edge: under each other in their letters' order, inside the view
//   3e several in view behind each other: the nearest where it is, the farther ones above it, none covering another; those apart left alone
//   3d the arrow: outside the diamond, its tip the way to turn, with the head tipped too; its picture
//   4  the colours: the other side's orange, ours blue, nobody's white, changing hands yellow; the game's own icons left out only with both settings on
//   5  the picture: the diamond's edge in ink, its inside dark and see-through, the letter's strokes, the distance's digits, the corners empty
// Usage: objmarkstest

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <vector>

#include "../src/objmarks.h"

namespace {

using wristglance::Pose;
using wristglance::V3;

int g_failed = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    g_failed += !ok;
}

bool Close(float a, float b, float tolerance) { return std::fabs(a - b) <= tolerance; }

const unsigned char* Pixel(const std::vector<unsigned char>& rgba, int x, int y) {
    return &rgba[(static_cast<size_t>(y) * objmarks::kPicWidth + x) * 4];
}

void TestParse() {
    printf("1  the client Lua's line\n");
    objmarks::Round r;
    bool ok = objmarks::Parse("1/7/0/F,A,1,c,10.0,2.0,-30.5_F,B,2,x,-5.5,0.0,40.0_F,C,0,n,1,2,3 HTTP/1.1", r);
    Check(ok && r.myTeam == 1 && r.flagsSeen == 7 && r.mcomsSeen == 0 && r.count == 3, "three flags read: %d (team %d, seen %d/%d)", r.count, r.myTeam,
          r.flagsSeen, r.mcomsSeen);
    Check(r.item[0].kind == 'F' && r.item[0].label == 'A' && r.item[0].team == 1 && r.item[0].state == 'c' && Close(r.item[0].pos[2], -30.5f, 1e-4f),
          "A ours, held, at z -30.5");
    Check(r.item[1].label == 'B' && r.item[1].team == 2 && r.item[1].state == 'x' && Close(r.item[1].pos[0], -5.5f, 1e-4f), "B theirs, contested");
    Check(r.item[2].label == 'C' && r.item[2].team == 0 && Close(r.item[2].pos[2], 3.0f, 1e-4f), "C nobody's; \" HTTP/1.1\" not read into its z");
    ok = objmarks::Parse("2/0/2/-", r);
    Check(ok && r.count == 0 && r.mcomsSeen == 2, "\"-\": none");
    ok = objmarks::Parse("1/2/0/F,A,1,c,1,2_F,B,2,n,4,5,6", r);
    Check(ok && r.count == 1 && r.item[0].label == 'B', "a broken entry skipped, the next read");
    Check(!objmarks::Parse("junk", r) && r.count == 0, "a broken line refused");
    ok = objmarks::Parse("1/0/4/M,-,2,n,-37,67,-16,6A1F2B3C-0000-4D5E-8F90-AB12CD34EF56_M,-,2,n,-85,70,-14,- HTTP/1.1", r);
    Check(ok && r.count == 2 && std::strcmp(r.item[0].tag, "6A1F2B3C-0000-4D5E-8F90-AB12CD34EF56") == 0 && std::strcmp(r.item[1].tag, "-") == 0 &&
              Close(r.item[0].pos[2], -16.0f, 1e-4f),
          "an M-COM's 8th field (its data's id, 0.2.26) kept for the log, its place read as before");
    ok = objmarks::Parse("1/0/2/M%2C-%2C2%2Cn%2C300%2C10%2C0%7EM,%3F,2,n,-120,12,5", r);
    Check(ok && r.count == 2 && r.item[0].label == 'B' && r.item[1].label == 'A' && r.item[0].kind == 'M', "M-COMs (encoded commas, ~ and ?) lettered across the map: %c %c",
          r.item[0].label, r.item[1].label);
}

void TestToHead() {
    printf("2  a world point into the head camera's axes\n");
    const float level[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    const float eye[3] = {10.0f, 60.0f, -400.0f};
    const float ahead[3] = {10.0f, 62.0f, -450.0f};
    V3 l = objmarks::ToHead(ahead, level, eye);
    Check(Close(l.x, 0.0f, 1e-4f) && Close(l.y, 2.0f, 1e-4f) && Close(l.z, -50.0f, 1e-4f), "level: (%.2f %.2f %.2f), 50 m ahead and 2 up", l.x, l.y, l.z);
    // Turned 90 degrees left: the head's right is the world's -z, its back the world's +x.
    const float left[9] = {0, 0, -1, 0, 1, 0, 1, 0, 0};
    const float west[3] = {10.0f - 50.0f, 60.0f, -400.0f};
    l = objmarks::ToHead(west, left, eye);
    Check(Close(l.x, 0.0f, 1e-4f) && Close(l.z, -50.0f, 1e-4f), "turned left: the world's -x 50 m ahead (%.2f %.2f %.2f)", l.x, l.y, l.z);
    const float north[3] = {10.0f, 60.0f, -430.0f};
    l = objmarks::ToHead(north, left, eye);
    Check(Close(l.x, 30.0f, 1e-4f) && Close(l.z, 0.0f, 1e-4f), "turned left: the world's -z 30 m to the right (%.2f %.2f %.2f)", l.x, l.y, l.z);
    Check(Close(objmarks::Distance(ahead, eye), std::sqrt(2504.0f), 1e-3f), "its distance %.2f m", objmarks::Distance(ahead, eye));
}

// The angle off the look's middle and its sides, degrees, of a panel's centre seen from the head.
struct Seen {
    float right, up, away;
};
Seen See(const Pose& head, const V3& at) {
    const V3 d{at.x - head.position.x, at.y - head.position.y, at.z - head.position.z};
    const V3 l = wristglance::Rotate({-head.orientation.x, -head.orientation.y, -head.orientation.z, head.orientation.w}, d);
    return {std::atan2(l.x, -l.z) * 57.2957795f, std::atan2(l.y, std::sqrt(l.x * l.x + l.z * l.z)) * 57.2957795f, std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z)};
}

objmarks::Round Flags(int n) {
    objmarks::Round r;
    r.count = n;
    for (int i = 0; i < n; ++i)
        r.item[i].label = static_cast<char>('A' + i);
    return r;
}

void TestQuad() {
    printf("3  the marker's panel\n");
    Pose head;
    head.position = {0.0f, 1.6f, 0.0f};
    head.orientation = {};
    const float shape = static_cast<float>(objmarks::kPicHeight) / objmarks::kPicWidth;
    objmarks::Spot s = objmarks::SpotFor({0.0f, 0.0f, -100.0f});
    wristpanel::Quad q = objmarks::MarkerQuad(head, s, shape);
    Check(s.shown && !s.pinned && Close(q.centre.x, 0.0f, 1e-4f) && Close(q.centre.y, 1.6f, 1e-4f) && Close(q.centre.z, -objmarks::kAt, 1e-4f),
          "ahead: its centre 6 m ahead (%.2f %.2f %.2f), no arrow", q.centre.x, q.centre.y, q.centre.z);
    const float degrees = 2.0f * std::atan(0.5f * q.width / objmarks::kAt) * 57.2957795f;
    Check(Close(q.width, objmarks::kMarkerWidth, 1e-5f) && Close(degrees, 4.8f, 0.1f) && Close(q.height, q.width * shape, 1e-5f), "%.2f m wide, %.2f degrees",
          q.width, degrees);
    Check(Close(q.corners[0].x, -q.width / 2, 1e-4f) && q.corners[0].y > q.corners[3].y && Close(q.corners[0].z, -objmarks::kAt, 1e-4f), "turned to the eyes, its top up");
    s = objmarks::SpotFor({20.0f, 8.0f, -40.0f});
    q = objmarks::MarkerQuad(head, s, shape);
    const float l = std::sqrt(20.0f * 20.0f + 8.0f * 8.0f + 40.0f * 40.0f);
    const V3 d{q.centre.x - head.position.x, q.centre.y - head.position.y, q.centre.z - head.position.z};
    const float dl = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    Check(s.shown && !s.pinned && Close(dl, objmarks::kAt, 1e-3f) && Close(d.x / dl, 20.0f / l, 1e-4f) && Close(d.y / dl, 8.0f / l, 1e-4f), "up and right: along its direction");
    Check(!objmarks::SpotFor({0.0f, 0.0f, -2.0f}).shown, "2 m away: none (the player is at it)");

    printf("3b out of the view: pinned at its edge\n");
    struct Case {
        const char* what;
        V3 at;
        float right, up, ax, ay;
    };
    const Case cases[] = {{"45 degrees right", {50, 0, -50}, 33, 0, 1, 0}, {"beside, to the left", {-80, 0, 0}, -33, 0, -1, 0}, {"beside, 40 m up", {80, 40, 0}, 33, 0, 1, 0},
                          {"behind, a little left", {-5, 10, 90}, -33, 0, -1, 0}, {"straight behind", {0, 0, 90}, 33, 0, 1, 0},
                          {"a roof 60 degrees up ahead", {0, 87, -50}, 0, 24, 0, 1}};
    for (const Case& c : cases) {
        s = objmarks::SpotFor(c.at);
        const Seen at = See(head, objmarks::MarkerQuad(head, s, shape).centre);
        Check(s.shown && s.pinned && Close(at.right, c.right, 0.5f) && Close(at.up, c.up, 0.5f) && Close(s.ax, c.ax, 0.02f) && Close(s.ay, c.ay, 0.02f),
              "%s: %.0f degrees right, %.0f up, the arrow (%.2f %.2f)", c.what, at.right, at.up, s.ax, s.ay);
    }
    // All the way round, level and 20 degrees up: never a jump as the head turns (but behind, from one side to the other), never out of the edge.
    float jump = 0.0f, out = 0.0f;
    for (const float height : {0.0f, 36.0f}) {
        objmarks::Spot last = objmarks::SpotFor({0.0f, height, -100.0f});
        for (float a = 0.25f; a < 180.0f; a += 0.25f) {
            s = objmarks::SpotFor({100.0f * std::sin(a / 57.2957795f), height, -100.0f * std::cos(a / 57.2957795f)});
            jump = std::fmax(jump, std::hypot(s.x - last.x, s.y - last.y));
            out = std::fmax(out, (s.x / objmarks::kEdgeX) * (s.x / objmarks::kEdgeX) + (s.y / objmarks::kEdgeY) * (s.y / objmarks::kEdgeY));
            if (!s.shown)
                jump = 1.0f;
            last = s;
        }
    }
    Check(jump < 0.02f && out < 1.001f, "turning half round: %.3f of a step at most a quarter degree, %.3f of the edge at most", jump, out);

    printf("3c several at one edge\n");
    const objmarks::Round five = Flags(5);
    const V3 right[5] = {{90, 0, 10}, {80, 2, 30}, {70, -3, -5}, {90, 0, 12}, {60, 1, 60}};
    objmarks::Spot spots[objmarks::kMost];
    objmarks::Spots(five, right, spots);
    bool ordered = true, inside = true;
    for (int i = 0; i < 5; ++i) {
        inside = inside && spots[i].pinned && spots[i].x > 0.3f && spots[i].x <= objmarks::kEdgeX + 1e-4f && std::fabs(spots[i].y) <= objmarks::kEdgeY + 1e-3f && spots[i].ax == 1.0f;
        ordered = ordered && (i == 0 || Close(spots[i - 1].y - spots[i].y, objmarks::kGapY, 1e-4f));
    }
    Check(ordered && inside, "five to the right: A to E down the right edge, a marker's height apart (%.2f to %.2f)", spots[0].y, spots[4].y);
    const V3 both[3] = {{90, 0, 10}, {0, 0, -100}, {-90, 0, 10}};
    objmarks::Spots(Flags(3), both, spots);
    Check(spots[0].x > 0.6f && !spots[1].pinned && spots[1].x == 0.0f && spots[2].x < -0.6f && spots[0].y == 0.0f && spots[2].y == 0.0f, "one each side, one ahead: each where it was");

    printf("3e several in view behind each other\n");
    const V3 street[5] = {{4, 0, -280}, {0, 1, -120}, {-3, 0, -135}, {60, 0, -200}, {-70, 2, -210}};
    objmarks::Spots(Flags(5), street, spots);
    bool apart = true;
    for (int i = 0; i < 5; ++i)
        for (int k = 0; k < i; ++k)
            apart = apart && (std::fabs(spots[i].x - spots[k].x) >= objmarks::kApartX || std::fabs(spots[i].y - spots[k].y) >= objmarks::kGapY - 1e-3f);
    Check(apart && Close(spots[1].y, 1.0f / 120, 1e-5f) && spots[2].y > spots[1].y && spots[0].y > spots[2].y, "three down one street: the nearest where it is, the next above (%.3f, %.3f, %.3f)",
          spots[1].y, spots[2].y, spots[0].y);
    Check(Close(spots[3].x, 0.3f, 1e-5f) && spots[3].y == 0.0f && Close(spots[4].x, -1.0f / 3, 1e-5f), "those to the sides left where they are");

    printf("3d the arrow\n");
    for (int roll = 0; roll < 2; ++roll) {
        if (roll)
            head.orientation = {0.0f, 0.0f, std::sin(0.175f), std::cos(0.175f)};  // the head tipped 20 degrees to the left
        s = objmarks::SpotFor({-80, 0, 10});
        q = objmarks::MarkerQuad(head, s, shape);
        const wristpanel::Quad a = objmarks::ArrowQuad(head, s, q);
        const float pixel = q.width / objmarks::kPicWidth;
        const V3 diamond{q.centre.x + q.up.x * 20 * pixel, q.centre.y + q.up.y * 20 * pixel, q.centre.z + q.up.z * 20 * pixel};
        const V3 off{a.centre.x - diamond.x, a.centre.y - diamond.y, a.centre.z - diamond.z};
        const float far_ = std::sqrt(off.x * off.x + off.y * off.y + off.z * off.z);
        const V3 tip{(a.corners[1].x + a.corners[2].x) / 2, (a.corners[1].y + a.corners[2].y) / 2, (a.corners[1].z + a.corners[2].z) / 2};
        const Seen t = See(head, tip), c = See(head, a.centre);
        Check(far_ > objmarks::kDiamondHalf * pixel && t.right < c.right - 0.5f && Close(t.up, c.up, 0.4f), "%s: outside the diamond (%.2f m), its tip further left",
              roll ? "the head tipped" : "level", far_);
    }
    std::vector<unsigned char> arrow;
    objmarks::ArrowPicture(arrow);
    const auto at = [&](int x, int y) { return &arrow[(static_cast<size_t>(y) * objmarks::kArrowSize + x) * 4]; };
    Check(at(21, 16)[0] > 200 && at(21, 16)[3] > 200 && at(8, 16)[3] == 0 && at(0, 0)[3] == 0, "its picture: white at the tip, open behind it");
}

void TestInk() {
    printf("4  the colours\n");
    objmarks::Objective o;
    o.team = 2;
    Check(objmarks::Ink(o, 1) == objmarks::kInkTheirs, "the other side's: orange");
    Check(objmarks::Ink(o, 2) == objmarks::kInkOurs, "ours: blue");
    o.team = 0;
    Check(objmarks::Ink(o, 1) == objmarks::kInkNobody, "nobody's: white");
    o.team = 1;
    o.state = 'x';
    Check(objmarks::Ink(o, 1) == objmarks::kInkContested, "changing hands: yellow");
    const std::string gone = worldmarks::kGone;
    Check(objmarks::Without(true, true) == gone + " CapturepointManager Nametags" && objmarks::Without(true, false) == gone &&
              objmarks::Without(false, true) == "-" && objmarks::Without(false, false) == "-",
          "the game's own parts taken off the HUD with wrist_panels on, the objectives' icons and the names with scout_look too, and not otherwise");
}

void TestPicture() {
    printf("5  the picture\n");
    objmarks::Objective o;
    o.label = 'A';
    o.team = 2;
    std::vector<unsigned char> rgba;
    objmarks::Composite(o, 1, 85, rgba);
    Check(rgba.size() == static_cast<size_t>(objmarks::kPicWidth) * objmarks::kPicHeight * 4, "%dx%d RGBA", objmarks::kPicWidth, objmarks::kPicHeight);
    // The diamond's edge: on its top point's way down, kDiamondEdge/2 in from the edge.
    const unsigned char* edge = Pixel(rgba, objmarks::kDiamondX, objmarks::kDiamondY - objmarks::kDiamondHalf + 3);
    Check(edge[3] > 200 && edge[0] > 200 && edge[1] > 90 && edge[1] < 170 && edge[2] < 80, "the edge orange (%d %d %d %d)", edge[0], edge[1], edge[2], edge[3]);
    const unsigned char* inside = Pixel(rgba, objmarks::kDiamondX - 24, objmarks::kDiamondY);
    Check(inside[3] == objmarks::kFill[3] && inside[0] == objmarks::kFill[0], "the inside dark, see-through (%d %d %d %d)", inside[0], inside[1], inside[2], inside[3]);
    // A's apex at the letter cell's top middle, and its bar.
    const unsigned char* apex = Pixel(rgba, objmarks::kLetterLeft + objmarks::kLetterWidth / 2, objmarks::kLetterTop + 2);
    const unsigned char* bar = Pixel(rgba, objmarks::kLetterLeft + objmarks::kLetterWidth / 2, objmarks::kLetterTop + static_cast<int>(0.62f * (objmarks::kLetterHeight - 1)));
    const unsigned char* hole = Pixel(rgba, objmarks::kLetterLeft + objmarks::kLetterWidth / 2, objmarks::kLetterTop + static_cast<int>(0.4f * (objmarks::kLetterHeight - 1)));
    Check(apex[0] > 200 && apex[3] > 200 && bar[0] > 200 && hole[0] < 60, "the letter A: apex %d, bar %d, inside its triangle %d", apex[0], bar[0], hole[0]);
    int inked = 0;
    for (int y = objmarks::kDistanceTop; y < objmarks::kDistanceTop + wristpanel::kSmallHeight; ++y)
        for (int x = 0; x < objmarks::kPicWidth; ++x)
            inked += Pixel(rgba, x, y)[0] > 150;
    Check(inked > 40, "the distance's digits drawn: %d inked pixels", inked);
    Check(Pixel(rgba, 0, 0)[3] == 0 && Pixel(rgba, objmarks::kPicWidth - 1, 0)[3] == 0 && Pixel(rgba, 0, objmarks::kPicHeight - 1)[3] == 0, "the corners empty");
    std::vector<unsigned char> none;
    objmarks::Composite(o, 1, -1, none);
    int below = 0;
    for (int y = objmarks::kDistanceTop - 2; y < objmarks::kPicHeight; ++y)
        for (int x = 0; x < objmarks::kPicWidth; ++x)
            below += Pixel(none, x, y)[3] != 0;
    Check(below == 0, "no distance: nothing under the diamond");
    for (char c : {'B', 'C', 'D', 'E', 'F', 'G', '?'}) {
        int covered = 0;
        for (int y = 0; y < objmarks::kLetterHeight; ++y)
            for (int x = 0; x < objmarks::kLetterWidth; ++x)
                covered += objmarks::LetterCover(c, x + 0.5f, y + 0.5f, objmarks::kLetterWidth - 1.0f, objmarks::kLetterHeight - 1.0f, 2.6f) > 0.5f;
        if (covered < 60 || covered > 600)
            Check(false, "the letter %c covers %d pixels", c, covered);
    }
    Check(true, "every letter's strokes cover the cell in part");
}

}  // namespace

int main() {
    TestParse();
    TestToHead();
    TestQuad();
    TestInk();
    TestPicture();
    printf("%s (%d failed)\n", g_failed ? "FAIL" : "PASS", g_failed);
    return g_failed;
}
