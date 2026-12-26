// The game's own first-person animations: a gun's reloads, holds, zoomed holds, bolt and fire, out of its animation package (gamesounds --ant writes one,
// inflated), as bones on the gun's own frame and as recordings in the mod's own format (weapon.txt "allrec"), so the fitting tools read them as they do a
// reload filmed in the game. docs/research/ant-clips.md has the format, the channels and the proof against the game; tools/ant is the same in Python.
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace antclip {

struct Mat { float m[12]; };  // rows: turn | place
Mat Mul(const Mat& a, const Mat& b);
Mat Inverse(const Mat& a);    // of a turn and a place
float Distance(const Mat& a, const Mat& b);  // between their places
float Degrees(const Mat& a, const Mat& b);   // between their turns

constexpr int kBones = 179, kFrame = 153, kLeftHand = 50, kRightHand = 123, kCamera = 5;  // the skeleton's: antrig.h
constexpr int Weapon(int bone) { return bone + kFrame - 1; }  // a gun mesh's own bone (1 its frame, 4 the slide, 7 the magazine...)
using Pose = std::vector<Mat>;  // kBones: each bone's place on the gun's frame

struct Clip {
    std::string name, kind;  // "ReloadClipFull Anim", "DctAnimationAsset"
    std::string channels;    // its ChannelToDofAsset (32 hex digits)
    int turns = 0, places = 0;
    bool added = false;      // what it adds to the hold; Package::Read has put it on the hold already
    std::vector<int> times;  // each key's, at 30 a second
    std::vector<std::vector<float>> keys;  // 4 numbers a channel: the turns' quaternions, then the places

    bool Known() const;  // its channels are ones this knows: At can pose it
    double Seconds() const { return times.empty() ? 0.0 : times.back() / 30.0; }
    Pose At(double seconds) const;
    Mat InTheRig(double seconds) const;  // the gun's frame from the soldier's root (the kick: Pose has it still)
};

class Package {
public:
    std::string Open(std::vector<uint8_t> bytes);  // "" or what's wrong
    struct Item { std::string name, kind; size_t at = 0, base = 0; };
    const std::vector<Item>& Items() const { return items_; }
    // "ReloadClipFull": the which-th of that name ("Reload Anim[1]" is "Reload"; capitals don't count). "" or what's wrong.
    std::string Read(const std::string& name, int which, Clip& out) const;
    int Count(const std::string& name) const;

private:
    struct Field { uint32_t at, size; bool array; };
    struct Class { std::string name; std::map<std::string, Field> fields; };
    struct View;
    std::string Decode(const Item& item, Clip& out) const;
    std::vector<uint8_t> d_;
    std::map<uint32_t, Class> classes_;
    std::vector<Item> items_;
};

// A draw of a recording: its index count and first index, its palette (a gun mesh's bones, or the arms' in the skeleton's numbers).
struct Draw { int count, start; bool weapon; std::vector<int> bones; };
std::vector<Draw> ArmsDraws();  // the Marines' gloves, forearms and sleeves, Dima's gloves and fingers
std::vector<Mat> Palette(const Pose& pose, const Draw& draw);  // what the mesh's vertices are turned by
// One draw's record: the 8 numbers (count, frame, eye -1, start, 0, 0, ms, bones), then its palette.
void Record(std::vector<uint8_t>& out, const Draw& draw, int frame, int ms, const Pose& pose);
// A clip as a recording: a second of the hold, the clip from 1000 ms, half a second of the hold; 60 frames a second, each draw once a frame.
constexpr int kLeadMs = 1000;
std::vector<uint8_t> Recording(const Clip& clip, const Pose& hold, const std::vector<Draw>& draws);
// Every clip said, one a line, and with draws of the gun's given its reloads and bolts as recordings, <gun>_<clip>.bin (a second of one name: _2), and
// <gun>_poses.bin (the hold at 0 ms, the zoomed hold at 1000), through put(name, bytes). False: the hold can't be read, or a file couldn't be written.
bool WriteClips(const Package& package, const std::string& gun, std::vector<Draw> draws, const std::function<bool(const std::string&, const std::vector<uint8_t>&)>& put);

}  // namespace antclip
