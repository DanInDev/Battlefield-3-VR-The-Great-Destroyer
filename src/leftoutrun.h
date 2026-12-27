#pragma once
// leftout.h in the game: each of the game's draws watched from its asking till the mod is done with it, and what the log says of it (weapon.txt "leftout 1").
#include <windows.h>

#include <d3d11.h>

#include "leftout.h"
#include "log.h"
#include "overlay.h"
#include "scopeview.h"
#include "shaders.h"

namespace leftout {

// In a hook, before anything else: nothing drawn till the hook's end, it was left out.
class Watch {
public:
    Watch(ID3D11DeviceContext* c, char type, uint32_t count, uint32_t start) : on_(On() && count) {
        if (!on_)
            return;
        c_ = c, type_ = type, count_ = count, start_ = start;
        sentBefore_ = t_sent, atBefore_ = t_at;
        t_sent = 0, t_at = "?";
    }
    ~Watch() {
        if (!on_)
            return;
        const bool out = t_sent == 0;
        if ((out || g_book.Known(count_, start_)) && !scopeview::Drawing()) {
            ID3D11PixelShader* ps = nullptr;
            c_->PSGetShader(&ps, nullptr, nullptr);
            const uint64_t sum = shaders::ChecksumOf(ps);
            if (ps)
                ps->Release();
            g_book.Note(type_, count_, start_, sum, overlay::EyePicturesSoFar(), out, t_at);
        }
        t_sent = sentBefore_, t_at = atBefore_;
    }
    Watch(const Watch&) = delete;
    Watch& operator=(const Watch&) = delete;

private:
    bool on_ = false;
    ID3D11DeviceContext* c_ = nullptr;
    char type_ = 0;
    uint32_t count_ = 0, start_ = 0, sentBefore_ = 0;
    const char* atBefore_ = nullptr;
};

inline void Say(const char* what, const Kind& k) {
    Log("Left out: %s: %c %u@%u PS %016llx at %s: the left eye without it %llu of %llu, the right %llu of %llu, on the window %llu of %llu; one eye alone in %u pictures%s", what, k.type,
        k.count, k.start, k.ps, k.at, k.outAll[kLeft], k.askedAll[kLeft], k.outAll[kRight], k.askedAll[kRight], k.outAll[kAfter], k.askedAll[kAfter], k.alone,
        k.alone ? " (*)" : "");
}

// Once a picture, after both eyes' (the word on).
inline void Picture(uint32_t serial, uint64_t now) {
    static uint64_t s_second = 0, s_sum = 0;
    static int s_lines = 0;
    if (now / 1000 != s_second)
        s_second = now / 1000, s_lines = 0;
    Event events[4];
    const int n = g_book.Picture(serial, events, 4);
    for (int i = 0; i < n; ++i) {
        const Kind& k = events[i].kind;
        Log("Left out: ONE EYE ALONE, picture %u: %c %u@%u PS %016llx at %s: the %s eye has it not (left %u of %u left out, right %u of %u); the %u. such picture", serial, k.type, k.count,
            k.start, k.ps, k.at, events[i].left ? "left" : "right", k.out[kLeft], k.asked[kLeft], k.out[kRight], k.asked[kRight], k.alone);
    }
    for (Kind k; s_lines < 12 && g_book.NextNew(k); ++s_lines)
        Say("the first time", k);
    if (!s_sum)
        s_sum = now;
    if (now - s_sum >= 30000) {
        s_sum = now;
        int alone = 0;
        uint64_t pictures = 0;
        Kind k;
        for (int i = 0; g_book.Get(i, k); ++i)
            alone += k.alone != 0, pictures += k.alone;
        Log("Left out: %d kinds of draw so far; %d of them in one eye alone at some time, %llu pictures", g_book.Count(), alone, pictures);
    }
}

// The word's text; the swap of the ways to the graphics card (skin.cpp's and effects.cpp's) by `watch`, on before the asking begins and off after it ends.
template <typename Fn>
void ReadWords(const char* text, Fn&& watch) {
    const bool on = Asked(text);
    if (on == On())
        return;
    if (on) {
        g_book.Clear();
        watch(true);
        g_on.store(true, std::memory_order_relaxed);
    } else {
        g_on.store(false, std::memory_order_relaxed);
        watch(false);
        Kind k;
        for (int i = 0; g_book.Get(i, k); ++i)
            Say("in all", k);
    }
    Log("Left out: %s (weapon.txt leftout)", on ? "every draw of the game's watched" : "no longer watched");
}

}  // namespace leftout
