// The one case outside the campaign (src/together.h): a VU client joined by its own line to a server named in bf3vr.ini, and every other
// line refused; the game base rule (src/gamebase.h); which features may run in together mode (src/togetherpolicy.h).
// Made-up guids and passwords only. The exit code is the number of failed checks.

#include <cstdio>
#include <string>

#include "../src/bulletspeed.h"
#include "../src/gamebase.h"
#include "../src/together.h"
#include "../src/togetherpolicy.h"

namespace {

int g_failed = 0, g_counted = 0;

void Expect(const char* name, together::Verdict got, together::Verdict want) {
    ++g_counted;
    if (got != want) {
        ++g_failed;
        std::printf("FAIL %s: %s, wanted %s\n", name, together::Words(got), together::Words(want));
    }
}

void Check(const char* name, bool ok) {
    ++g_counted;
    if (!ok) {
        ++g_failed;
        std::printf("FAIL %s\n", name);
    }
}

constexpr const wchar_t* kOurs = L"0123abcd-4567-89ef-0123-456789abcdef";
constexpr const wchar_t* kOther = L"ffffffff-0000-1111-2222-333333333333";

}  // namespace

int main() {
    using together::Judge;
    using V = together::Verdict;
    const std::wstring vu = L"\"C:\\Users\\x\\AppData\\Local\\VeniceUnleashed\\client\\vu.exe\" ";
    const std::wstring join = vu + L"\"vu://join/" + kOurs + L"/s3cretPassw0rd\"";

    // 1  no list: never, whatever the line
    Expect("no list, our join", Judge(join.c_str(), L"").verdict, V::kNoList);
    Expect("null list", Judge(join.c_str(), nullptr).verdict, V::kNoList);
    Expect("list of junk", Judge(join.c_str(), L"hello, 1234, not-a-guid").verdict, V::kNoList);

    // 2  our server: with and without dashes, either case, quoted or not, among others
    Expect("our join", Judge(join.c_str(), kOurs).verdict, V::kOurServer);
    Expect("upper-case list", Judge(join.c_str(), L"0123ABCD-4567-89EF-0123-456789ABCDEF").verdict, V::kOurServer);
    Expect("list without dashes", Judge(join.c_str(), L"0123abcd456789ef0123456789abcdef").verdict, V::kOurServer);
    const std::wstring unquoted = vu + L"vu://join/" + kOurs + L"/pw -high60";
    Expect("unquoted link", Judge(unquoted.c_str(), kOurs).verdict, V::kOurServer);
    const std::wstring list2 = std::wstring(kOther) + L", " + kOurs;
    Expect("second on the list", Judge(join.c_str(), list2.c_str()).verdict, V::kOurServer);
    const std::wstring noPw = vu + L"vu://join/" + kOurs;
    Expect("link without a password", Judge(noPw.c_str(), kOurs).verdict, V::kOurServer);

    // 3  refused
    Expect("someone else's server", Judge(join.c_str(), kOther).verdict, V::kNotListed);
    Expect("VU's browser (no link)", Judge(vu.c_str(), kOurs).verdict, V::kNoJoinLink);
    const std::wstring server = vu + L"-server -dedicated -unlisted";
    Expect("a VU server", Judge(server.c_str(), kOurs).verdict, V::kServerProcess);
    const std::wstring serverJoin = join + L" -server";
    Expect("a server with a link", Judge(serverJoin.c_str(), kOurs).verdict, V::kServerProcess);
    const std::wstring two = join + L" vu://join/" + kOther + L"/x";
    Expect("two links", Judge(two.c_str(), list2.c_str()).verdict, V::kManyLinks);
    const std::wstring shortGuid = vu + L"vu://join/0123abcd/pw";
    Expect("a short guid", Judge(shortGuid.c_str(), kOurs).verdict, V::kNoJoinLink);
    const std::wstring retailMp = L"bf3.exe -webMode MP -requestState State_ClaimReservation";
    Expect("retail multiplayer", Judge(retailMp.c_str(), kOurs).verdict, V::kNoJoinLink);
    Expect("empty line", Judge(L"", kOurs).verdict, V::kNoJoinLink);
    Expect("null line", Judge(nullptr, kOurs).verdict, V::kNoJoinLink);
    const std::wstring quotedServer = vu + L"\"-server\" " + L"vu://join/" + kOurs;
    Expect("a quoted -server is still -server", Judge(quotedServer.c_str(), kOurs).verdict, V::kServerProcess);
    const std::wstring serverish = vu + L"-serverInstancePath x vu://join/" + kOurs;
    Expect("-serverInstancePath is not -server", Judge(serverish.c_str(), kOurs).verdict, V::kOurServer);

    // 4  the password is never kept
    const together::Judgement j = Judge(join.c_str(), kOurs);
    Check("guid read without dashes", j.guid == L"0123abcd456789ef0123456789abcdef");
    Check("password not in the judgement", j.guid.find(L"s3cret") == std::wstring::npos);

    // 5  the game base: bf3.exe's module when there is one, else the program's
    static_assert(gamebase::Pick(0x400000, 0x400000) == 0x400000);
    static_assert(gamebase::Pick(0, 0x400000) == 0x400000);
    static_assert(gamebase::Pick(0x400000, 0x1000000) == 0x400000);
    static_assert(gamebase::Pick(0, 0x1000000) == 0x1000000);
    Check("this test program isn't bf3.exe: the program's base", gamebase::Base() == reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));

    // 6  the together policy: everything in the campaign; never the advantages, the campaign server's writes or its scripts on a server
    {
        using togetherpolicy::Allowed;
        using F = togetherpolicy::Feature;
        using M = togetherpolicy::Mode;
        bool campaignAll = true;
        for (int i = 0; i < static_cast<int>(F::kCount); ++i)
            campaignAll = campaignAll && Allowed(static_cast<F>(i), M::kCampaign);
        Check("campaign: every feature as before", campaignAll);
        const F never[] = {F::kGodMode, F::kBulletSpeed, F::kRecoilData, F::kAmmoByHand, F::kPickupsByHand, F::kUsePointServer,
                           F::kServerSoldiers, F::kQte, F::kFrameMemory, F::kFootsteps, F::kMarkers, F::kCampaignKnife,
                           F::kGrenadesByHand, F::kVanKnock, F::kCampaignGuns};
        bool noneOn = true;
        for (F f : never)
            noneOn = noneOn && !Allowed(f, M::kTogether);
        Check("together: god mode, bullet speed, recoil data, server writes, campaign scripts, frame memory, the original's own knife, grenade, van and untried guns off",
              noneOn);
        const F always[] = {F::kRecoilDrawn, F::kUsePointKey, F::kLookAngles, F::kWeaponCamera, F::kHands, F::kHeadMove, F::kEyeViews,
                            F::kScope, F::kEffects};
        bool allOn = true;
        for (F f : always)
            allOn = allOn && Allowed(f, M::kTogether);
        Check("together: the local and synced features on", allOn);
        static_assert(togetherpolicy::KindOf(F::kGodMode) == togetherpolicy::Kind::kOff);
        static_assert(togetherpolicy::KindOf(F::kBulletSpeed) == togetherpolicy::Kind::kOff);
        static_assert(togetherpolicy::KindOf(F::kAmmoByHand) == togetherpolicy::Kind::kAuthority);

        // 7  the process's mode: the campaign until set, and On() follows it
        Check("the mode starts as the campaign", togetherpolicy::Current() == M::kCampaign);
        Check("campaign: god mode on", togetherpolicy::On(F::kGodMode));
        togetherpolicy::SetMode(M::kTogether);
        Check("together: god mode off", !togetherpolicy::On(F::kGodMode));
        Check("together: the server's soldier off", !togetherpolicy::On(F::kServerSoldiers));
        Check("together: the eyes on", togetherpolicy::On(F::kEyeViews));
        Check("together: bullet speed is the game's own", bulletspeed::Factor(1.5f) == 1.0f);
        togetherpolicy::SetMode(M::kCampaign);
        Check("campaign again: bullet speed as asked", bulletspeed::Factor(1.5f) == 1.5f);
    }

    std::printf("togethertest: %d of %d checks passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
