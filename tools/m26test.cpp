// The M26 under a rifle by hand (src/m26.h, #78) with made-up hands and a made-up server that answers late:
//   1 fired: not ready, the case in it; the same hand still squeezing pulls the handle back and home: the next shell in, ready, one fewer
//   2 half a pull: nothing thrown out, not ready; let go of all the way back it runs home by itself and loads
//   3 empty: the magazine out (nothing kept), a new one from the belly, up the line, home (5), not ready till the handle's pulled
//   4 with a shell in the chamber: the magazine out keeps 1, the new one makes 6, ready at once; the shot in between still counts
//   5 a magazine beside the line, upside down or from above never goes in; let go of in the air it drops, at the belly it's put back; none spare, none taken
//   6 let go of on the line it drops out of the well; pulled less than the latch it springs home and nothing is told
//   7 a live shell pulled out of the chamber: one fewer, the next one in
//   8 the belly is the rifle's when its magazine came out last, the launcher's again once the rifle has one
//   9 a server that never answers: out refused, the magazine's back in; in refused, empty and worked again; a new kit in the middle: whole
//  10 the rifle's hand and a busy one take nothing; the hand lost a second lets go; the right hand works it too
//  12 out of use and back: what's in it is kept; 13 answers that come late, in turn; 14 the handle's on its left alone
//  11 a hand on the handle with a shell ready is left alone (it's the launcher's grip)
#include "../src/m26.h"

#include <cstdio>
#include <vector>

static int g_checks = 0, g_failed = 0;
static void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
}

struct Sim {
    m26::State s;
    m26::Frame f;
    m26::Result r;
    int server, spare, late = 0;      // the server's own
    bool answers = true;
    struct Told { int in; int kept; int kind; };
    std::vector<Told> queue;
    int outs = 0, ins = 0, shuts = 0, cases = 0, lives = 0, drops = 0, backs = 0, tooks = 0, fires = 0, reloads = 0, cancels = 0;

    explicit Sim(int loaded, int spareRounds = 30, int lateFrames = 20) : server(loaded), spare(spareRounds), late(lateFrames) {
        f.dt = 1.0f / 90;
        f.active = true;
        for (auto& h : f.hand)
            h.tracked = true, Free(h);
        Run(3);
    }
    static void Free(m26::HandIn& h) {
        h.middle[0] = 0.5f, h.middle[1] = -0.5f, h.middle[2] = 0.3f;
        h.squeeze = 0.0f;
        MagAt(h, 0.5f, 0, 0, false);
    }
    static void MagAt(m26::HandIn& h, float down, float x, float z, bool upside) {
        m26::MagBone(down, h.mag);
        if (upside)
            for (int r = 0; r < 3; ++r)
                h.mag[r * 4 + 1] = -h.mag[r * 4 + 1], h.mag[r * 4] = -h.mag[r * 4];
        h.mag[3] += x, h.mag[11] += z;
    }
    void Run(int n) {
        while (n-- > 0) {
            for (size_t i = 0; i < queue.size();) {
                if (--queue[i].in > 0) {
                    ++i;
                    continue;
                }
                const Told t = queue[i];
                queue.erase(queue.begin() + i);
                if (!answers)
                    continue;
                if (t.kind == 0) {
                    const int kept = std::min(server, t.kept);
                    spare += server - kept, server = kept;
                } else if (t.kind == 1) {
                    const int take = std::min(5, std::min(spare, 6 - server));
                    server += take, spare -= take;
                } else if (server > 0) {
                    --server, ++spare;
                }
            }
            f.loaded = server, f.spare = spare;
            r = m26::Step(s, f);
            if (r.magOut)
                queue.push_back({late, r.chambered, 0});
            if (r.magIn)
                queue.push_back({late, 0, 1});
            if (r.liveOut)
                queue.push_back({late, 0, 2});
            outs += r.magOut, ins += r.magIn, shuts += r.shut, cases += r.caseOut, lives += r.liveOut, drops += r.dropped, backs += r.putBack, tooks += r.took, fires += r.fired,
                reloads += r.reloaded, cancels += r.cancelled;
        }
    }
    void OnHandle(int side = 0, float squeeze = 1.0f) {
        auto& h = f.hand[side];
        h.middle[0] = m26::kHandleAt[0], h.middle[1] = m26::kHandleAt[1], h.middle[2] = m26::kHandleAt[2];
        h.squeeze = squeeze;
        Run(2);
    }
    void Pull(float to, int side = 0) {  // along the handle's way
        auto& h = f.hand[side];
        const float from = h.middle[2], goal = m26::kHandleAt[2] - to;
        for (int i = 1; i <= 15; ++i)
            h.middle[2] = from + (goal - from) * i / 15, Run(1);
    }
    void Rack(int side = 0) { OnHandle(side), Pull(0.11f, side), Pull(0, side), f.hand[side].squeeze = 0, Run(3), Free(f.hand[side]), Run(2); }
    void OnMag(int side = 0) {
        auto& h = f.hand[side];
        h.middle[0] = side ? -m26::kMagAt[0] : m26::kMagAt[0], h.middle[1] = m26::kMagAt[1], h.middle[2] = m26::kMagAt[2];
        MagAt(h, 0, 0, 0, false);
        h.squeeze = 1.0f;
        Run(2);
    }
    // The hand with the magazine along the well's line.
    void Slide(float from, float to, int side = 0, float x = 0, float z = 0, bool upside = false) {
        auto& h = f.hand[side];
        const float way = side ? -1.0f : 1.0f;
        for (int i = 0; i <= 20; ++i) {
            const float d = from + (to - from) * i / 20;
            h.middle[0] = way * m26::kMagAt[0] + x, h.middle[1] = m26::kMagAt[1] + m26::kDown[1] * d, h.middle[2] = m26::kMagAt[2] + m26::kDown[2] * d + z;
            MagAt(h, d, x, z, upside);
            Run(1);
        }
    }
    void TakeOut(int side = 0) { OnMag(side), Slide(0, 0.2f, side), f.hand[side].squeeze = 0, Run(2); }
    void Belly(int side = 0) {
        auto& h = f.hand[side];
        Free(h), h.atBelly = true, Run(2);
        h.squeeze = 1.0f, Run(2);
        h.atBelly = false;
    }
    void PutIn(int side = 0) { Belly(side), Slide(0.2f, -0.005f, side), f.hand[side].squeeze = 0, Run(2), Free(f.hand[side]), Run(2); }
    void Fire() { --server, Run(2); }
};

int main() {
    {
        Sim s(6);
        const bool was = s.r.ready;
        s.OnHandle();
        const bool left = s.r.hold == m26::Hand::kFree;
        s.Fire();
        const bool fired = s.fires == 1 && !s.r.ready && s.r.hold == m26::Hand::kHandle;
        s.Pull(0.11f);
        const bool out = s.cases == 1 && s.lives == 0 && !s.r.ready;
        s.Pull(0);
        Check(was && left && fired && out && s.shuts == 1 && s.r.ready && s.server == 5 && s.r.hold == m26::Hand::kFree,
              "1 fired: the hand on the handle pulls it, the case out, the next one in: ready with 5, the squeezing hand the launcher's grip again");
        Check(left, "11 on the handle with a shell ready: left alone, the launcher's grip");
    }
    {
        Sim s(4);
        s.Fire(), s.OnHandle(), s.Pull(0.05f), s.Pull(0);
        const bool half = s.cases == 0 && !s.r.ready;
        s.Pull(0.11f), s.f.hand[0].squeeze = 0, s.Run(30);
        Check(half && s.cases == 1 && s.r.ready && s.r.back == 0, "2 half a pull does nothing; let go of all the way back it runs home and loads");
    }
    {
        Sim s(1);
        s.Fire();
        s.TakeOut();
        const bool out = s.outs == 1 && s.r.belly && s.server == 0;
        s.PutIn();
        s.Run(60);
        const bool in = s.ins == 1 && s.server == 5 && !s.r.ready;
        s.Rack();
        Check(out && in && s.r.ready && s.server == 5 && s.spare == 25 && s.fires == 1 && s.reloads == 0, "3 empty: magazine out, a new one in (5), the handle pulled: ready");
    }
    {
        Sim s(4);
        s.TakeOut();
        s.Run(40);
        const bool kept = s.server == 1 && s.r.ready && s.spare == 33;
        s.PutIn();
        const bool ready = s.r.ready;
        s.Run(60);
        const bool six = s.server == 6;
        s.Fire();
        Check(kept && ready && six && s.fires == 1 && s.reloads == 0, "4 a shell in the chamber: out keeps 1, in makes 6, ready all along, a shot after counts");
        Sim q(1);
        q.TakeOut(), q.Run(40);
        q.Fire();
        Check(q.fires == 1 && !q.r.ready && q.r.mag == m26::Mag::kOut, "4 ... and the one in the chamber fired with the magazine out");
    }
    {
        Sim s(0);
        s.TakeOut();
        const int before = s.drops;
        s.Belly(), s.Slide(0.2f, -0.05f, 0, 0.06f);
        const bool beside = s.ins == 0;
        s.Slide(0.2f, -0.05f, 0, 0, 0, true);
        const bool upside = s.ins == 0;
        s.Slide(-0.2f, -0.05f);
        const bool above = s.ins == 0;
        s.f.hand[0].squeeze = 0, s.Run(2);
        const bool dropped = s.drops == before + 1;
        s.Belly(), s.f.hand[0].atBelly = true, s.f.hand[0].squeeze = 0, s.Run(2);
        Check(beside && upside && above && dropped && s.backs == 1 && s.ins == 0, "5 beside the line, upside down, from above: never in; dropped in the air, put back at the belly");
        Sim n(0, 0);
        n.TakeOut(), n.Belly();
        Check(n.tooks == 0, "5 none spare: none taken");
    }
    {
        Sim s(6);
        s.OnMag(), s.Slide(0, 0.012f), s.f.hand[0].squeeze = 0, s.Run(20);
        const bool home = s.outs == 0 && s.r.magDown == 0 && s.r.mag == m26::Mag::kIn;
        s.f.hand[0].squeeze = 0, s.Run(1), s.OnMag(), s.Slide(0, 0.04f), s.f.hand[0].squeeze = 0, s.Run(2);
        Check(home && s.outs == 1 && s.drops == 1 && s.r.mag == m26::Mag::kOut, "6 less than the latch: home, nothing told; past it let go of: it drops out");
    }
    {
        Sim s(6);
        // (Only a hand already on it as it's not ready gets the handle; so by a half-worked one.)
        s.Fire(), s.OnHandle(), s.Pull(0.11f), s.Pull(0.01f), s.Pull(0.11f), s.Pull(0);
        Check(s.lives == 0 && s.cases == 1 && s.r.ready && s.server == 5, "7 short of home and back again: no shell lost");
    }
    {
        Sim s(0);
        s.TakeOut();
        const bool mine = s.r.belly;
        s.f.rifleOpen = true, s.Run(2);
        const bool rifles = !s.r.belly;
        s.f.rifleOpen = false, s.Run(2);
        const bool again = s.r.belly;
        Sim q(0);
        q.f.rifleOpen = true, q.Run(2);
        q.TakeOut();
        Check(mine && rifles && again && q.r.belly, "8 the belly goes to the one opened last");
    }
    {
        Sim s(6);
        s.answers = false;
        s.TakeOut(), s.Run(300);
        const bool back = s.r.mag == m26::Mag::kIn && s.r.ready && s.reloads == 1;
        Sim q(1);
        q.Fire(), q.TakeOut(), q.answers = false, q.PutIn(), q.Rack(), q.Run(300);
        const bool empty = !q.r.ready && q.fires == 1;
        q.answers = true, q.TakeOut(), q.PutIn(), q.Run(60), q.Rack();
        Sim k(1);
        k.Fire(), k.TakeOut(), k.Belly(), k.server = 6, k.Run(3);
        Check(back && empty && q.r.ready && q.server == 5, "9 a server that never answers: never stuck");
        Check(k.r.ready && k.r.mag == m26::Mag::kIn && k.cancels == 1 && k.r.hold == m26::Hand::kFree, "9 a new kit with a magazine in the hand: whole");
    }
    {
        Sim s(0);
        s.TakeOut(1);
        const bool gun = s.outs == 0;
        s.f.hand[1].squeeze = 0, s.f.hand[0].busy = true, s.TakeOut(0);
        const bool busy = s.outs == 0;
        s.f.hand[0].busy = false, s.TakeOut(), s.Belly(), s.f.hand[0].tracked = false, s.Run(100);
        const bool lost = s.cancels == 1 && s.r.hold == m26::Hand::kFree;
        Sim q(1);
        q.f.gunHand = 0;
        q.Fire(), q.TakeOut(1), q.PutIn(1), q.Run(60), q.Rack(1);
        Check(gun && busy && lost, "10 the rifle's hand and a busy one take nothing; a lost one lets go");
        Check(q.r.ready && q.server == 5, "10 the right hand works it too");
    }
    {
        Sim s(6);
        s.Fire();
        const auto away = [](Sim& x, int n) { x.f.active = false, x.Run(n), x.f.active = true, x.Run(2); };
        away(s, 60);
        const bool kept = !s.r.ready && s.fires == 1;
        s.Rack();
        const bool worked = s.r.ready && s.cases == 1 && s.server == 5;
        s.TakeOut(), s.Belly();
        s.f.active = false, s.Run(5);
        const bool dip = s.r.carried && s.cancels == 0;
        s.Run(60);
        const bool gone = !s.r.drawn && s.cancels == 1;
        s.f.active = true, s.f.hand[0].squeeze = 0, s.Run(2);
        Check(kept && worked && dip && gone && s.r.mag == m26::Mag::kOut && s.r.belly, "12 away and back: the fired case still in it, a frame's dip loses nothing, its magazine still out");
        Sim q(1);
        q.Fire();
        q.f.active = false, q.Run(60), q.server = 6, q.f.active = true, q.Run(2);
        Check(q.r.ready && q.r.mag == m26::Mag::kIn, "12 back with another kit's: a new one");
        Sim p(6);
        p.f.active = false, p.server = 5, p.Run(60), p.f.active = true, p.Run(2);
        Check(!p.r.ready && p.server == 5, "12 put away in the moment of the shot: the handle's still to be pulled");
    }
    {
        Sim s(6);
        s.Fire();
        s.late = 60;
        s.OnMag(), s.Slide(0, 0.04f), s.Slide(0.04f, 0), s.f.hand[0].squeeze = 0, s.Run(200);
        const bool tapped = s.outs == 1 && s.ins == 1 && s.server == 5 && !s.r.ready && s.reloads == 0;
        s.Rack();
        Check(tapped && s.r.ready, "13 the magazine out and in again before the server answers: the handle's still to be pulled");
        Sim q(4);
        q.late = 60;
        q.TakeOut(), q.Fire();
        Check(q.fires == 1 && !q.r.ready, "13 the one in the chamber fired before the server has answered");
        Sim h(1);
        h.f.gunHand = 0;
        h.Fire();
        h.f.hand[1].middle[0] = -m26::kHandleAt[0], h.f.hand[1].middle[1] = m26::kHandleAt[1], h.f.hand[1].middle[2] = m26::kHandleAt[2], h.f.hand[1].squeeze = 1, h.Run(2);
        Check(h.r.hold == m26::Hand::kFree, "14 the right hand on the launcher's other side has no handle there");
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
