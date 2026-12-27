#include "sounds.h"

#include <windows.h>
#include <audiopolicy.h>
#include <mmdeviceapi.h>
#include <xaudio2.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "gearrules.h"
#include "handlevels.h"
#include "log.h"
#include "soundmake.h"
#include "soundroute.h"
#include "soundsdir.h"
#include "soundtable.h"
#include "soundwait.h"
#include "togetherpolicy.h"

namespace {

struct Clip {
    WAVEFORMATEX format{};
    std::shared_ptr<std::vector<BYTE>> data;  // kept by each voice playing it, past a reload
    FILETIME written{};
    handlevels::Level level;  // measured as it's loaded
    bool said = false;        // its first play's line
};

struct Voice {
    IXAudio2SourceVoice* voice;
    std::shared_ptr<std::vector<BYTE>> data;
};

// An output as Windows names it: its id and its name ("Headphones (Oculus Virtual Audio Device)").
struct Output {
    std::wstring id;
    std::string name;
};

// What the sounds' thread is asked: a clip played (where: pan), or only read ahead of its first play (Preload).
struct Asked {
    std::string name;
    float pan = 0.0f, gain = 1.0f, pitch = 1.0f;
    bool play = true;
    double at = 0.0;  // when (NowMs)
    handlesound::Part part = handlesound::Part::kWhole;
    float from = 0.0f, seconds = 0.0f;  // (PlayPart's: seconds 0, all of it)
};

std::mutex g_mutex;  // the queue
std::condition_variable g_wake;
std::deque<Asked> g_queue;  // what to play, and where
std::atomic<bool> g_made{false};  // clips were made since the thread last looked (soundmake; set without the queue's lock, which the frames take too)
std::atomic<float> g_leverGain{1.0f};      // SetLeverGain
std::atomic<float> g_dryGain{1.0f};        // SetDryGain
std::atomic<float> g_volume{1.0f};         // "handsounds": all of them, and whether each is turned up to its kind's level (handlevels.h)
std::atomic<bool> g_levelled{true};
std::atomic<float> g_gameGain{1.0f};       // the game's own sound volume, as the player set it (ReadProfile)
std::atomic<ULONGLONG> g_askedAt{0};       // SincePlay
std::atomic<void (*)(const char*)> g_say{nullptr};  // the launch report's line (Begin)
// The rest is the sounds' thread's own.
IXAudio2* g_audio = nullptr;
IXAudio2MasteringVoice* g_master = nullptr;
IMMDeviceEnumerator* g_enumerator = nullptr;
UINT32 g_outputs = 2;
std::wstring g_device;     // the output the sounds play on (its id); empty: XAudio2's own default
std::string g_deviceName;  // ... as it's said
soundroute::Route g_route;  // on which output, when it looks where the game plays, and when a start that failed is tried again
soundroute::Dropped g_dropped;  // (g_mutex)
double g_playedAt = -1e12; // when a sound was last asked for (NowMs)
int g_failures = 0;
int g_said = 0;            // the launch report's lines said
std::map<std::string, Clip> g_clips;
std::vector<Voice> g_voices;  // playing or done, destroyed once done
soundwait::Waiting<Asked> g_waiting;  // asked for, their clips still being made
IXAudio2SourceVoice* g_checked = nullptr;  // one of the first plays, looked at again 60 ms on (CheckPlay)
std::string g_checkedName;
double g_checkAt = 0.0;

// XAudio2's word that its output went away (unplugged, a headset's link dropped): the sounds start again.
struct Engine : IXAudio2EngineCallback {
    std::atomic<bool> lost{false};
    void STDMETHODCALLTYPE OnProcessingPassStart() override {}
    void STDMETHODCALLTYPE OnProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnCriticalError(HRESULT) override { lost = true; }
} g_engine;

double NowMs() {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return static_cast<double>(t.QuadPart) * 1000.0 / static_cast<double>(f.QuadPart);
}

std::wstring ModFolder() {
    wchar_t path[MAX_PATH];
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&ModFolder), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    std::wstring p = path;
    p.resize(p.find_last_of(L'\\') + 1);
    return p;
}

// build\sounds, the mod's own folder of clips (soundsdir.h: the Windows user's own, %LOCALAPPDATA%\BF3 VR\sounds, is the other).
std::wstring ModSounds() { return ModFolder() + L"sounds"; }

// The clip's file: build\sounds's, else the user folder's, whichever holds it (soundsdir::FindQuick: Windows' file records alone, no file opened,
// as this is asked at a play); build\sounds's when neither does.
std::wstring ClipPath(const char* name) {
    const std::wstring found = soundsdir::FindQuick(ModSounds(), name);
    return found.empty() ? soundsdir::ClipFile(ModSounds(), name) : found;
}

std::string Utf8(const wchar_t* text) {
    std::string out;
    const int n = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (n > 1) {
        out.resize(n - 1);
        WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), n, nullptr, nullptr);
    }
    return out;
}

// A plain PCM wave file (what capture cut writes).
bool Load(const std::wstring& path, Clip& clip) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"rb") || !f)
        return false;
    std::vector<BYTE> all;
    BYTE buffer[65536];
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0)
        all.insert(all.end(), buffer, buffer + n);
    fclose(f);
    if (all.size() < 12 || std::memcmp(all.data(), "RIFF", 4) || std::memcmp(all.data() + 8, "WAVE", 4))
        return false;
    bool haveFormat = false;
    for (size_t at = 12; at + 8 <= all.size();) {
        DWORD size = 0;
        std::memcpy(&size, all.data() + at + 4, 4);
        size = static_cast<DWORD>(std::min<size_t>(size, all.size() - (at + 8)));
        if (!std::memcmp(all.data() + at, "fmt ", 4) && size >= 16) {
            std::memcpy(&clip.format, all.data() + at + 8, 16);
            clip.format.cbSize = 0;
            haveFormat = clip.format.wFormatTag == WAVE_FORMAT_PCM;
        } else if (!std::memcmp(all.data() + at, "data", 4) && haveFormat) {
            clip.data = std::make_shared<std::vector<BYTE>>(all.data() + at + 8, all.data() + at + 8 + size);
            return !clip.data->empty();
        }
        at += 8 + size + (size & 1);
    }
    return false;
}

std::string NameOf(IMMDevice* device) {
    // PKEY_Device_FriendlyName.
    static const PROPERTYKEY kName = {{0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 14};
    std::string name;
    IPropertyStore* props = nullptr;
    if (FAILED(device->OpenPropertyStore(STGM_READ, &props)))
        return name;
    PROPVARIANT v;
    PropVariantInit(&v);
    if (SUCCEEDED(props->GetValue(kName, &v)) && v.vt == VT_LPWSTR && v.pwszVal)
        name = Utf8(v.pwszVal);
    PropVariantClear(&v);
    props->Release();
    return name;
}

// Windows' default output for games and media (eConsole).
Output DefaultOutput() {
    Output out;
    IMMDevice* endpoint = nullptr;
    LPWSTR id = nullptr;
    if (g_enumerator && SUCCEEDED(g_enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &endpoint)) &&
        SUCCEEDED(endpoint->GetId(&id))) {
        out.id = id;
        CoTaskMemFree(id);
        out.name = NameOf(endpoint);
    }
    if (endpoint)
        endpoint->Release();
    return out;
}

// Where the game plays: the outputs with this process's sound running on them (the game's, and once they play the mod's
// own sounds'), Windows' default output for games first among them. (The mod's sounds went to Windows' default output for
// games as it was at their first play; where the game played elsewhere they weren't heard: a Quest player's video,
// 2026-11-17.)
std::vector<Output> Playing(const std::wstring& defaultId, std::vector<std::wstring>* there = nullptr) {
    std::vector<Output> found;
    IMMDeviceCollection* list = nullptr;
    if (!g_enumerator || FAILED(g_enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &list)))
        return found;
    UINT count = 0;
    list->GetCount(&count);
    const DWORD self = GetCurrentProcessId();
    for (UINT i = 0; i < count; ++i) {
        IMMDevice* device = nullptr;
        if (FAILED(list->Item(i, &device)))
            continue;
        bool ours = false;
        IAudioSessionManager2* manager = nullptr;
        IAudioSessionEnumerator* sessions = nullptr;
        if (SUCCEEDED(device->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr,
                                       reinterpret_cast<void**>(&manager))) &&
            SUCCEEDED(manager->GetSessionEnumerator(&sessions))) {
            int n = 0;
            sessions->GetCount(&n);
            for (int k = 0; k < n && !ours; ++k) {
                IAudioSessionControl* session = nullptr;
                if (FAILED(sessions->GetSession(k, &session)))
                    continue;
                AudioSessionState state = AudioSessionStateInactive;
                IAudioSessionControl2* session2 = nullptr;
                if (SUCCEEDED(session->GetState(&state)) && state == AudioSessionStateActive &&
                    SUCCEEDED(session->QueryInterface(__uuidof(IAudioSessionControl2),
                                                      reinterpret_cast<void**>(&session2)))) {
                    DWORD pid = 0;
                    ours = session2->GetProcessId(&pid) == S_OK && pid == self;
                    session2->Release();
                }
                session->Release();
            }
        }
        if (sessions)
            sessions->Release();
        if (manager)
            manager->Release();
        LPWSTR id = nullptr;
        if ((ours || there) && SUCCEEDED(device->GetId(&id))) {
            Output out{id, ours ? NameOf(device) : std::string()};
            CoTaskMemFree(id);
            if (there)
                there->push_back(out.id);
            if (ours && out.id == defaultId)
                found.insert(found.begin(), std::move(out));
            else if (ours)
                found.push_back(std::move(out));
        }
        device->Release();
    }
    list->Release();
    return found;
}

std::string Shown(const Output& o) { return o.name.empty() ? std::string("an output with no name") : o.name; }

// The sounds' output let go (the voices, the engine): the next play, or the next look, starts them again.
void Stop() {
    for (Voice& v : g_voices)
        v.voice->DestroyVoice();
    g_voices.clear();
    g_checked = nullptr;
    if (g_master) {
        g_master->DestroyVoice();
        g_master = nullptr;
    }
    if (g_audio) {
        g_audio->UnregisterForCallbacks(&g_engine);
        g_audio->Release();
        g_audio = nullptr;
    }
    g_engine.lost = false;
}

// On the sounds' own thread, which has COM (XAudio2 finds the output through it) in the
// multithreaded model: on a game thread, whatever model the game chose there, the voices started
// but nothing was heard (2026-10-30). On `want`, or else where the game plays, or else Windows'
// default output for games (the game's sound not found).
bool Start(const Output* want = nullptr, bool game = true) {
    if (g_audio)
        return true;
    if (!g_route.MayStart(NowMs()))
        return false;  // tried again 10 s after it failed
    auto failed = [](const char* what, HRESULT hr) {
        if (++g_failures <= 3)
            Log("Sounds: %s (%08lX)%s", what, static_cast<unsigned long>(hr), g_failures == 3 ? "; not logged again" : "");
        g_route.Failed(NowMs());
        return false;
    };
    HRESULT hr = XAudio2Create(&g_audio, 0, XAUDIO2_DEFAULT_PROCESSOR);
    if (FAILED(hr)) {
        g_audio = nullptr;
        return failed("XAudio2 didn't start", hr);
    }
    Output where;
    const char* why = "XAudio2's default output";
    if (want) {
        where = *want;
        why = game ? "where the game plays" : "Windows' default output for games (the game's own sound not found)";
    } else {
        const Output fallback = DefaultOutput();
        const std::vector<Output> playing = Playing(fallback.id);
        if (!playing.empty()) {
            where = playing.front();
            why = "where the game plays";
        } else if (game = false; !fallback.id.empty()) {
            where = fallback;
            why = "Windows' default output for games (the game's own sound not found)";
        }
    }
    hr = g_audio->CreateMasteringVoice(&g_master, XAUDIO2_DEFAULT_CHANNELS, XAUDIO2_DEFAULT_SAMPLERATE, 0,
                                       where.id.empty() ? nullptr : where.id.c_str());
    if (FAILED(hr)) {
        g_audio->Release();
        g_audio = nullptr;
        return failed("no output for XAudio2", hr);
    }
    g_engine.lost = false;
    g_audio->RegisterForCallbacks(&g_engine);
    g_device = where.id;
    g_route.Started(NowMs(), where.id, game);
    XAUDIO2_VOICE_DETAILS details{};
    g_master->GetVoiceDetails(&details);
    g_outputs = details.InputChannels;
    g_failures = 0;
    const std::string on = where.id.empty() ? std::string(why) : Shown(where) + ", " + why;
    g_deviceName = where.id.empty() ? std::string(why) : Shown(where);
    Log("Sounds: ready (%u output channels, %u Hz) on %s", g_outputs, details.InputSampleRate, on.c_str());
    if (auto say = g_say.load(); say && g_said < 4) {
        ++g_said;
        char line[512];
        std::snprintf(line, sizeof(line), "the mod's sounds play on %s", on.c_str());
        say(line);
    }
    soundmake::OnOutput(g_deviceName.c_str());
    return true;
}

// Now and then, between plays (soundroute.h: Due): before the sounds first play (from Begin), they start as soon as the game's own sound is
// found, or after a minute on Windows' default output for games, so the launch report says where; after, they follow the game's sound to
// another output, and start again if theirs went away.
void Follow() {
    if (g_audio && g_engine.lost) {
        Log("Sounds: their output went away (XAudio2's critical error): started again");
        Stop();
        g_route.Lost(NowMs());
    }
    if (!g_route.Due(NowMs(), g_playedAt))
        return;
    const Output fallback = DefaultOutput();
    soundroute::Outputs found;
    const std::vector<Output> playing = Playing(fallback.id, &found.there);
    for (const Output& o : playing)
        found.heard.push_back(o.id);
    found.fallback = fallback.id;
    const soundroute::Step step = g_route.Seen(NowMs(), found);
    if (step.lost) {
        Log("Sounds: their output (%s) isn't there any more", g_deviceName.c_str());
        Stop();
    }
    if (step.what == soundroute::What::kStay)
        return;
    Output to = fallback;
    for (const Output& o : playing)
        if (o.id == step.to)
            to = o;
    if (step.what == soundroute::What::kMove) {
        Log("Sounds: %s %s: the mod's sounds move there", step.game ? "the game plays on" : "Windows' default output for games is now", Shown(to).c_str());
        Stop();
    }
    Start(&to, step.game);
}

void Measure(Clip& clip) {
    if (clip.format.nChannels == 1 && clip.format.wBitsPerSample == 16)
        clip.level = handlevels::Measure(reinterpret_cast<const int16_t*>(clip.data->data()), clip.data->size() / 2, static_cast<int>(clip.format.nSamplesPerSec));
}

// The clip's sound (g_clips), read from its file if it hasn't been or its file was written since; null: none to be had. ahead: read before its first
// play (Preload), said with the time the read took.
Clip* Loaded(const char* name, bool ahead) {
    if (const std::shared_ptr<std::vector<BYTE>> made = soundmake::Get(name)) {  // (made inside the mod: from memory)
        Clip& clip = g_clips[name];
        if (clip.data != made)
            clip = Clip{{WAVE_FORMAT_PCM, 1, 48000, 96000, 2, 16, 0}, made, {}}, Measure(clip);
        return &clip;
    }
    if (soundmake::Known(name)) {
        soundmake::Ask(name);  // (still coming: next)
        return nullptr;
    }
    const std::wstring path = ClipPath(name);
    WIN32_FILE_ATTRIBUTE_DATA info;
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &info))
        return nullptr;
    Clip& clip = g_clips[name];
    if (CompareFileTime(&info.ftLastWriteTime, &clip.written) != 0) {
        LARGE_INTEGER began{};
        QueryPerformanceCounter(&began);
        clip = Clip{};
        if (!Load(path, clip)) {
            Log("Sounds: %s.wav can't be read (16-bit PCM wanted)", name);
            return nullptr;
        }
        clip.written = info.ftLastWriteTime;
        Measure(clip);
        const double seconds = static_cast<double>(clip.data->size()) / clip.format.nAvgBytesPerSec;
        if (ahead) {
            LARGE_INTEGER ended{}, frequency{};
            QueryPerformanceCounter(&ended);
            QueryPerformanceFrequency(&frequency);
            Log("Sounds: %s.wav read ahead of its first play, %.2f s (%.1f ms)", name, seconds,
                static_cast<double>(ended.QuadPart - began.QuadPart) * 1000.0 / static_cast<double>(frequency.QuadPart));
        } else {
            Log("Sounds: %s.wav loaded, %.2f s", name, seconds);
        }
    }
    return &clip;
}

// One of the first few plays, 60 ms on: is the engine running it? (In the game nothing was heard, 2026-10-30.) Looked at as the thread next wakes: until
// 2026-12-22 the thread slept through the 60 ms, and the next sound with it.
void CheckPlay() {
    if (!g_checked || NowMs() < g_checkAt)
        return;
    XAUDIO2_VOICE_STATE state{};
    g_checked->GetState(&state);
    XAUDIO2_PERFORMANCE_DATA perf{};
    g_audio->GetPerformanceData(&perf);
    Log("Sounds: %s after 60 ms: %llu samples played, %u voices active, latency %u samples, %u glitches", g_checkedName.c_str(),
        static_cast<unsigned long long>(state.SamplesPlayed), perf.ActiveSourceVoiceCount, perf.CurrentLatencyInSamples, perf.GlitchesSinceEngineStarted);
    g_checked = nullptr;
}

// A clip played: all of it, or a part (handlesound.h: PlayHandle's).
void PlayNow(const char* name, float pan, float gain, float pitch, handlesound::Part part, float from = 0.0f, float seconds = 0.0f) {
    if (g_audio && g_engine.lost) {
        Log("Sounds: their output went away (XAudio2's critical error): started again");
        Stop();
        g_route.Lost(NowMs());
    }
    if (!Start())
        return;
    // Done voices go first.
    for (auto it = g_voices.begin(); it != g_voices.end();) {
        XAUDIO2_VOICE_STATE state{};
        it->voice->GetState(&state);
        if (state.BuffersQueued == 0) {
            if (it->voice == g_checked)
                g_checkAt = 0.0, CheckPlay();
            it->voice->DestroyVoice();
            it = g_voices.erase(it);
        } else {
            ++it;
        }
    }
    Clip* const loaded = Loaded(name, false);
    if (!loaded)
        return;
    Clip& clip = *loaded;
    if (!clip.data || clip.data->empty())
        return;
    if (g_voices.size() > 16) {
        std::lock_guard lock(g_mutex);
        g_dropped.Voices();
        return;
    }
    std::shared_ptr<std::vector<BYTE>> data = clip.data;
    if (part != handlesound::Part::kWhole) {
        const std::vector<int16_t> cut = handlesound::Samples(reinterpret_cast<const int16_t*>(data->data()), static_cast<int>(data->size() / (sizeof(int16_t) * std::max<int>(clip.format.nChannels, 1))),
                                                              clip.format.nChannels, static_cast<int>(clip.format.nSamplesPerSec), part);
        if (cut.empty())
            return;  // (nothing before its hit)
        const BYTE* const bytes = reinterpret_cast<const BYTE*>(cut.data());
        data = std::make_shared<std::vector<BYTE>>(bytes, bytes + cut.size() * sizeof(int16_t));
    }
    if (seconds > 0.0f) {  // (PlayPart's: a piece of it)
        const size_t channels = std::max<size_t>(clip.format.nChannels, 1), frames = data->size() / (sizeof(int16_t) * channels), rate = clip.format.nSamplesPerSec;
        const size_t first = std::min(frames, static_cast<size_t>(std::max(from, 0.0f) * static_cast<float>(rate))), many = std::min(frames - first, static_cast<size_t>(seconds * static_cast<float>(rate)));
        if (!many)
            return;
        const int16_t* const all = reinterpret_cast<const int16_t*>(data->data()) + first * channels;
        std::vector<int16_t> piece(all, all + many * channels);
        const size_t fade = std::min(many, rate / 25);
        for (size_t i = 0; i < fade; ++i)
            for (size_t c = 0; c < channels; ++c) {
                int16_t& s = piece[(many - 1 - i) * channels + c];
                s = static_cast<int16_t>(static_cast<float>(s) * static_cast<float>(i) / static_cast<float>(fade));
            }
        const BYTE* const bytes = reinterpret_cast<const BYTE*>(piece.data());
        data = std::make_shared<std::vector<BYTE>>(bytes, bytes + piece.size() * sizeof(int16_t));
    }
    IXAudio2SourceVoice* voice = nullptr;
    if (HRESULT hr = g_audio->CreateSourceVoice(&voice, &clip.format); FAILED(hr)) {
        Log("Sounds: %s can't play (%08lX)", name, static_cast<unsigned long>(hr));
        return;
    }
    // Equal-power pan of the clip (mono or each channel the same) between the first two outputs,
    // as loud in the middle as the game played it (the clip is its two channels averaged).
    const float angle = (std::clamp(pan, -1.0f, 1.0f) + 1.0f) * 0.25f * 3.14159265f;
    constexpr float kMiddle = 1.41421356f;
    const UINT32 inputs = clip.format.nChannels;
    std::vector<float> matrix(inputs * g_outputs, 0.0f);
    for (UINT32 i = 0; i < inputs; ++i) {
        matrix[0 * inputs + i] = kMiddle * std::cos(angle) / inputs;
        if (g_outputs > 1)
            matrix[1 * inputs + i] = kMiddle * std::sin(angle) / inputs;
    }
    voice->SetOutputMatrix(g_master, inputs, g_outputs, matrix.data());
    const double lift = g_levelled.load(std::memory_order_relaxed) ? handlevels::LiftDb(name, clip.level, g_dryGain.load(std::memory_order_relaxed) < 1.0f || !std::strcmp(name, "dry"), soundmake::Loudest(name)) : 0.0;
    const float volume = g_volume.load(std::memory_order_relaxed), game = g_gameGain.load(std::memory_order_relaxed), own = gain;
    if (gain *= handlevels::Gain(lift) * volume * game; gain != 1.0f)
        voice->SetVolume(gain);
    if (pitch != 1.0f)
        voice->SetFrequencyRatio(pitch);
    XAUDIO2_BUFFER buffer{};
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.AudioBytes = static_cast<UINT32>(data->size());
    buffer.pAudioData = data->data();
    if (FAILED(voice->SubmitSourceBuffer(&buffer)) || FAILED(voice->Start())) {
        Log("Sounds: %s didn't start", name);
        voice->DestroyVoice();
        return;
    }
    g_voices.push_back({voice, data});
    if (!clip.said) {
        clip.said = true;
        const int row = soundtable::Find(name);
        Log("Sounds: %s first played on %s: %s, its loudest 50 ms at %.1f dB, turned up %.1f dB, asked at x%.2f, handsounds x%.2f, the game's own volume x%.2f", name, g_deviceName.c_str(),
            row < 0 ? "a file" : soundtable::At(row).borrowed ? "borrowed from another gun" : "the game's own", clip.level.loudest, lift, own, volume, game);
    }
    static int s_checks = 6;
    if (s_checks > 0 && !g_checked) {
        --s_checks;
        g_checked = voice, g_checkedName = name, g_checkAt = NowMs() + 60.0;
    }
}

// The sounds' thread: plays what Play asked for, in order (a clip Preload asked for read, nothing played); between plays it keeps them where the game
// plays.
void Worker() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
                     reinterpret_cast<void**>(&g_enumerator));
    g_route.Begin(NowMs());
    for (;;) {
        Asked next;
        bool asked = false;
        std::string dropped;
        {
            std::unique_lock lock(g_mutex);
            const double now = NowMs(), look = std::clamp(g_route.Left(now), 100.0, 2000.0), most = g_checked ? std::max(1.0, std::min(look, g_checkAt - now)) : look;
            g_wake.wait_for(lock, std::chrono::microseconds(static_cast<long long>(g_waiting.Left(now, most) * 1000.0) + 500), [] { return !g_queue.empty() || g_made; });
            g_made = false;
            asked = !g_queue.empty();
            if (asked) {
                next = std::move(g_queue.front());
                g_queue.pop_front();
            }
            dropped = g_dropped.Line(now);
        }
        if (!dropped.empty())
            Log("%s", dropped.c_str());
        CheckPlay();
        g_waiting.Look(NowMs(), [](const Asked& a) { return sounds::Ready(a.name.c_str()); },
                       [](const Asked& a) { PlayNow(a.name.c_str(), a.pan, a.gain, a.pitch, a.part, a.from, a.seconds); },
                       [](const Asked& a, bool first) {
                           if (first)
                               Log("Sounds: %s was asked for before it was made: not played this time (it's made next)", a.name.c_str());
                       });
        if (asked && next.play)
            g_playedAt = NowMs();
        if (asked && next.play && soundmake::Known(next.name.c_str()) && !soundmake::Ready(next.name.c_str())) {
            soundmake::Ask(next.name.c_str());
            g_waiting.Put(next, next.at);
        } else if (asked && next.play)
            PlayNow(next.name.c_str(), next.pan, next.gain, next.pitch, next.part, next.from, next.seconds);
        else if (asked)
            Loaded(next.name.c_str(), true);
        std::unique_lock lock(g_mutex);
        const bool more = !g_queue.empty();
        lock.unlock();
        if (!more && g_waiting.Empty())
            Follow();
    }
}

void Run() {
    static std::once_flag started;
    std::call_once(started, [] { std::thread(Worker).detach(); });
}

}

namespace sounds {

bool Have(const char* name) { return soundmake::Known(name) || !soundsdir::FindQuick(ModSounds(), name).empty(); }

bool Ready(const char* name) { return soundmake::Known(name) ? soundmake::Ready(name) : !soundsdir::FindQuick(ModSounds(), name).empty(); }

void Play(const char* name, float pan) {
    PlayAt(name, pan, 1.0f, 1.0f);
}

void PlayAt(const char* name, float pan, float gain, float pitch, bool soft) {
    if (gearrules::IsLever(name))
        gain *= g_leverGain.load(std::memory_order_relaxed);
    else if (gearrules::IsDry(name))
        gain *= g_dryGain.load(std::memory_order_relaxed);
    gain = std::isfinite(gain) ? std::clamp(gain, 0.0f, 4.0f) : 1.0f;
    pitch = std::isfinite(pitch) ? std::clamp(pitch, 0.5f, 2.0f) : 1.0f;
    if (gain <= 0.0f)
        return;
    if (!soft)
        g_askedAt.store(GetTickCount64(), std::memory_order_relaxed);
    Run();
    {
        std::lock_guard lock(g_mutex);
        if (g_queue.size() < 16)
            g_queue.push_back({name, pan, gain, pitch, true, NowMs()});
        else
            g_dropped.Queue();
    }
    g_wake.notify_one();
}

void PlayPart(const char* name, float pan, float gain, float pitch, float from, float seconds) {
    if (!name || !(gain > 0.0f) || !(seconds > 0.0f) || !std::isfinite(from) || !std::isfinite(seconds) || !std::isfinite(gain) || !std::isfinite(pitch))
        return;
    Run();
    {
        std::lock_guard lock(g_mutex);
        if (g_queue.size() < 16)
            g_queue.push_back(Asked{name, pan, std::min(gain, 4.0f), std::clamp(pitch, 0.5f, 2.0f), true, NowMs(), handlesound::Part::kWhole, from, seconds});
        else
            g_dropped.Queue();
    }
    g_wake.notify_one();
}

void PlayHandle(const char* name, handlesound::When when) {
    const handlesound::Part part = handlesound::PartOf(when, handlesound::g_on.load(std::memory_order_relaxed));
    const float gain = std::clamp(g_leverGain.load(std::memory_order_relaxed), 0.0f, 4.0f);  // (each a handle's: gearrules::IsLever)
    if (part == handlesound::Part::kNone || gain <= 0.0f)
        return;
    g_askedAt.store(GetTickCount64(), std::memory_order_relaxed);
    Run();
    {
        std::lock_guard lock(g_mutex);
        if (g_queue.size() < 16)
            g_queue.push_back(Asked{name, 0.0f, gain, 1.0f, true, NowMs(), part});
    }
    g_wake.notify_one();
}

void Preload(const char* name) {
    if (!name || !*name)
        return;
    Run();
    {
        std::lock_guard lock(g_mutex);
        if (g_queue.size() < 16)
            g_queue.push_back(Asked{name, 0.0f, 1.0f, 1.0f, false});
    }
    g_wake.notify_one();
}

void SetLeverGain(float gain) {
    g_leverGain.store(std::isfinite(gain) ? gain : 1.0f, std::memory_order_relaxed);
}

void SetDryGain(float gain) {
    g_dryGain.store(std::isfinite(gain) ? gain : 1.0f, std::memory_order_relaxed);
}

unsigned long long SincePlay() {
    const ULONGLONG at = g_askedAt.load(std::memory_order_relaxed);
    return at ? GetTickCount64() - at : ~0ULL;
}

void Begin(void (*say)(const char*)) {
    g_say = say;
    Run();
}

void ReadWords(char* text) {
    soundmake::ReadWords(text);
    const handlevels::Words w = handlevels::ReadWords(text);
    if (g_volume.exchange(w.volume) != w.volume | g_levelled.exchange(w.levelled) != w.levelled)
        Log("Sounds: weapon.txt handsounds: all of the mod's at x%.2f, %s", w.volume, w.levelled ? "each turned up to its kind's level" : "none turned up (as before 2026-12-22)");
}

void ReadProfile(const char* text, size_t size) {
    static std::atomic<float> s_said{-2.0f};
    const float v = handlevels::GameVolume(text, size);
    if (v >= 0.0f && s_said.exchange(v) != v)
        Log("Sounds: the game's own sound volume is %.2f in its settings (GstAudio.Volume): the mod's sounds play at x%.2f by it (weapon.txt handsounds comes on top)", v, handlevels::GameGain(v));
    if (v >= 0.0f)  // (not in the text, or the file being written: as it was)
        g_gameGain.store(handlevels::GameGain(v), std::memory_order_relaxed);
}

int Count() {
    if (soundmake::Inside())
        return soundmake::Count();
    std::vector<std::string> names = soundsdir::WholeIn(ModSounds());
    const std::wstring user = soundsdir::UserFolder();
    if (!user.empty() && soundsdir::Lower(soundsdir::Full(user)) != soundsdir::Lower(soundsdir::Full(ModSounds())))
        for (const std::string& n : soundsdir::WholeIn(user))
            if (std::find(names.begin(), names.end(), n) == names.end())
                names.push_back(n);
    return static_cast<int>(names.size());
}

}

namespace sounds {

void MakeMissing(void (*line)(const char*), void (*warn)(const char*), const wchar_t* gameDir) {
    std::wstring game;
    if (gameDir) {
        game = gameDir;
    } else {
        wchar_t path[MAX_PATH];
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        game = path;
        game.resize(game.find_last_of(L'\\'));
        // A VU client runs from VU's own folder (vu.exe): the game's files are where EA installed Battlefield 3.
        if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether) {
            wchar_t dir[MAX_PATH] = {};
            DWORD size = sizeof(dir);
            if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\EA Games\\Battlefield 3", L"Install Dir", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6432KEY,
                             nullptr, dir, &size) == ERROR_SUCCESS && dir[0]) {
                game = dir;
                while (!game.empty() && (game.back() == L'\\' || game.back() == L'/'))
                    game.pop_back();
            }
        }
    }
    // Made inside the mod, by a thread of its own (soundmake.h): no other program is started for them, and there's no other way.
    soundmake::Setup setup;
    setup.game = game, setup.mod = ModFolder();
    setup.mod.pop_back();
    setup.line = line, setup.warn = warn, setup.log = [](const char* text) { Log("%s", text); };
    // (Called on the maker's thread, below normal priority: never holding the queue's lock, or a frame that plays a sound could wait for it. A wake missed
    // between the look and the wait: the thread looks again by itself, within the 80 ms while a sound waits for its clip.)
    setup.made = [] {
        g_made = true;
        g_wake.notify_one();
    };
    soundmake::Begin(setup);
}

bool PartsMaking() {
    return soundmake::PartsMaking();
}

}
