// OS to libraries:
//   Windows : waveOut             link: winmm   (MSVC links it automatically)
//   Linux   : ALSA                link: -lasound -lpthread   (needs libasound2-dev)
//   macOS   : CoreAudio AudioUnit link: -framework AudioToolbox -framework CoreAudio
//
// Thread safe
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#include <cstdio>
#include <cmath>
#include <atomic>

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>

#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif

#elif defined(__APPLE__)

#include <AudioToolbox/AudioToolbox.h>
#include <pthread.h>

#elif defined(__linux__)

#include <alsa/asoundlib.h>
#include <pthread.h>
#include <unistd.h>

#endif


// CONFIG

#ifndef AUDIO_SAMPLE_RATE
#define AUDIO_SAMPLE_RATE 48000        // device rate; sounds are resampled to it
#endif

#ifndef AUDIO_MAX_VOICES
#define AUDIO_MAX_VOICES 32            // sounds playing at the same time
#endif

#ifndef AUDIO_PERIOD_FRAMES
#define AUDIO_PERIOD_FRAMES 512        // frames mixed per chunk (~10.7 ms)
#endif

#ifndef AUDIO_WINDOWS_BUFFERS
#define AUDIO_WINDOWS_BUFFERS 6        // waveOut queue depth (~64 ms latency)
#endif

#ifndef AUDIO_LINUX_LATENCY_US
#define AUDIO_LINUX_LATENCY_US 40000   // ALSA buffer latency
#endif

static_assert(AUDIO_MAX_VOICES > 0 && AUDIO_MAX_VOICES <= 256,
              "voice ids keep the slot index in 8 bits");

// Waveforms for createToneSound.
enum AudioWaveform : int
{
    AUDIO_WAVE_SINE     = 0,
    AUDIO_WAVE_SQUARE   = 1,
    AUDIO_WAVE_SAW      = 2,
    AUDIO_WAVE_TRIANGLE = 3,
    AUDIO_WAVE_NOISE    = 4
};


// LOCKS
//
// g_audMixLock protects voices, sounds in use and the master volume.
// g_audDeviceLock serializes initAudio / shutdownAudio (never held by the
// audio thread, so shutdown can join it safely).

#ifdef _WIN32

static SRWLOCK g_audMixLock = SRWLOCK_INIT;
static SRWLOCK g_audDeviceLock = SRWLOCK_INIT;

static void audLock(SRWLOCK* l)   { AcquireSRWLockExclusive(l); }
static void audUnlock(SRWLOCK* l) { ReleaseSRWLockExclusive(l); }

#else

static pthread_mutex_t g_audMixLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_audDeviceLock = PTHREAD_MUTEX_INITIALIZER;

static void audLock(pthread_mutex_t* l)   { pthread_mutex_lock(l); }
static void audUnlock(pthread_mutex_t* l) { pthread_mutex_unlock(l); }

#endif


// SOUNDS AND VOICES

struct AudioSound
{
    int16_t* samples;    // interleaved, 'channel' samples per frame
    uint32_t frames;     // always greater than 0
    uint32_t channels;   // 1 or 2
    uint32_t rate;       // source sample rate
};

struct AudioVoice
{
    AudioSound* sound;   // nullptr = free slot
    double position;     // current source frame (fractional)
    double step;         // source frames per device frame at pitch 1
    float volume;        // 0.0 to 4.0
    float pan;           // -1.0 (left) .. +1.0 (right)
    float pitch;         // 0.1 to 4.0 (also changes speed)
    bool loop;
    bool paused;
    uint32_t generation; // 1 to 0xFFFFF, makes stale voice ids harmless
};

static AudioVoice g_voices[AUDIO_MAX_VOICES] = {};
static float g_masterVolume = 1.0f;

static std::atomic<bool> g_audQuit(false);
static bool g_audioOpen = false;

// id = generation << 8 | slot.
// zero means no voice.
static int audVoiceId(int slot)
{
    return static_cast<int>((g_voices[slot].generation << 8) |
                            static_cast<uint32_t>(slot));
}

// Caller holds g_audMixLock.
static AudioVoice* audFindVoice(int id)
{
    if (id <= 0)
        return nullptr;

    const int slot = id & 0xFF;
    const uint32_t generation = static_cast<uint32_t>(id) >> 8;

    if (slot >= AUDIO_MAX_VOICES)
        return nullptr;

    AudioVoice* v = &g_voices[slot];

    if (!v->sound || v->generation != generation)
        return nullptr;

    return v;
}

static float audClampF(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static float audPercent(int value, float lo, float hi)
{
    return audClampF(static_cast<float>(value) / 100.0f, lo, hi);
}

// Adds one voice into the float stereo mix. Caller holds g_audMixLock.
static void audMixVoice(AudioVoice* v, float* mix, uint32_t count)
{
    const AudioSound* snd = v->sound;
    const int16_t* data = snd->samples;
    const uint32_t frames = snd->frames;
    const double total = static_cast<double>(frames);

    const float gain = v->volume / 32768.0f;
    const float gainL = gain * (v->pan > 0.0f ? 1.0f - v->pan : 1.0f);
    const float gainR = gain * (v->pan < 0.0f ? 1.0f + v->pan : 1.0f);

    const double step = v->step * v->pitch;
    double pos = v->position;

    for (uint32_t i = 0; i < count; ++i)
    {
        if (pos >= total)
        {
            if (!v->loop)
            {
                v->sound = nullptr;   // finished: free the slot
                return;
            }

            pos = std::fmod(pos, total);
        }

        const uint32_t i0 = static_cast<uint32_t>(pos);
        uint32_t i1 = i0 + 1;

        if (i1 >= frames)
            i1 = v->loop ? 0 : i0;

        const float frac = static_cast<float>(pos - i0);

        if (snd->channels == 1)
        {
            const float a = data[i0];
            const float s = a + (data[i1] - a) * frac;

            mix[2 * i]     += s * gainL;
            mix[2 * i + 1] += s * gainR;
        }
        else
        {
            const float l0 = data[2 * i0];
            const float r0 = data[2 * i0 + 1];

            mix[2 * i]     += (l0 + (data[2 * i1] - l0) * frac) * gainL;
            mix[2 * i + 1] += (r0 + (data[2 * i1 + 1] - r0) * frac) * gainR;
        }

        pos += step;
    }

    v->position = pos;
}

// Produces 'frames' frames of interleaved 16-bit stereo. 
// Called by the device thread / callback.
static void audMix(int16_t* out, uint32_t frames)
{
    float mix[AUDIO_PERIOD_FRAMES * 2];

    while (frames > 0)
    {
        const uint32_t n =
            frames > AUDIO_PERIOD_FRAMES ? AUDIO_PERIOD_FRAMES : frames;

        std::memset(mix, 0, sizeof(float) * n * 2);

        audLock(&g_audMixLock);

        for (int v = 0; v < AUDIO_MAX_VOICES; ++v)
        {
            if (g_voices[v].sound && !g_voices[v].paused)
                audMixVoice(&g_voices[v], mix, n);
        }

        const float master = g_masterVolume;

        audUnlock(&g_audMixLock);

        for (uint32_t i = 0; i < n * 2; ++i)
        {
            const float s = audClampF(mix[i] * master, -1.0f, 1.0f);
            out[i] = static_cast<int16_t>(std::lrint(s * 32767.0f));
        }

        out += n * 2;
        frames -= n;
    }
}


// WINDOWS (waveOut)

#ifdef _WIN32

static HWAVEOUT g_waveOut = nullptr;
static HANDLE g_waveEvent = nullptr;
static HANDLE g_waveThread = nullptr;
static int16_t* g_waveMemory = nullptr;
static WAVEHDR g_waveHeaders[AUDIO_WINDOWS_BUFFERS];
static bool g_wavePrepared[AUDIO_WINDOWS_BUFFERS];

static DWORD WINAPI audWaveThread(LPVOID)
{
    while (!g_audQuit.load())
    {
        // Refill every buffer the driver has handed back.
        for (int i = 0; i < AUDIO_WINDOWS_BUFFERS; ++i)
        {
            WAVEHDR* h = &g_waveHeaders[i];

            if (h->dwFlags & WHDR_INQUEUE)
                continue;

            audMix(reinterpret_cast<int16_t*>(h->lpData), AUDIO_PERIOD_FRAMES);
            waveOutWrite(g_waveOut, h, sizeof(WAVEHDR));
        }

        WaitForSingleObject(g_waveEvent, 100);
    }

    return 0;
}

static void audDeviceClose()
{
    if (g_waveThread)
    {
        g_audQuit.store(true);
        SetEvent(g_waveEvent);
        WaitForSingleObject(g_waveThread, INFINITE);
        CloseHandle(g_waveThread);
        g_waveThread = nullptr;
    }

    if (g_waveOut)
    {
        waveOutReset(g_waveOut);   // returns every queued buffer

        for (int i = 0; i < AUDIO_WINDOWS_BUFFERS; ++i)
        {
            if (g_wavePrepared[i])
            {
                waveOutUnprepareHeader(g_waveOut, &g_waveHeaders[i],
                                       sizeof(WAVEHDR));
                g_wavePrepared[i] = false;
            }
        }

        waveOutClose(g_waveOut);
        g_waveOut = nullptr;
    }

    std::free(g_waveMemory);
    g_waveMemory = nullptr;

    if (g_waveEvent)
    {
        CloseHandle(g_waveEvent);
        g_waveEvent = nullptr;
    }
}

static bool audDeviceOpen()
{
    g_audQuit.store(false);

    WAVEFORMATEX fmt{};
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 2;
    fmt.nSamplesPerSec = AUDIO_SAMPLE_RATE;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = 4;
    fmt.nAvgBytesPerSec = AUDIO_SAMPLE_RATE * 4;

    g_waveEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    if (!g_waveEvent)
        return false;

    if (waveOutOpen(&g_waveOut, WAVE_MAPPER, &fmt,
                    reinterpret_cast<DWORD_PTR>(g_waveEvent), 0,
                    CALLBACK_EVENT) != MMSYSERR_NOERROR)
    {
        g_waveOut = nullptr;
        audDeviceClose();
        return false;
    }

    g_waveMemory = static_cast<int16_t*>(std::calloc(
        static_cast<size_t>(AUDIO_WINDOWS_BUFFERS) * AUDIO_PERIOD_FRAMES * 2,
        sizeof(int16_t)));

    if (!g_waveMemory)
    {
        audDeviceClose();
        return false;
    }

    for (int i = 0; i < AUDIO_WINDOWS_BUFFERS; ++i)
    {
        WAVEHDR* h = &g_waveHeaders[i];
        std::memset(h, 0, sizeof(*h));

        h->lpData = reinterpret_cast<LPSTR>(
            g_waveMemory + static_cast<size_t>(i) * AUDIO_PERIOD_FRAMES * 2);
        h->dwBufferLength = AUDIO_PERIOD_FRAMES * 4;

        if (waveOutPrepareHeader(g_waveOut, h, sizeof(WAVEHDR)) !=
            MMSYSERR_NOERROR)
        {
            audDeviceClose();
            return false;
        }

        g_wavePrepared[i] = true;
    }

    g_waveThread = CreateThread(nullptr, 0, audWaveThread, nullptr, 0, nullptr);

    if (!g_waveThread)
    {
        audDeviceClose();
        return false;
    }

    SetThreadPriority(g_waveThread, THREAD_PRIORITY_HIGHEST);
    return true;
}

#endif


// LINUX (ALSA)

#ifdef __linux__

static snd_pcm_t* g_pcm = nullptr;
static pthread_t g_alsaThread;
static bool g_alsaThreadStarted = false;

static void* audAlsaThread(void*)
{
    int16_t buffer[AUDIO_PERIOD_FRAMES * 2];

    while (!g_audQuit.load())
    {
        audMix(buffer, AUDIO_PERIOD_FRAMES);

        const int16_t* p = buffer;
        snd_pcm_uframes_t left = AUDIO_PERIOD_FRAMES;

        while (left > 0 && !g_audQuit.load())
        {
            const snd_pcm_sframes_t n = snd_pcm_writei(g_pcm, p, left);

            if (n < 0)
            {
                // Underrun or suspend: recover; if that fails, back off.
                if (snd_pcm_recover(g_pcm, static_cast<int>(n), 1) < 0)
                {
                    usleep(50000);
                    break;
                }

                continue;
            }

            p += n * 2;
            left -= static_cast<snd_pcm_uframes_t>(n);
        }
    }

    return nullptr;
}

static void audDeviceClose()
{
    if (g_alsaThreadStarted)
    {
        g_audQuit.store(true);
        pthread_join(g_alsaThread, nullptr);
        g_alsaThreadStarted = false;
    }

    if (g_pcm)
    {
        snd_pcm_drop(g_pcm);
        snd_pcm_close(g_pcm);
        g_pcm = nullptr;
    }
}

static bool audDeviceOpen()
{
    g_audQuit.store(false);

    if (snd_pcm_open(&g_pcm, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0)
    {
        g_pcm = nullptr;
        return false;
    }

    // S16 = native-endian 16-bit; ALSA resamples if the hardware differs.
    if (snd_pcm_set_params(g_pcm, SND_PCM_FORMAT_S16,
                           SND_PCM_ACCESS_RW_INTERLEAVED, 2,
                           AUDIO_SAMPLE_RATE, 1,
                           AUDIO_LINUX_LATENCY_US) < 0)
    {
        audDeviceClose();
        return false;
    }

    if (pthread_create(&g_alsaThread, nullptr, audAlsaThread, nullptr) != 0)
    {
        audDeviceClose();
        return false;
    }

    g_alsaThreadStarted = true;
    return true;
}

#endif


// MACOS (CoreAudio default output unit)

#ifdef __APPLE__

static AudioComponentInstance g_audUnit = nullptr;
static bool g_audUnitInitialized = false;
static bool g_audUnitStarted = false;

static OSStatus audRender(
    void*,
    AudioUnitRenderActionFlags*,
    const AudioTimeStamp*,
    UInt32,
    UInt32 frames,
    AudioBufferList* io)
{
    if (io && io->mNumberBuffers > 0 && io->mBuffers[0].mData)
        audMix(static_cast<int16_t*>(io->mBuffers[0].mData), frames);

    return noErr;
}

static void audDeviceClose()
{
    if (!g_audUnit)
        return;

    if (g_audUnitStarted)
        AudioOutputUnitStop(g_audUnit);

    if (g_audUnitInitialized)
        AudioUnitUninitialize(g_audUnit);

    AudioComponentInstanceDispose(g_audUnit);

    g_audUnit = nullptr;
    g_audUnitInitialized = false;
    g_audUnitStarted = false;
}

static bool audDeviceOpen()
{
    AudioComponentDescription desc{};
    desc.componentType = kAudioUnitType_Output;
    desc.componentSubType = kAudioUnitSubType_DefaultOutput;
    desc.componentManufacturer = kAudioUnitManufacturer_Apple;

    AudioComponent comp = AudioComponentFindNext(nullptr, &desc);

    if (!comp || AudioComponentInstanceNew(comp, &g_audUnit) != noErr)
    {
        g_audUnit = nullptr;
        return false;
    }

    AudioStreamBasicDescription fmt{};
    fmt.mSampleRate = AUDIO_SAMPLE_RATE;
    fmt.mFormatID = kAudioFormatLinearPCM;
    fmt.mFormatFlags = kLinearPCMFormatFlagIsSignedInteger |
                       kLinearPCMFormatFlagIsPacked;
    fmt.mBytesPerPacket = 4;
    fmt.mFramesPerPacket = 1;
    fmt.mBytesPerFrame = 4;
    fmt.mChannelsPerFrame = 2;
    fmt.mBitsPerChannel = 16;

    AURenderCallbackStruct callback{};
    callback.inputProc = audRender;

    if (AudioUnitSetProperty(g_audUnit, kAudioUnitProperty_StreamFormat,
                             kAudioUnitScope_Input, 0, &fmt,
                             sizeof(fmt)) != noErr ||
        AudioUnitSetProperty(g_audUnit, kAudioUnitProperty_SetRenderCallback,
                             kAudioUnitScope_Input, 0, &callback,
                             sizeof(callback)) != noErr)
    {
        audDeviceClose();
        return false;
    }

    if (AudioUnitInitialize(g_audUnit) != noErr)
    {
        audDeviceClose();
        return false;
    }

    g_audUnitInitialized = true;

    if (AudioOutputUnitStart(g_audUnit) != noErr)
    {
        audDeviceClose();
        return false;
    }

    g_audUnitStarted = true;
    return true;
}

#endif


// DEVICE API

// Opens the default output device. Safe to call more than once; playSound
// calls it automatically.
extern "C"
bool initAudio()
{
    audLock(&g_audDeviceLock);

    if (!g_audioOpen)
    {
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__)
        g_audioOpen = audDeviceOpen();
#endif
    }

    const bool ok = g_audioOpen;
    audUnlock(&g_audDeviceLock);
    return ok;
}

// Stops every voice and closes the device. Loaded sounds stay valid.
extern "C"
void shutdownAudio()
{
    audLock(&g_audDeviceLock);

    if (g_audioOpen)
    {
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__)
        audDeviceClose();
#endif
        g_audioOpen = false;
    }

    audLock(&g_audMixLock);

    for (int i = 0; i < AUDIO_MAX_VOICES; ++i)
        g_voices[i].sound = nullptr;

    audUnlock(&g_audMixLock);
    audUnlock(&g_audDeviceLock);
}


// LOADING WAV AND GENERATING SOUNDS

static uint16_t audRd16(const uint8_t* p)
{
    return static_cast<uint16_t>(p[0] | (p[1] << 8));
}

static uint32_t audRd32(const uint8_t* p)
{
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

static AudioSound* audNewSound(uint32_t frames, uint32_t channels, uint32_t rate)
{
    if (frames == 0 || channels < 1 || channels > 2 || rate == 0)
        return nullptr;

    if (frames > SIZE_MAX / sizeof(int16_t) / channels)
        return nullptr;

    AudioSound* snd = static_cast<AudioSound*>(std::calloc(1, sizeof(AudioSound)));

    if (!snd)
        return nullptr;

    snd->samples = static_cast<int16_t*>(std::malloc(
        static_cast<size_t>(frames) * channels * sizeof(int16_t)));

    if (!snd->samples)
    {
        std::free(snd);
        return nullptr;
    }

    snd->frames = frames;
    snd->channels = channels;
    snd->rate = rate;
    return snd;
}

// One WAV sample (any supported format) as signed 16-bit.
static int16_t audWavSample(const uint8_t* p, uint16_t tag, uint16_t bits)
{
    if (tag == 3)   // IEEE float
    {
        double v = 0.0;

        if (bits == 32)
        {
            const uint32_t raw = audRd32(p);
            float f;
            std::memcpy(&f, &raw, 4);
            v = f;
        }
        else
        {
            const uint64_t raw = audRd32(p) |
                                 (static_cast<uint64_t>(audRd32(p + 4)) << 32);
            std::memcpy(&v, &raw, 8);
        }

        if (!(v == v))
            v = 0.0;   // NaN

        v = v < -1.0 ? -1.0 : (v > 1.0 ? 1.0 : v);
        return static_cast<int16_t>(std::lrint(v * 32767.0));
    }

    switch (bits)
    {
        case 8:  return static_cast<int16_t>((static_cast<int>(p[0]) - 128) * 256);
        case 16: return static_cast<int16_t>(audRd16(p));
        case 24: return static_cast<int16_t>(audRd16(p + 1));   // top 16 bits
        default: return static_cast<int16_t>(audRd16(p + 2));   // 32-bit int
    }
}

static AudioSound* audDecodeWav(const uint8_t* d, size_t size)
{
    if (size < 12 ||
        std::memcmp(d, "RIFF", 4) != 0 ||
        std::memcmp(d + 8, "WAVE", 4) != 0)
    {
        return nullptr;
    }

    uint16_t tag = 0, channels = 0, bits = 0;
    uint32_t rate = 0;
    bool haveFormat = false;

    const uint8_t* data = nullptr;
    size_t dataSize = 0;

    size_t pos = 12;

    while (pos + 8 <= size)
    {
        const uint8_t* chunk = d + pos;
        const size_t body = pos + 8;
        size_t len = audRd32(chunk + 4);

        if (len > size - body)
            len = size - body;   // truncated file: use what is there

        if (std::memcmp(chunk, "fmt ", 4) == 0 && len >= 16)
        {
            tag      = audRd16(d + body);
            channels = audRd16(d + body + 2);
            rate     = audRd32(d + body + 4);
            bits     = audRd16(d + body + 14);

            // WAVE_FORMAT_EXTENSIBLE: the real format is the SubFormat GUID's
            // first two bytes.
            if (tag == 0xFFFE && len >= 26)
                tag = audRd16(d + body + 24);

            haveFormat = true;
        }
        else if (std::memcmp(chunk, "data", 4) == 0)
        {
            data = d + body;
            dataSize = len;
        }

        pos = body + len + (len & 1);   // chunks are word aligned
    }

    if (!haveFormat || !data || channels == 0 || rate < 1000 || rate > 768000)
        return nullptr;

    const bool pcmOk   = tag == 1 && (bits == 8 || bits == 16 ||
                                      bits == 24 || bits == 32);
    const bool floatOk = tag == 3 && (bits == 32 || bits == 64);

    if (!pcmOk && !floatOk)
        return nullptr;   // ADPCM, mu-law, etc. are not supported

    const size_t bytesPerSample = bits / 8;
    const size_t frameBytes = bytesPerSample * channels;
    const size_t frameCount = dataSize / frameBytes;

    if (frameCount == 0 || frameCount > 0xFFFFFFFFu)
        return nullptr;

    // More than two channels: only the first two (front left / right) are kept.
    const uint32_t outChannels = channels >= 2 ? 2 : 1;

    AudioSound* snd = audNewSound(static_cast<uint32_t>(frameCount),
                                  outChannels, rate);

    if (!snd)
        return nullptr;

    for (size_t f = 0; f < frameCount; ++f)
    {
        const uint8_t* frame = data + f * frameBytes;

        for (uint32_t c = 0; c < outChannels; ++c)
        {
            snd->samples[f * outChannels + c] =
                audWavSample(frame + c * bytesPerSample, tag, bits);
        }
    }

    return snd;
}

#ifdef _WIN32
static wchar_t* audUtf8ToWide(const char* text)
{
    const int len = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);

    if (len <= 0)
        return nullptr;

    wchar_t* out = static_cast<wchar_t*>(
        std::malloc(sizeof(wchar_t) * static_cast<size_t>(len)));

    if (out && MultiByteToWideChar(CP_UTF8, 0, text, -1, out, len) <= 0)
    {
        std::free(out);
        out = nullptr;
    }

    return out;
}
#endif

// Reads a whole file (UTF-8 path). Returns memory allocated data or nullptr.
static uint8_t* audReadFile(const char* path, size_t* outSize)
{
#ifdef _WIN32
    wchar_t* wide = audUtf8ToWide(path);

    if (!wide)
        return nullptr;

    FILE* f = nullptr;
    const errno_t err = _wfopen_s(&f, wide, L"rb");
    std::free(wide);

    if (err != 0 || !f)
        return nullptr;
#else
    FILE* f = std::fopen(path, "rb");

    if (!f)
        return nullptr;
#endif

    uint8_t* data = nullptr;
    long size = -1;

    if (std::fseek(f, 0, SEEK_END) == 0)
        size = std::ftell(f);

    if (size > 0 && std::fseek(f, 0, SEEK_SET) == 0)
    {
        data = static_cast<uint8_t*>(std::malloc(static_cast<size_t>(size)));

        if (data &&
            std::fread(data, 1, static_cast<size_t>(size), f) !=
                static_cast<size_t>(size))
        {
            std::free(data);
            data = nullptr;
        }
    }

    std::fclose(f);

    if (data)
        *outSize = static_cast<size_t>(size);

    return data;
}

// Loads a .wav file (PCM 8/16/24/32-bit or float 32/64-bit, any rate).
// Returns nullptr on failure. Free with freeSound.
extern "C"
void* loadSound(const char* path)
{
    if (!path)
        return nullptr;

    size_t size = 0;
    uint8_t* file = audReadFile(path, &size);

    if (!file)
        return nullptr;

    AudioSound* snd = audDecodeWav(file, size);
    std::free(file);
    return snd;
}

// Generates a mono tone: frequency in Hz (1 to 20000), duration in ms
// (1 to 600000), waveform 0 sine, 1 square, 2 saw, 3 triangle, 4 noise.
extern "C"
void* createToneSound(int frequency, int durationMs, int waveform)
{
    if (frequency < 1 || frequency > 20000 ||
        durationMs < 1 || durationMs > 600000 ||
        waveform < AUDIO_WAVE_SINE || waveform > AUDIO_WAVE_NOISE)
    {
        return nullptr;
    }

    const uint32_t rate = AUDIO_SAMPLE_RATE;
    const uint32_t frames = static_cast<uint32_t>(
        static_cast<uint64_t>(rate) * static_cast<uint64_t>(durationMs) / 1000);

    AudioSound* snd = audNewSound(frames ? frames : 1, 1, rate);

    if (!snd)
        return nullptr;

    // 5 ms fade in / out so the tone does not click.
    const uint32_t fade = rate / 200;
    const double twoPi = 6.283185307179586;
    uint32_t noise = 0x12345678u;

    for (uint32_t i = 0; i < snd->frames; ++i)
    {
        const double phase = std::fmod(
            static_cast<double>(i) * frequency / rate, 1.0);

        double v = 0.0;

        switch (waveform)
        {
            case AUDIO_WAVE_SINE:     v = std::sin(twoPi * phase);              break;
            case AUDIO_WAVE_SQUARE:   v = phase < 0.5 ? 1.0 : -1.0;              break;
            case AUDIO_WAVE_SAW:      v = 2.0 * phase - 1.0;                     break;
            case AUDIO_WAVE_TRIANGLE: v = 4.0 * std::fabs(phase - 0.5) - 1.0;    break;
            default:
                noise ^= noise << 13;
                noise ^= noise >> 17;
                noise ^= noise << 5;
                v = static_cast<double>(noise) / 2147483648.0 - 1.0;
                break;
        }

        double env = 1.0;

        if (fade > 0)
        {
            if (i < fade)
                env = static_cast<double>(i) / fade;
            else if (snd->frames - 1 - i < fade)
                env = static_cast<double>(snd->frames - 1 - i) / fade;
        }

        // Half amplitude leaves headroom when several sounds overlap.
        snd->samples[i] = static_cast<int16_t>(std::lrint(v * env * 0.5 * 32767.0));
    }

    return snd;
}

// Stops every voice using the sound, then frees it.
extern "C"
void freeSound(void* sound)
{
    AudioSound* snd = static_cast<AudioSound*>(sound);

    if (!snd)
        return;

    audLock(&g_audMixLock);

    for (int i = 0; i < AUDIO_MAX_VOICES; ++i)
    {
        if (g_voices[i].sound == snd)
            g_voices[i].sound = nullptr;
    }

    audUnlock(&g_audMixLock);

    std::free(snd->samples);
    std::free(snd);
}

extern "C"
int getSoundDurationMs(void* sound)
{
    const AudioSound* snd = static_cast<const AudioSound*>(sound);

    if (!snd)
        return 0;

    return static_cast<int>(
        static_cast<uint64_t>(snd->frames) * 1000 / snd->rate);
}


// PLAYBACK

// Starts a voice. volume in percent (0 to 400), pan -100 (left) to 100 (right).
// Returns the voice id, or 0 if the device could not open or every voice is
// busy.
extern "C"
int playSoundEx(void* sound, int volume, int pan, bool loop)
{
    AudioSound* snd = static_cast<AudioSound*>(sound);

    if (!snd || !initAudio())
        return 0;

    int id = 0;

    audLock(&g_audMixLock);

    for (int i = 0; i < AUDIO_MAX_VOICES; ++i)
    {
        AudioVoice* v = &g_voices[i];

        if (v->sound)
            continue;

        v->sound = snd;
        v->position = 0.0;
        v->step = static_cast<double>(snd->rate) / AUDIO_SAMPLE_RATE;
        v->volume = audPercent(volume, 0.0f, 4.0f);
        v->pan = audPercent(pan, -1.0f, 1.0f);
        v->pitch = 1.0f;
        v->loop = loop;
        v->paused = false;
        v->generation = (v->generation % 0xFFFFFu) + 1;

        id = audVoiceId(i);
        break;
    }

    audUnlock(&g_audMixLock);
    return id;
}

// Plays a sound once at full volume, centered.
extern "C"
int playSound(void* sound)
{
    return playSoundEx(sound, 100, 0, false);
}

extern "C"
void stopVoice(int voice)
{
    audLock(&g_audMixLock);

    if (AudioVoice* v = audFindVoice(voice))
        v->sound = nullptr;

    audUnlock(&g_audMixLock);
}

extern "C"
void stopAllVoices()
{
    audLock(&g_audMixLock);

    for (int i = 0; i < AUDIO_MAX_VOICES; ++i)
        g_voices[i].sound = nullptr;

    audUnlock(&g_audMixLock);
}

extern "C"
void setVoicePaused(int voice, bool paused)
{
    audLock(&g_audMixLock);

    if (AudioVoice* v = audFindVoice(voice))
        v->paused = paused;

    audUnlock(&g_audMixLock);
}

// True while the voice exists (playing or paused). False once it finished,
// was stopped, or the id is invalid.
extern "C"
bool isVoicePlaying(int voice)
{
    audLock(&g_audMixLock);
    const bool alive = audFindVoice(voice) != nullptr;
    audUnlock(&g_audMixLock);
    return alive;
}

extern "C"
void setVoiceVolume(int voice, int volume)
{
    audLock(&g_audMixLock);

    if (AudioVoice* v = audFindVoice(voice))
        v->volume = audPercent(volume, 0.0f, 4.0f);

    audUnlock(&g_audMixLock);
}

extern "C"
void setVoicePan(int voice, int pan)
{
    audLock(&g_audMixLock);

    if (AudioVoice* v = audFindVoice(voice))
        v->pan = audPercent(pan, -1.0f, 1.0f);

    audUnlock(&g_audMixLock);
}

// Pitch in percent (10 to 400); 100 is normal. Also changes playback speed.
extern "C"
void setVoicePitch(int voice, int pitch)
{
    audLock(&g_audMixLock);

    if (AudioVoice* v = audFindVoice(voice))
        v->pitch = audPercent(pitch, 0.1f, 4.0f);

    audUnlock(&g_audMixLock);
}

extern "C"
void setVoiceLooping(int voice, bool loop)
{
    audLock(&g_audMixLock);

    if (AudioVoice* v = audFindVoice(voice))
        v->loop = loop;

    audUnlock(&g_audMixLock);
}

// Playback position inside the sound, in ms (0 for an invalid voice).
extern "C"
int getVoicePositionMs(int voice)
{
    int ms = 0;

    audLock(&g_audMixLock);

    if (const AudioVoice* v = audFindVoice(voice))
        ms = static_cast<int>(v->position * 1000.0 / v->sound->rate);

    audUnlock(&g_audMixLock);
    return ms;
}

// Master volume in percent (0 to 400).
extern "C"
void setMasterVolume(int volume)
{
    audLock(&g_audMixLock);
    g_masterVolume = audPercent(volume, 0.0f, 4.0f);
    audUnlock(&g_audMixLock);
}

extern "C"
int getMasterVolume()
{
    audLock(&g_audMixLock);
    const int v = static_cast<int>(std::lrint(g_masterVolume * 100.0f));
    audUnlock(&g_audMixLock);
    return v;
}
