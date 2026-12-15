/* w32_mm.c: sound and the multimedia file and CD functions for the port's Win32 layer.
 *
 * sndPlaySound plays one wave at a time, as Windows does: a new sound stops the old one
 * (unless SND_NOSTOP), SND_LOOP repeats it. The waves are converted to the device's format
 * with SDL.
 *
 * The CD's music comes from the player's rips of its audio tracks: MUSIC\TRACKnn.OGG or
 * MUSIC\TRACKnn.WAV (nn the track number, 02 on: track 1 is the data track), in the user's
 * folder or the game's, any letter case. MCI's "cdaudio" device plays them as a CD would,
 * mixed with the sounds; without them the open fails, as with no CD in the drive.
 */
#include <SDL.h>

#include "w32_internal.h"

#define STB_VORBIS_NO_PUSHDATA_API
#include "../third_party/stb_vorbis.c"

static SDL_AudioDeviceID device;
static SDL_AudioSpec have;
static Uint8 *voice;        /* the playing sound in the device's format */
static Uint32 voice_len, voice_pos;
static int voice_loop;
static Sint16 *music;       /* the CD track playing, in the device's format */
static Uint32 music_len, music_pos, music_end; /* in samples (all channels) */

static void mix_music(Uint8 *out, int len)
{
    Sint16 *o = (Sint16 *)out;
    int n = len / 2, i;

    for (i = 0; i < n && music && music_pos < music_end; i++) {
        int v = o[i] + music[music_pos++];
        o[i] = (Sint16)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
}

static void SDLCALL mix(void *user, Uint8 *out, int len)
{
    Uint8 *start = out;
    int all = len;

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
    mix_music(start, all);
}

static int audio_open(void)
{
    SDL_AudioSpec want;

    if (device)
        return 1;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0)
        return 0;
    memset(&want, 0, sizeof want);
    want.freq = 44100;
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

/* --- MCI: the CD from ripped tracks -------------------------------------------------------- */

#define MCIERR_CANNOT_LOAD_DRIVER 266
#define MCIERR_HARDWARE 262
#define MCIERR_OUTOFRANGE 264
#define MCI_STATUS_NUMBER_OF_TRACKS_ 3
#define MAX_TRACKS 99

static struct {
    int open, format, tracks;
    char path[MAX_TRACKS + 1][1024];   /* host paths; "" none */
    DWORD ms[MAX_TRACKS + 1];          /* lengths */
    int track;                         /* playing or last played */
    Uint32 rate;                       /* the device's samples per second, all channels */
} cd;

/* a track's file and its length */
static int find_track(int t, char *out, size_t n, DWORD *ms)
{
    static const char *const dirs[] = {"W:\\MUSIC\\", "C:\\MUSIC\\"};
    static const char *const exts[] = {"OGG", "WAV"};
    int d, e;

    for (d = 0; d < 2; d++)
        for (e = 0; e < 2; e++) {
            char win[64];
            const char *host;
            FILE *f;
            snprintf(win, sizeof win, "%sTRACK%02d.%s", dirs[d], t, exts[e]);
            host = w32_path(win, 0);
            f = fopen(host, "rb");
            if (!f)
                continue;
            fclose(f);
            if (e == 0) {
                int err;
                stb_vorbis *v = stb_vorbis_open_filename(host, &err, NULL);
                if (!v)
                    continue;
                *ms = (DWORD)(stb_vorbis_stream_length_in_seconds(v) * 1000.0f);
                stb_vorbis_close(v);
            } else {
                SDL_AudioSpec spec;
                Uint8 *buf;
                Uint32 len;
                if (!SDL_LoadWAV(host, &spec, &buf, &len))
                    continue;
                *ms = (DWORD)((Uint64)len * 1000 /
                              ((Uint64)spec.freq * spec.channels * (SDL_AUDIO_BITSIZE(spec.format) / 8)));
                SDL_FreeWAV(buf);
            }
            snprintf(out, n, "%s", host);
            return 1;
        }
    return 0;
}

static void cd_scan(void)
{
    int t;

    cd.tracks = 0;
    for (t = 1; t <= MAX_TRACKS; t++) {
        cd.path[t][0] = 0;
        cd.ms[t] = 0;
        if (find_track(t, cd.path[t], sizeof cd.path[t], &cd.ms[t]))
            cd.tracks = t;
    }
}

/* the start of a track on the disc, in ms (track 1, the data, is taken as empty) */
static DWORD track_start(int t)
{
    DWORD ms = 0;
    int k;

    for (k = 1; k < t && k <= MAX_TRACKS; k++)
        ms += cd.ms[k];
    return ms;
}

static void music_stop(void)
{
    if (!device)
        return;
    SDL_LockAudioDevice(device);
    free(music);
    music = NULL;
    SDL_UnlockAudioDevice(device);
}

/* decode a track to the device's format */
static int music_load(int t, Sint16 **pcm, Uint32 *samples)
{
    SDL_AudioCVT cvt;
    SDL_AudioSpec spec;
    Uint8 *buf = NULL;
    Uint32 len = 0;
    int is_ogg = strlen(cd.path[t]) > 4 && !strcasecmp(cd.path[t] + strlen(cd.path[t]) - 4, ".ogg");

    if (is_ogg) {
        int ch, rate, n;
        short *out;
        n = stb_vorbis_decode_filename(cd.path[t], &ch, &rate, &out);
        if (n <= 0)
            return 0;
        spec.freq = rate;
        spec.channels = (Uint8)ch;
        spec.format = AUDIO_S16SYS;
        buf = (Uint8 *)out;
        len = (Uint32)n * (Uint32)ch * 2;
    } else if (!SDL_LoadWAV(cd.path[t], &spec, &buf, &len))
        return 0;
    if (SDL_BuildAudioCVT(&cvt, spec.format, spec.channels, spec.freq, have.format, have.channels,
                          have.freq) < 0) {
        if (is_ogg) free(buf); else SDL_FreeWAV(buf);
        return 0;
    }
    cvt.len = (int)len;
    cvt.buf = (Uint8 *)malloc((size_t)len * (cvt.len_mult > 0 ? cvt.len_mult : 1));
    if (!cvt.buf) {
        if (is_ogg) free(buf); else SDL_FreeWAV(buf);
        return 0;
    }
    memcpy(cvt.buf, buf, len);
    if (is_ogg) free(buf); else SDL_FreeWAV(buf);
    if (cvt.needed)
        SDL_ConvertAudio(&cvt);
    *pcm = (Sint16 *)cvt.buf;
    *samples = (Uint32)cvt.len_cvt / 2;
    return 1;
}

static DWORD tmsf_ms(DWORD tmsf)
{
    return (DWORD)(((tmsf >> 8) & 0xff) * 60000 + ((tmsf >> 16) & 0xff) * 1000 +
                   ((tmsf >> 24) & 0xff) * 1000 / 75);
}

static DWORD cd_position(void)
{
    DWORD ms;

    if (!device || !cd.track)
        return 0;
    SDL_LockAudioDevice(device);
    ms = music ? (DWORD)((Uint64)music_pos * 1000 / cd.rate) : 0;
    SDL_UnlockAudioDevice(device);
    return track_start(cd.track) + ms;
}

static DWORD cd_play(DWORD flags, const MCI_PLAY_PARMS *p)
{
    int t = (flags & MCI_FROM) ? (int)(p->dwFrom & 0xff) : cd.track;
    DWORD from = (flags & MCI_FROM) ? tmsf_ms(p->dwFrom) : 0, to;
    Sint16 *pcm;
    Uint32 n;

    if (cd.format != MCI_FORMAT_TMSF || t < 1 || t > cd.tracks || !cd.path[t][0])
        return MCIERR_OUTOFRANGE;
    to = (flags & MCI_TO) && (int)(p->dwTo & 0xff) == t ? tmsf_ms(p->dwTo) : cd.ms[t];
    if (!audio_open() || !music_load(t, &pcm, &n))
        return MCIERR_HARDWARE;
    music_stop();
    cd.rate = (Uint32)have.freq * have.channels;
    cd.track = t;
    SDL_LockAudioDevice(device);
    music = pcm;
    music_len = n;
    music_pos = (Uint32)((Uint64)from * cd.rate / 1000) & ~(Uint32)(have.channels - 1);
    music_end = (Uint32)((Uint64)to * cd.rate / 1000);
    if (music_end > music_len)
        music_end = music_len;
    SDL_UnlockAudioDevice(device);
    return 0;
}

DWORD w32_mciSendCommand(MCIDEVICEID id, UINT msg, DWORD_PTR flags, DWORD_PTR param)
{
    (void)id;
    switch (msg) {
    case MCI_OPEN: {
        MCI_OPEN_PARMS *o = (MCI_OPEN_PARMS *)param;
        if (!o || !o->lpstrDeviceType || strcasecmp(o->lpstrDeviceType, "cdaudio"))
            return MCIERR_CANNOT_LOAD_DRIVER;
        cd_scan();
        if (!cd.tracks) {
            fprintf(stderr, "endorfun: no CD music (MUSIC\\TRACKnn.OGG or .WAV)\n");
            return MCIERR_CANNOT_LOAD_DRIVER;
        }
        fprintf(stderr, "endorfun: CD music: %d tracks\n", cd.tracks);
        cd.open = 1;
        cd.format = MCI_FORMAT_MILLISECONDS;
        o->wDeviceID = 1;
        return 0;
    }
    case MCI_CLOSE:
    case MCI_STOP:
        music_stop();
        if (msg == MCI_CLOSE)
            cd.open = 0;
        return 0;
    }
    if (!cd.open)
        return MCIERR_CANNOT_LOAD_DRIVER;
    switch (msg) {
    case MCI_SET:
        if (flags & MCI_SET_TIME_FORMAT)
            cd.format = (int)((MCI_SET_PARMS *)param)->dwTimeFormat;
        return 0;
    case MCI_STATUS: {
        MCI_STATUS_PARMS *st = (MCI_STATUS_PARMS *)param;
        int t = (flags & MCI_TRACK) ? (int)st->dwTrack : 0;
        if ((flags & MCI_TRACK) && (t < 1 || t > cd.tracks))
            return MCIERR_OUTOFRANGE;
        switch (st->dwItem) {
        case MCI_STATUS_MEDIA_PRESENT:
            st->dwReturn = 1;
            return 0;
        case MCI_STATUS_NUMBER_OF_TRACKS_:
            st->dwReturn = (DWORD_PTR)cd.tracks;
            return 0;
        case MCI_STATUS_LENGTH: {
            DWORD ms = t ? cd.ms[t] : track_start(cd.tracks + 1);
            if (cd.format == MCI_FORMAT_MILLISECONDS)
                st->dwReturn = ms;
            else /* MSF */
                st->dwReturn = (ms / 60000) | (ms / 1000 % 60) << 8 | (ms % 1000 * 75 / 1000) << 16;
            return 0;
        }
        case MCI_STATUS_POSITION: {
            DWORD ms = t ? track_start(t) : cd_position();
            if (cd.format == MCI_FORMAT_MILLISECONDS)
                st->dwReturn = ms;
            else { /* TMSF: within the track */
                int k = t ? t : cd.track;
                DWORD in = ms - track_start(k);
                st->dwReturn = (DWORD)k | (in / 60000) << 8 | (in / 1000 % 60) << 16 |
                               (in % 1000 * 75 / 1000) << 24;
            }
            return 0;
        }
        }
        return MCIERR_OUTOFRANGE;
    }
    case MCI_PLAY:
        return cd_play((DWORD)flags, (const MCI_PLAY_PARMS *)param);
    }
    return 0;
}

BOOL w32_mciGetErrorString(DWORD err, LPSTR buf, UINT size)
{
    snprintf(buf, size, "There is no CD music: put the CD's audio tracks in MUSIC as "
                        "TRACKnn.OGG or TRACKnn.WAV (error %u).",
             (unsigned)err);
    return TRUE;
}
