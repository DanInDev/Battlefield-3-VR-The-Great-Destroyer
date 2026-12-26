#pragma once
// Which Presents' pictures a burst takes (depth3d.cpp's BurstStep: build\eye_burst_0..15.bmp), on its own so tools/m67roundtest.cpp runs it as it is.
//
// A Present's step comes after the hands were placed for the next picture, and it copies the picture the game drew before that Present, so with the hands
// placed the Present before. A burst started while the hands are placed at Present k (freehands.txt "burst": the round's frame asked for) with one
// frame's wait set as its textures are made takes nothing at Present k, whose picture has the hands of frame k - 1, and its first picture at Present
// k + 1: the very picture those hands are in. Pure, header only.

namespace burstcount {

// One Present: true: its picture is taken. go: the burst is started; every: one picture each so many Presents; wait: Presents still to pass first.
inline bool Takes(bool go, int every, int& wait) {
    if (!go)
        return false;
    if (wait > 0) {
        --wait;
        return false;
    }
    wait = every - 1;
    return true;
}

}  // namespace burstcount
