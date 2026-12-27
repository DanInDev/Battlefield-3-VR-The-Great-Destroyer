#pragma once

// worldmarks.h in the game: what the client Lua tells kept (the pose bridge's thread), and drawn into both eyes from wristdraw.cpp's Present (the render
// thread). Only with [together] wrist_panels = 1.

#include <string>

#include "views.h"
#include "wristview.h"

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;

namespace worldmarks {

struct Frame {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    float half = 0.0f, height = 0.0f;  // an eye's picture, pixels
    wristview::Eye eye[2];
    wristglance::Pose head;
    const views::BuiltCameras* cams = nullptr;
    unsigned long long now = 0;
    float seconds = 0.0f;
    float brow = 0.0f;  // how far the brow's marks are up, 0-1
};

// A request of the client Lua's that is ours ("GET /people/", "GET /mark/"): true, its answer in status and body. Any thread.
bool Answer(const char* request, int& status, std::string& body);
// The hand at the brow now: the Lua then tells people faster (its answer to /people/). Render thread.
void NoteBrow(bool shown);
// A squeeze for a magazine (or a round) that found none left: the gun's card says so for a few seconds (NO MAGAZINES, "the pouch is empty").
// Any thread.
void SayEmpty();
// The dropped kit the prompt names ("K", #23), in the tracking space the controllers are read in (input::HandPose): its place on the ground as the
// last frame put it there (NoteKitPlace; the prompt floats 0.45 m over it). False with none placed in the last 250 ms. Any thread.
bool KitInRoom(float (&out)[3]);
// Each frame the eyes are drawn in together mode, wrist panels on or off (wristdraw::Present): the kit prompt's place put into the controllers'
// space from the head's pose there and the frame's cameras (views.h). Render thread.
void NoteKitPlace(const wristglance::Pose& head, const views::BuiltCameras& cams);
// #165: which hand is at the body of the vehicle the prompt names ("V"), as the client Lua last said (its GET /mark/door/, answered with the free hands' places
// in the world). False with no vehicle named, or nothing said for 400 ms. Any thread.
bool VehicleAtHand(bool (&at)[2]);
// Each frame, beside NoteKitPlace: the free hands' places in the world from their places in the room (free: not free, or unseen, none). Render thread.
void NoteFreeHands(const wristglance::Pose& head, const views::BuiltCameras& cams, const wristglance::V3 (&hands)[2], const bool (&free)[2]);
// Anything to draw this frame. Render thread.
bool Wanted(float brow);
void Draw(const Frame& frame);

}  // namespace worldmarks
