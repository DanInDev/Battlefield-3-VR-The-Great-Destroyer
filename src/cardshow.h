// cardshow.h: a picture of the player's own controller that shows one control at work, with its words under it. One card at a time.
#pragma once
namespace cardshow {
// What a card teaches. The picture and the button's name follow from the controller in the player's hands, never from the caller.
enum class Act : int { kNone, kLeftStickMove, kRightStickMove, kLeftTrigger, kRightTrigger, kLeftGrip, kRightGrip, kBothGrips, kLeftStickClick, kRightStickClick, kLeftStickFlickLeft, kLeftStickFlickRight, kLeftStickFlickDown, kLeftStickHoldDown, kButtonA, kButtonB, kButtonX, kButtonY, kHoldA, kHoldB, kHoldX, kHoldY, kThumbUp, kTurnHead, kRightStickDown, kRightStickHoldDown, kSitBack, kSitIn, kCount };  // (the last two: the tank's cabin, both controllers away from the face and back to it)
struct Card { Act act = Act::kNone; const char* words = nullptr; };  // words: what it does ("DRIVE"); the button's own name is put before them
void Show(const Card& card);  // any thread; the same card again keeps it up, another one fades over
void Hide();                  // fades out
bool Up();                    // one is seen
}
