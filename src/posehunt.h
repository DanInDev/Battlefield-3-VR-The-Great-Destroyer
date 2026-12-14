#pragma once
// Research for issue #66: weapon.txt "posescan x y z" lists where the game's writable memory holds those three floats in a row
// (a marker the bfvr-sync client writes into another soldier's bone), on a thread of its own, into bf3vr.log.

namespace posehunt {

void Scan(float x, float y, float z);

}
