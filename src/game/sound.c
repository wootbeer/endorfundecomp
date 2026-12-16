/* sound.c: music loops, sound effects and the CD (0x0040e370-0x0040ece0, one object).
 *
 * Sound mode (Options menu): 0 plays the music loops from RLOOPS (one looping WAV picked by
 * the game, played with sndPlaySound from memory), 1 is silence, 2 plays the effects from
 * SFX (all 17 loaded at once). The CD player code (MCI "cdaudio", tracks timed in TMSF) is
 * here too: it is used for the CD tracks of the Win16 release.
 */
#include "endorfun.h"

/* 0x0042cd90 */ char loops_dir[32];
/* 0x0042cdb0 */ char mci_error[80];
/* 0x0042ce08 */ DWORD effect_time;           /* when effect 1 last played */
/* 0x0042ce0c */ DWORD cd_track_length;       /* ms */
/* 0x0042ce10 */ DWORD cd_track_start;        /* ms from the start of the disc */
/* 0x0042ce14 */ int effects_loaded;
/* 0x0042ce18 */ int cd_playing;
/* 0x0042ce20 */ MCI_OPEN_PARMS cd_open;
/* 0x0042ce38 */ void *loop_data;             /* the music loop playing, in memory */
/* 0x0042ce40 */ char effects_dir[32];
/* 0x0042ce5c */ int cd_present;
/* 0x0042ce60 */ char loop_name[MAX_PATH];
#ifndef MATCHING
int sound_loop_on;                               /* port: a loop is playing */
#endif
/* 0x00434bc8 */ int last_effect = -1;
/* 0x00434bcc */ int sound_mode = -1;
/* 0x00434ca0 */ SoundEffect sound_effects[17] = {
    { "1ASFX.WAV", 1, NULL }, { "1BSFX.WAV", 1, NULL }, { "1CSFX.WAV", 1, NULL },
    { "2ASFX.WAV", 1, NULL }, { "2BSFX.WAV", 1, NULL }, { "3ASFX.WAV", 1, NULL },
    { "3BSFX.WAV", 1, NULL }, { "4ASFX.WAV", 1, NULL }, { "5ASFX.WAV", 1, NULL },
    { "6ASFX.WAV", 1, NULL }, { "7ASFX.WAV", 1, NULL }, { "7BSFX.WAV", 1, NULL },
    { "7CSFX.WAV", 1, NULL }, { "7DSFX.WAV", 1, NULL }, { "7ESFX.WAV", 1, NULL },
    { "7FSFX.WAV", 1, NULL }, { "8ASFX.WAV", 1, NULL },
};

/* GlobalUnlock + GlobalFree of a GlobalLock pointer (written out each time in the original) */
#define global_free_ptr(p) (GlobalUnlock(GlobalHandle(p)), GlobalFree(GlobalHandle(p)))

/* 0x0040e370 */
void sound_init(void)
{
    MCI_STATUS_PARMS st;
    MCI_SET_PARMS set;
    DWORD err;

    cd_open.lpstrDeviceType = "cdaudio";
    cd_open.wDeviceID = 0;
    err = mciSendCommand(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_SHAREABLE | MCI_WAIT,
                         (DWORD_PTR)&cd_open);
    if (err == 0) {
        st.dwItem = MCI_STATUS_MEDIA_PRESENT;
        if (mciSendCommand(cd_open.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT,
                           (DWORD_PTR)&st) == 0 && st.dwReturn == 1) {
            cd_present = 1;
            set.dwTimeFormat = MCI_FORMAT_TMSF;
            mciSendCommand(cd_open.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT,
                           (DWORD_PTR)&set);
        }
    } else {
        mciGetErrorString(err, mci_error, 80);
        cd_present = 0;
    }
    strcpy(effects_dir, "\\sfx");
    strcpy(loops_dir, "\\rloops");
    effect_time = timeGetTime();
}

/* 0x0040e460 */
void sound_shutdown(void)
{
    MCI_GENERIC_PARMS gp;

    if (cd_present) {
        /* BUG: closes device 0, not cd_open.wDeviceID */
        mciSendCommand(0, MCI_CLOSE, MCI_WAIT, (DWORD_PTR)&gp);
        cd_present = 0;
    }
    sound_free_effects();
    if (loop_data)
        global_free_ptr(loop_data);
}

/* 0x0040e4c0 */
void sound_load_effects(void)
{
    int i;

    for (i = 0; i < 17; i++)
        if (sound_effects[i].preload == 1)
            sound_effects[i].data = wav_load(path_join(effects_dir, sound_effects[i].name));
    effects_loaded = 1;
}

/* 0x0040e500 */
void sound_free_effects(void)
{
    int i;

    if (effects_loaded) {
        for (i = 0; i < 17; i++) {
            if (sound_effects[i].data) {
                global_free_ptr(sound_effects[i].data);
                sound_effects[i].data = NULL;
            }
        }
        effects_loaded = 0;
    }
}

/* 0x0040e560: play a CD track from start_ms to its end; the track's length in ms, or
 * 600000 when there is no CD or it cannot play. */
DWORD cd_play_from(int track, int start_ms)
{
    MCI_SET_PARMS set;
    MCI_STATUS_PARMS st;
    MCI_PLAY_PARMS play;
    int m, s, f;

    if (cd_present && start_ms >= 0) {
        set.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
        mciSendCommand(cd_open.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT, (DWORD_PTR)&set);
        st.dwTrack = track;
        st.dwItem = MCI_STATUS_POSITION;
        mciSendCommand(cd_open.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT,
                       (DWORD_PTR)&st);
        cd_track_start = (DWORD)st.dwReturn;
        set.dwTimeFormat = MCI_FORMAT_TMSF;
        mciSendCommand(cd_open.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT, (DWORD_PTR)&set);
        st.dwItem = MCI_STATUS_LENGTH;
        mciSendCommand(cd_open.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT,
                       (DWORD_PTR)&st);
        /* a track's length comes back as MSF */
        m = MCI_MSF_MINUTE(st.dwReturn);
        s = MCI_MSF_SECOND(st.dwReturn);
        f = MCI_MSF_FRAME(st.dwReturn);
        cd_track_length = (m * 60 + s) * 1000 + f * 1000 / 75;
        /* one frame before the end */
        if (f != 0) {
            f--;
        } else {
            f = 74;
            if (s == 0) {
                m--;
                s = 59;
            } else {
                s--;
            }
        }
        /* BUG: the start's frames are (ms % 1000) / 75, not * 75 / 1000 */
        play.dwFrom = MCI_MAKE_TMSF(track, start_ms / 60000, start_ms % 60000 / 1000,
                                    start_ms % 1000 / 75);
        play.dwTo = MCI_MAKE_TMSF(track, m, s, f);
        if (mciSendCommand(cd_open.wDeviceID, MCI_PLAY, MCI_FROM | MCI_TO, (DWORD_PTR)&play) == 0) {
            cd_playing = 1;
            return cd_track_length;
        }
    }
    return 600000;
}

/* 0x0040e760 */
DWORD cd_play(int track)
{
    return cd_play_from(track, 0);
}

/* 0x0040e770: seconds left in the track playing, or -1 */
int cd_seconds_left(void)
{
    MCI_SET_PARMS set;
    MCI_STATUS_PARMS st;
    DWORD err;

    if (cd_present && cd_playing) {
        set.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
        mciSendCommand(cd_open.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT, (DWORD_PTR)&set);
        st.dwItem = MCI_STATUS_POSITION;
        err = mciSendCommand(cd_open.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT,
                             (DWORD_PTR)&st);
        set.dwTimeFormat = MCI_FORMAT_TMSF;
        mciSendCommand(cd_open.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT, (DWORD_PTR)&set);
        if (!err)
            return (int)((cd_track_length - (DWORD)st.dwReturn + cd_track_start) / 1000);
    }
    return -1;
}

/* 0x0040e830: stop the CD; the ms played of the track, or -1 */
int cd_stop(void)
{
    MCI_SET_PARMS set;
    MCI_STATUS_PARMS st;
    DWORD err;

    if (cd_present && cd_playing) {
        set.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
        mciSendCommand(cd_open.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT, (DWORD_PTR)&set);
        st.dwItem = MCI_STATUS_POSITION;
        err = mciSendCommand(cd_open.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT,
                             (DWORD_PTR)&st);
        mciSendCommand(cd_open.wDeviceID, MCI_STOP, MCI_WAIT, 0);
        set.dwTimeFormat = MCI_FORMAT_TMSF;
        mciSendCommand(cd_open.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT, (DWORD_PTR)&set);
        cd_playing = 0;
        if (!err)
            return (int)((DWORD)st.dwReturn - cd_track_start);
    }
    return -1;
}

/* 0x0040e8f0 */
DWORD cd_resume(int track, int start_ms)
{
    return cd_play_from(track, start_ms);
}

/* 0x0040e910 */
void cd_stop_now(void)
{
    if (cd_present)
        mciSendCommand(cd_open.wDeviceID, MCI_STOP, MCI_WAIT, 0);
}

/* 0x0040e930 */
int cd_is_present(void)
{
    return cd_present;
}

/* 0x0040e940 */
int sound_get_mode(void)
{
    return sound_mode;
}

/* 0x0040e950 */
void sound_set_mode(int mode)
{
    sound_stop();
    if (mode != sound_mode) {
        if (loop_data) {
            global_free_ptr(loop_data);
            loop_data = NULL;
        }
        sound_free_effects();
        sound_mode = mode;
        if (mode == 2) {
            HCURSOR old = SetCursor(LoadCursor(NULL, IDC_WAIT));
            sound_load_effects();
            SetCursor(old);
        }
    }
}

MATCH_PAD(sound_play_loop, 3)
/* 0x0040e9d0: loop a WAV from RLOOPS (in music mode); the same loop goes on undisturbed */
void sound_play_loop(const char *name)
{
    void *old;
    void *data;
    UINT flags;

    if (sound_mode != 0)
        return;
    data = loop_data;
    if (data && strcmp(name, loop_name) == 0) {
        old = NULL;
        flags = SND_NOSTOP;
    } else {
        old = data;
        loop_data = data = wav_load(path_join(loops_dir, name));
        if (data == NULL) {
            /* not enough memory with the old one loaded: stop it, free it, try again */
            sound_stop();
            if (old) {
                global_free_ptr(old);
                old = NULL;
            }
            data = wav_load(path_join(loops_dir, name));
        }
        strcpy(loop_name, name);
        flags = 0;
    }
    loop_data = data;
    if (data)
        sndPlaySound((LPCSTR)data, flags | SND_ASYNC | SND_NODEFAULT | SND_MEMORY | SND_LOOP);
#ifndef MATCHING
    sound_loop_on = data != NULL;
#endif
    if (old)
        global_free_ptr(old);
}

/* 0x0040eb00 */
void sound_stop(void)
{
    sndPlaySound(NULL, SND_ASYNC);
#ifndef MATCHING
    sound_loop_on = 0;
#endif
}

/* protos-skip: sound_replay_loop */
#ifndef MATCHING
/* port: start the last loop again (the title's or an end screen's, which losing the focus
 * stopped; see main_wnd_proc's WM_ACTIVATEAPP) */
void sound_replay_loop(void)
{
    if (sound_mode == 0 && loop_data) {
        sndPlaySound((LPCSTR)loop_data, SND_ASYNC | SND_NODEFAULT | SND_MEMORY | SND_LOOP);
        sound_loop_on = 1;
    }
}
#endif

/* 0x0040eb10: play an effect of a kind (in effects mode); variant -1 picks one at random */
void sound_effect(int kind, int variant)
{
    int first, n;
    UINT flags;
    BOOL ok;

    if (sound_mode != 2)
        return;
    if (kind == 1) {
        if (timeGetTime() - effect_time < 500)
            return;
        effect_time = timeGetTime();
    }
    switch (kind) {
    case 0: first = 0;  n = 3; break;
    case 1: first = 3;  n = 2; break;
    case 2: first = 5;  n = 2; break;
    case 3: first = 7;  n = 1; break;
    case 4: first = 9;  n = 1; break;
    case 5: first = 8;  n = 1; break;
    case 6: first = 10; n = 6; break;
    case 7: first = 16; n = 1; break;
    default: return;
    }
    /* BUG: variant == n is allowed, one past the kind's effects */
    if (variant != -1 && n >= variant)
        first += variant;
    else
        first += rand() * n / 32768;
    flags = SND_ASYNC;
    if ((kind == 0 && last_effect != 0) || (kind < 6 && last_effect == 6))
        flags = SND_ASYNC | SND_NOSTOP;
    if (sound_effects[first].preload == 1 && sound_effects[first].data)
        ok = sndPlaySound((LPCSTR)sound_effects[first].data, flags | SND_MEMORY);
    else
        ok = sndPlaySound(path_join(effects_dir, sound_effects[first].name), flags | SND_NODEFAULT);
    if (ok)
        last_effect = kind;
}

/* 0x0040ec60: read a whole file into global memory; NULL on failure */
void *wav_load(const char *path)
{
    HMMIO h;
    LONG size;
    BYTE *p = NULL;

    if ((h = mmioOpen((LPSTR)path, NULL, 0)) != NULL) {
        size = mmioSeek(h, 0, SEEK_END);
        p = (BYTE *)GlobalLock(GlobalAlloc(GMEM_MOVEABLE | GMEM_SHARE, size));
        if (p != NULL) {    /* BUG: else the file is left open */
            mmioSeek(h, 0, SEEK_SET);
            if (mmioRead(h, (HPSTR)p, size) != size) {
                global_free_ptr(p);
                p = NULL;
            }
            mmioClose(h, 0);
        }
    }
    return p;
}
