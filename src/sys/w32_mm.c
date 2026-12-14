/* w32_mm.c: sound and the multimedia file and CD functions for the port's Win32 layer.
 *
 * sndPlaySound plays one wave at a time, as Windows does: a new sound stops the old one
 * (unless SND_NOSTOP), SND_LOOP repeats it. The waves are converted to the device's format
 * with SDL. There is no CD audio yet: MCI's open fails, so the game plays without music.
 */
#include <SDL.h>

#include "w32_internal.h"

static SDL_AudioDeviceID device;
static SDL_AudioSpec have;
static Uint8 *voice;        /* the playing sound in the device's format */
static Uint32 voice_len, voice_pos;
static int voice_loop;

static void SDLCALL mix(void *user, Uint8 *out, int len)
{
    (void)user;
    memset(out, have.silence, (size_t)len);
    while (voice && len > 0) {
        Uint32 n = voice_len - voice_pos;
        if (n > (Uint32)len)
            n = (Uint32)len;
        memcpy(out, voice + voice_pos, n);
        out += n;
        len -= (int)n;
        voice_pos += n;
        if (voice_pos >= voice_len) {
            if (voice_loop && voice_len)
                voice_pos = 0;
            else {
                free(voice);
                voice = NULL;
            }
        }
    }
}

static int audio_open(void)
{
    SDL_AudioSpec want;

    if (device)
        return 1;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0)
        return 0;
    memset(&want, 0, sizeof want);
    want.freq = 22050;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = mix;
    device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!device)
        return 0;
    SDL_PauseAudioDevice(device, 0);
    return 1;
}

static int playing(void)
{
    int r;

    SDL_LockAudioDevice(device);
    r = voice != NULL;
    SDL_UnlockAudioDevice(device);
    return r;
}

static void stop(void)
{
    SDL_LockAudioDevice(device);
    free(voice);
    voice = NULL;
    SDL_UnlockAudioDevice(device);
}

/* a RIFF WAVE in memory to the device's format */
static int convert(const Uint8 *wav, Uint32 size, Uint8 **out, Uint32 *out_len)
{
    SDL_RWops *rw = SDL_RWFromConstMem(wav, (int)size);
    SDL_AudioSpec spec;
    Uint8 *buf;
    Uint32 len;
    SDL_AudioCVT cvt;

    if (!SDL_LoadWAV_RW(rw, 1, &spec, &buf, &len))
        return 0;
    if (SDL_BuildAudioCVT(&cvt, spec.format, spec.channels, spec.freq, have.format,
                          have.channels, have.freq) < 0) {
        SDL_FreeWAV(buf);
        return 0;
    }
    cvt.len = (int)len;
    cvt.buf = (Uint8 *)malloc((size_t)len * (cvt.len_mult > 0 ? cvt.len_mult : 1));
    memcpy(cvt.buf, buf, len);
    SDL_FreeWAV(buf);
    if (cvt.needed)
        SDL_ConvertAudio(&cvt);
    *out = cvt.buf;
    *out_len = (Uint32)cvt.len_cvt;
    return 1;
}

static Uint8 *read_file(const char *path, Uint32 *size)
{
    FILE *f = fopen(w32_path(path, 0), "rb");
    Uint8 *data;
    long n;

    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = (Uint8 *)malloc((size_t)n);
    if (fread(data, 1, (size_t)n, f) != (size_t)n) {
        free(data);
        data = NULL;
    }
    fclose(f);
    *size = (Uint32)n;
    return data;
}

BOOL w32_sndPlaySound(LPCSTR sound, UINT flags)
{
    const Uint8 *wav;
    Uint8 *file = NULL, *pcm;
    Uint32 size, len;
    int ok;

    if (!audio_open())
        return sound == NULL;
    if (!sound) {
        stop();
        return TRUE;
    }
    if ((flags & SND_NOSTOP) && playing())
        return FALSE;
    if (flags & SND_MEMORY) {
        wav = (const Uint8 *)sound;
        if (memcmp(wav, "RIFF", 4))
            return FALSE;
        memcpy(&size, wav + 4, 4);
        size += 8;
    } else {
        file = read_file(sound, &size);
        if (!file)
            return FALSE;
        wav = file;
    }
    ok = convert(wav, size, &pcm, &len);
    free(file);
    if (!ok)
        return FALSE;
    stop();
    SDL_LockAudioDevice(device);
    voice = pcm;
    voice_len = len;
    voice_pos = 0;
    voice_loop = (flags & SND_LOOP) != 0;
    SDL_UnlockAudioDevice(device);
    if (!(flags & SND_ASYNC))
        while (playing() && !voice_loop)
            SDL_Delay(5);
    return TRUE;
}

/* --- mmio: buffered files -------------------------------------------------------------------- */

HMMIO w32_mmioOpen(LPSTR name, void *info, DWORD flags)
{
    FILE *f;
    HMMIO h;

    (void)info;
    (void)flags;
    f = fopen(w32_path(name, 0), "rb");
    if (!f)
        return NULL;
    h = w32_new(OBJ_MMIO);
    h->u.mmio.f = f;
    return h;
}

LONG w32_mmioRead(HMMIO h, HPSTR buf, LONG n)
{
    return (LONG)fread(buf, 1, (size_t)n, h->u.mmio.f);
}

LONG w32_mmioSeek(HMMIO h, LONG off, int whence)
{
    if (fseek(h->u.mmio.f, off, whence))
        return -1;
    return (LONG)ftell(h->u.mmio.f);
}

UINT w32_mmioClose(HMMIO h, UINT flags)
{
    (void)flags;
    fclose(h->u.mmio.f);
    free(h);
    return 0;
}

/* --- MCI: no CD device yet ----------------------------------------------------------------- */

#define MCIERR_CANNOT_LOAD_DRIVER 266

DWORD w32_mciSendCommand(MCIDEVICEID id, UINT msg, DWORD_PTR flags, DWORD_PTR param)
{
    (void)id;
    (void)flags;
    (void)param;
    if (msg == MCI_CLOSE || msg == MCI_STOP)
        return 0;
    return MCIERR_CANNOT_LOAD_DRIVER;
}

BOOL w32_mciGetErrorString(DWORD err, LPSTR buf, UINT size)
{
    snprintf(buf, size, "The CD audio device is not available in this port (error %u).",
             (unsigned)err);
    return TRUE;
}
