/*
 * Copyright (C) 2026 Microsoft / Neverball authors / Jānis Rūcis
 *
 * NEVERBALL is  free software; you can redistribute  it and/or modify
 * it under the  terms of the GNU General  Public License as published
 * by the Free  Software Foundation; either version 2  of the License,
 * or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT  ANY  WARRANTY;  without   even  the  implied  warranty  of
 * MERCHANTABILITY or  FITNESS FOR A PARTICULAR PURPOSE.   See the GNU
 * General Public License for more details.
 */

#ifdef _DEBUG
#include <assert.h>
#endif

#ifndef __EMSCRIPTEN__
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
#define SDL_ENABLE_OLD_NAMES
#include <SDL3/SDL.h>
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_oldnames.h>
#elif _WIN32 && __MINGW32__
#include <SDL2/SDL.h>
#elif _WIN32 && _MSC_VER
#include <SDL.h>
#elif _WIN32
#error Security compilation error: No target include file in path for Windows specified!
#else
#include <SDL.h>
#endif

#define OV_EXCLUDE_STATIC_CALLBACKS
#if defined(__WII__)
#include <tremor/ivorbiscodec.h>
#include <tremor/ivorbisfile.h>
#else
#include <vorbis/codec.h>
#include <vorbis/vorbisfile.h>
#endif

#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "dbg_config.h"

#include "accessibility.h"
#include "config.h"
#include "audio.h"
#include "common.h"
#include "fs.h"
#include "fs_ov.h"
#include "log.h"

#if _DEBUG && _MSC_VER
#ifndef _CRTDBG_MAP_ALLOC
#pragma message(__FILE__": Missing _CRT_MAP_ALLOC, recreate: _CRTDBG_MAP_ALLOC + crtdbg.h")
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#endif
#endif

#ifdef _MSC_VER
#pragma comment(lib, "libogg.lib")
#pragma comment(lib, "libvorbis_static.lib")
#pragma comment(lib, "libvorbisfile_static.lib")
#endif

/*---------------------------------------------------------------------------*/

#if NB_HAVE_PB_BOTH==1
//#define NB_PB_AUDIO_HIGH_PERF 1
#endif

#if defined(__WII__)
#define AUDIO_RATE 32000
#else
#define AUDIO_RATE 44100
#endif
#define AUDIO_CHAN 2

struct voice
{
    int transition_ready;
    int eof;

    OggVorbis_File  vf;
    float          amp;
    float         damp;
    int           chan;
    int           play;
    int           loop;
    char         *name;
    struct voice *next;
};

/*
 * SDL3 uses only for SDL_LockAudioStream(), neither SDL_LockAudioDevice() nor
 * SDL_UnlockAudioDevice().
 * - Ersohn Styne
 */
static int lock_hold;

/*
 * SDL3 uses only for SDL_PauseAudioDevice() and SDL_ResumeAudioDevice().
 * - Ersohn Styne
 */
static int   audio_paused    = 0;
static int   audio_state     = 0;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
static SDL_AudioStream *audio_device_stream;
#else
static int audio_device_id = -1;
#endif

static float master_vol   = 1.0f;
static float sound_vol    = 1.0f;
static float music_vol    = 1.0f;
static float narrator_vol = 1.0f;

static int   incomecall_state = 0;
static float incomecall_amp   = 0.0f;
static float incomecall_damp  = 0.0f;

static SDL_AudioSpec spec;

/* HACK: Have fun using AudioDevice for MSVC++ */
static SDL_AudioSpec device_spec;

#if defined(__WII__)
#define VOICE_CACHE_COUNT 16

#define SDL_OpenAudioDevice(_name, _capture, _req, _res, _changes) \
        SDL_OpenAudio(_req, _res)

#define SDL_PauseAudioDevice(_devid, _paused) \
        SDL_PauseAudio(_paused)

#define SDL_CloseAudioDevice(_devid) \
        SDL_CloseAudio()

static struct voice *voice_cache[VOICE_CACHE_COUNT];
#elif NB_PB_AUDIO_HIGH_PERF==1
#define VOICE_CACHE_COUNT 16
static struct voice *voice_cache[VOICE_CACHE_COUNT];
#endif

/* INTENSE DANGER! (BGM) */
static char          voices_queue_intensedanger_filename[256];
/* INTENSE DANGER! (BGM) */
static char          voices_music_intensedanger_filename_expected[256];
/* INTENSE DANGER! (BGM) */
static char         *voices_music_intensedanger_filename = NULL;
/* INTENSE DANGER! (BGM) */
static int           voices_music_intensedanger_loop = 0;
/* INTENSE DANGER! (BGM) */
static float         voices_music_intensedanger_amp = 0.0f;
/* INTENSE DANGER! (BGM) */
static float         voices_music_intensedanger_damp = 0.0f;
/* INTENSE DANGER! (BGM) */
static struct voice *voices_music_intensedanger = NULL;
/* INTENSE DANGER! (BGM) */
static struct voice *voices_queue_intensedanger = NULL;

/* Normal BGM */
static char          voices_queue_filename[256];
/* Normal BGM */
static char          voices_music_filename_expected[256];
/* Normal BGM */
static char         *voices_music_filename = NULL;
/* Normal BGM */
static int           voices_music_loop = 1;
/* Normal BGM */
static float         voices_music_amp = 0.0f;
/* Normal BGM */
static float         voices_music_damp = 0.0f;
/* Normal BGM */
static struct voice *voices_music = NULL;
/* Normal BGM */
static struct voice *voices_queue = NULL;

static struct voice *voices_sfx       = NULL;
static struct voice *voices_narrators = NULL;
static struct voice *voices_ambient   = NULL;
static short        *buffer           = NULL;

static ov_callbacks callbacks = {
    fs_ov_read, fs_ov_seek, fs_ov_close, fs_ov_tell
};

/*---------------------------------------------------------------------------*/

#define SOUND_VOICE_COUNT 2

#define LOGF_VOLUME(v) ((float) powf((v), 2.0f))
#define LOG_VOLUME(v)  ((float) pow((double) (v), 2.0))

#define MIX(d, s) (d) = (short) CLAMP(-32768, (int) (d) + (int) (s), 32767)

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
static int voice_step(struct voice *V, float volume, SDL_AudioStream *stream, int length)
#else
static int voice_step(struct voice *V, float volume, Uint8 *stream, int length)
#endif
{
    if (audio_paused || !stream) return 0;

    int order = 0;

    int i, b = 0, n = 1, c = 0, r = 0;

    /* Compute the total request size for the current stream. */

    switch (V->chan) {
        case 1: r = length / 2; break;
        case 2: r = length;     break;

        default: return 1;
    }

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
#define AUDIO_VOICE_STEP_OBUF_SAFE_FREE(_p) \
    do if (_p) { free(_p); _p = NULL; } while (0)

    short *obuf = (short *) calloc(r, sizeof (short));
    if (!obuf) return 1;
#else
    short *obuf = (short *) stream;
#endif
    char  *ibuf = (char  *) buffer;

    /* While data is coming in and data is still needed... */

    while (n > 0 && r > 0)
    {
        /* Read audio from the stream. */
#if defined(__WII__)
        if ((n = (int) ov_read(&V->vf, ibuf, r, &b)) > 0)
#else
        if ((n = (int) ov_read(&V->vf, ibuf, r, order, 2, 1, &b)) > 0)
#endif
        {
            /* Mix mono audio. */

            if (V->chan == 1)
                for (i = 0; i < n / 2; i += 1)
                {
                    short M = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i]);

                    MIX(obuf[c], M); c++;
                    MIX(obuf[c], M); c++;

                    V->amp = CLAMP(0, V->amp + V->damp, 1);
                }

            /* Mix stereo audio. */

            if (V->chan == 2)
                for (i = 0; i < n / 2; i += 2)
                {
                    short L = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 0]);
                    short R = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 1]);

                    MIX(obuf[c], L); c++;
                    MIX(obuf[c], R); c++;

                    V->amp = CLAMP(0, V->amp + V->damp, 1);
                }

            /* Mix 2.1 surround audio. */

            if (V->chan == 3)
                for (i = 0; i < n / 2; i += 3)
                {
                    /*
                     * 2.1 SURROUND CHANNEL MAPPING ORDER
                     *
                     * 1: Left
                     * 2: Right
                     * 3: LFE (Low Frequency Effects)
                     */

                    short FL  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 0]);
                    short FR  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 1]);
                    short LFE = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 2]);

                    /* quad to stereo. */

                    short L = 0, R = 0;

                    MIX(L, FL);
                    MIX(R, FR);

                    MIX(obuf[c], L); c++;
                    MIX(obuf[c], R); c++;

                    V->amp = CLAMP(0, V->amp + V->damp, 1);
                }

            /* Mix quad audio. */

            if (V->chan == 4)
                for (i = 0; i < n / 2; i += 4)
                {
                    short FL = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 0]);
                    short FR = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 1]);
                    short BL = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 2]);
                    short BR = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 3]);

                    /* quad to stereo. */

                    short L = 0, R = 0;

                    MIX(L, FL + BL);
                    MIX(R, FR + BR);

                    MIX(obuf[c], L); c++;
                    MIX(obuf[c], R); c++;

                    V->amp = CLAMP(0, V->amp + V->damp, 1);
                }

            /* Mix 4.1 surround audio. */

            if (V->chan == 5)
                for (i = 0; i < n / 2; i += 5)
                {
                    /*
                     * 4.1 SURROUND CHANNEL MAPPING ORDER
                     *
                     * 1: Left
                     * 2: Right
                     * 3: Left Back
                     * 4: Right Back
                     * 5: LFE (Low Frequency Effects)
                     */

                    short FL  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 0]);
                    short FR  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 1]);
                    short BL  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 2]);
                    short BR  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 3]);
                    short LFE = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 4]);

                    /* 4.1 surround to stereo. */

                    short L = 0, R = 0;

                    MIX(L, FL + BL);
                    MIX(R, FR + BR);

                    MIX(obuf[c], L); c++;
                    MIX(obuf[c], R); c++;

                    V->amp = CLAMP(0, V->amp + V->damp, 1);
                }

            /* Mix 5.1 surround audio. */

            if (V->chan == 6)
                for (i = 0; i < n / 2; i += 6)
                {
                    /*
                     * 5.1 SURROUND CHANNEL MAPPING ORDER
                     *
                     * 1: Left
                     * 2: Center
                     * 3: Right
                     * 4: Left Surround
                     * 5: Right Surround
                     * 6: LFE (Low Frequency Effects)
                     */

                    short FL  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 0]);
                    short FC  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 1]);
                    short FR  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 2]);
                    short SL  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 3]);
                    short SR  = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 4]);
                    short LFE = (short) (LOGF_VOLUME(V->amp) * volume * buffer[i + 5]);

                    /* 5.1 surround to stereo. */

                    short L = 0, R = 0;

                    MIX(L, FC + FL + SL);
                    MIX(R, FC + FR + SR);

                    MIX(obuf[c], L); c++;
                    MIX(obuf[c], R); c++;

                    V->amp = CLAMP(0, V->amp + V->damp, 1);
                }

            r -= n;
        }
        else
        {
            /* We're at EOF.  Loop or end the voice. */

            if (V->loop)
            {
                ov_raw_seek(&V->vf, 0);
                n = 1;
            }
            else if (!V->loop)
            {
                V->eof = 1;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
                AUDIO_VOICE_STEP_OBUF_SAFE_FREE(obuf);
#endif
                return 1;
            }
        }
    }

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_PutAudioStreamData(stream, obuf, r);
    AUDIO_VOICE_STEP_OBUF_SAFE_FREE(obuf);
#endif

    return 0;
}

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
void voice_free(struct voice *V);
#endif
static struct voice *voice_init(const char *filename, float a)
{
    struct voice *V = NULL;
    fs_file       fp;

    if (!filename || !*filename)
        return NULL;

    if (strlen(filename) < 4 && str_ends_with(filename, ".ogg"))
        return NULL;

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
    int i;

    /* Search cache for voice */

    for (i = 0; i < VOICE_CACHE_COUNT; i++)
    {
        if (voice_cache[i] != NULL)
        {
            if (strcmp(filename, voice_cache[i]->name) == 0)
            {
                V = voice_cache[i];

                V->transition_ready = 0;

                V->amp  = a;
                V->damp = 0;
                V->play = 1;
                V->loop = 0;
                ov_raw_seek(&V->vf, 0);
                return V;
            }
        }
    }
#endif

    /* Allocate and initialize a new voice structure. */

    if ((V = (struct voice *) calloc(1, sizeof (struct voice))))
    {
        /* Note the name. */

        if (!(V->name = strdup(filename)))
        {
            free(V->name); V->name = NULL;
            return NULL;
        }

        /* Attempt to open the named Ogg stream. */

        if ((fp = fs_open_read(filename)))
        {
            if (ov_open_callbacks(fp, &V->vf, NULL, 0, callbacks) == 0)
            {
                vorbis_info *info = ov_info(&V->vf, -1);

                /* On success, configure the voice. */

                V->transition_ready = 0;
                V->eof = 0;

                V->amp  = a;
                V->damp = 0;
                V->chan = info->channels;
                V->play = 1;
                V->loop = 0;

                if (V->amp > 1.0f) V->amp = 1.0;
                if (V->amp < 0.0f) V->amp = 0.0;

                /* The file will be closed when the Ogg is cleared. */
                goto audio_voice_init_fs_open_read_done;
            }
            else fs_close(fp);
        }
    }

audio_voice_init_fs_open_read_done:

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
    /* Put it in the cache */

    for (i = 0; i < VOICE_CACHE_COUNT; i++)
    {
        if (voice_cache[i] == NULL && V)
        {
            voice_cache[i] = V;
            return V;
        }
    }

    /* Replace a voice that isn't playing */

    for (i = 0; i < VOICE_CACHE_COUNT; i++)
    {
        if (voice_cache[i] != NULL && V && !voice_cache[i]->play)
        {
            voice_free(voice_cache[i]);
            voice_cache[i] = V;
            return V;
        }
    }
#endif

    return V;
}

void voice_free(struct voice *V)
{
    if (V)
    {
        V->play = 0;
        ov_clear(&V->vf);

        free(V->name); V->name = NULL;
        free(V); V = NULL;
    }
}

#if !defined(__WII__)
static void voice_quit(struct voice *V)
{
    struct voice *VP, *VN;

    for (VP = V; VP; )
    {
        VN = VP->next;
        voice_free(VP); VP = VN;
    }
}
#endif

/*---------------------------------------------------------------------------*/

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
static void audio_step(void *data, SDL_AudioStream *stream, int length, int len_total)
#else
static void audio_step(void *data, Uint8 *stream, int length)
#endif
{
    while (lock_hold) {}
    lock_hold = 1;

    struct voice *Vs[SOUND_VOICE_COUNT] = {
        voices_sfx,
        voices_narrators
    };

    struct voice *VPs[SOUND_VOICE_COUNT] = {
        NULL,
        NULL
    };

    float voices_vols[SOUND_VOICE_COUNT] = {
        sound_vol,
        narrator_vol
    };

    /* Zero the output buffer. */

    memset(stream, 0, length);

    /* Reload music queue. */

    if (!voices_queue_intensedanger)
        voices_queue_intensedanger = voice_init(voices_queue_intensedanger_filename, 0.0f);
    if (!voices_queue)
        voices_queue = voice_init(voices_queue_filename, 0.0f);

    /* Mix the background music. (INTENSE DANGER BGM) */

    if (voices_music_intensedanger)
    {
        if (voices_music_intensedanger_loop)
            voices_music_intensedanger->loop = voices_music_intensedanger_loop;

        if (voices_music_intensedanger->play && voices_music_intensedanger->damp > 0 &&
            (!voices_music ? 1 : voices_music->damp < 0))
            /* Wait for main background music. */;
        else if (voices_music_intensedanger->play &&
                 voice_step(voices_music_intensedanger, music_vol * incomecall_amp, stream, length))
        {
            if (voices_music_intensedanger->eof)
            {
                /* Done! */

                SAFECPY(voices_music_intensedanger_filename_expected, "");

                if (voices_music_intensedanger_filename)
                {
                    free(voices_music_intensedanger_filename);
                    voices_music_intensedanger_filename = NULL;
                }
            }

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
            voices_music_intensedanger->play = 0;
#else
            voice_free(voices_music_intensedanger);
#endif

            if (voices_queue_intensedanger)
            {
                if (voices_queue_intensedanger->name)
                    SAFECPY(voices_music_intensedanger_filename_expected, voices_queue_intensedanger->name);

                if (voices_music_intensedanger_filename)
                {
                    free(voices_music_intensedanger_filename);
                    voices_music_intensedanger_filename = NULL;
                }

                voices_music_intensedanger_filename = strdup(voices_queue_intensedanger->name);

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
                voice_free(voices_music_intensedanger);
#endif
                voices_music_intensedanger       = voices_queue_intensedanger;
                voices_music_intensedanger->play = 1;
                voices_music_intensedanger->loop = 1;
                voices_music_intensedanger->amp  = voices_music_intensedanger_amp;
                voices_music_intensedanger->damp = voices_music_intensedanger_damp;
                voices_queue_intensedanger = NULL;
                SAFECPY(voices_queue_intensedanger_filename, "");
                voices_music_intensedanger_loop = 1;
            }
#if !defined(__WII__) && NB_PB_AUDIO_HIGH_PERF!=1
            else voices_music_intensedanger = NULL;
#endif
        }
        else if (voices_music_intensedanger->play)
        {
            if (voices_music_intensedanger->amp == voices_music_intensedanger_amp)
                voices_music_intensedanger_amp = CLAMP(0, voices_music_intensedanger_amp + voices_music_intensedanger->damp, 1);
            else
                voices_music_intensedanger_amp = voices_music_intensedanger->amp;
        }

        /* If the track has faded out and transition ready, move to a queued track. */

        if (voices_music_intensedanger && voices_music_intensedanger->transition_ready &&
            voices_music_intensedanger->amp <= 0.0f && voices_music_intensedanger->damp < 0.0f &&
            voices_queue_intensedanger)
        {
#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
            voices_music_intensedanger->play = 0;
#else
            voice_free(voices_music_intensedanger);
#endif

            if (voices_queue_intensedanger)
            {
                if (voices_queue_intensedanger->name)
                    SAFECPY(voices_music_intensedanger_filename_expected, voices_queue_intensedanger->name);

                if (voices_music_intensedanger_filename)
                {
                    free(voices_music_intensedanger_filename);
                    voices_music_intensedanger_filename = NULL;
                }

                voices_music_intensedanger_filename = strdup(voices_queue_intensedanger->name);

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
                voice_free(voices_music_intensedanger);
#endif
                voices_music_intensedanger = voices_queue_intensedanger;
                voices_queue_intensedanger = NULL;
            }
        }
    }

    /* Track is not playing, so move to a queued track. */

    else if (voices_queue_intensedanger && voices_music_intensedanger &&
             voices_music_intensedanger->transition_ready)
    {
        if (voices_queue_intensedanger->name)
            SAFECPY(voices_music_intensedanger_filename_expected, voices_queue_intensedanger->name);

        if (voices_music_intensedanger_filename)
        {
            free(voices_music_intensedanger_filename);
            voices_music_intensedanger_filename = NULL;
        }

        voices_music_intensedanger_filename = strdup(voices_queue_intensedanger->name);

        voices_music_intensedanger = voices_queue_intensedanger;
        voices_queue_intensedanger = NULL;
    }

    /* Missing voice, restart! */

    else if (!voices_music_intensedanger)
    {
        if (voices_music_intensedanger_filename &&
            strcmp(voices_music_intensedanger_filename, voices_music_intensedanger_filename_expected) == 0)
        {
            if ((voices_music_intensedanger = voice_init(voices_music_intensedanger_filename, 0.0f)))
                voices_music_intensedanger->damp = voices_music_intensedanger_damp;
        }
        else if ((voices_music_intensedanger = voice_init(voices_music_intensedanger_filename_expected, 0.0f)))
            voices_music_intensedanger->damp = voices_music_intensedanger_damp;

        if (voices_music_intensedanger)
            voices_music_intensedanger->loop = voices_music_intensedanger_loop;
    }

    /* Mix the background music. (Normal BGM) */

    if (voices_music)
    {
        if (voices_music_loop)
            voices_music->loop = voices_music_loop;

        if (voices_music->play &&
            voice_step(voices_music, music_vol * incomecall_amp, stream, length))
        {
            if (voices_music->eof)
            {
                /* Done! */

                SAFECPY(voices_music_filename_expected, "");

                if (voices_music_filename)
                {
                    free(voices_music_filename);
                    voices_music_filename = NULL;
                }
            }

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
            voices_music->play = 0;
#else
            voice_free(voices_music);
#endif

            if (voices_queue)
            {
                if (voices_queue->name)
                    SAFECPY(voices_music_filename_expected, voices_queue->name);

                if (voices_music_filename)
                {
                    free(voices_music_filename);
                    voices_music_filename = NULL;
                }

                voices_music_filename = strdup(voices_queue->name);

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
                voice_free(voices_music);
#endif
                voices_music       = voices_queue;
                voices_music->play = 1;
                voices_music->loop = 1;
                voices_music->amp  = voices_music_amp;
                voices_music->damp = voices_music_damp;
                voices_queue = NULL;
                SAFECPY(voices_queue_filename, "");
                voices_music_loop = 1;
            }
#if !defined(__WII__) && NB_PB_AUDIO_HIGH_PERF!=1
            else voices_music = NULL;
#endif
        }
        else if (voices_music->play)
        {
            if (voices_music->amp == voices_music_amp)
                voices_music_amp = CLAMP(0, voices_music_amp + voices_music->damp, 1);
            else
                voices_music_amp = voices_music->amp;
        }

        /* If the track has faded out and transition ready, move to a queued track. */

        if (voices_music && voices_music->transition_ready &&
            voices_music->amp <= 0.0f && voices_music->damp < 0.0f &&
            voices_queue)
        {
#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
            voices_music->play = 0;
#else
            voice_free(voices_music);
#endif

            if (voices_queue)
            {
                if (voices_queue->name)
                    SAFECPY(voices_music_filename_expected, voices_queue->name);

                if (voices_music_filename)
                {
                    free(voices_music_filename);
                    voices_music_filename = NULL;
                }

                voices_music_filename = strdup(voices_queue->name);

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
                voice_free(voices_music);
#endif
                voices_music = voices_queue;
                voices_queue = NULL;
            }
        }
    }

    /* Track is not playing, so move to a queued track. */

    else if (voices_queue && voices_music &&
             voices_music->transition_ready)
    {
        if (voices_queue->name)
            SAFECPY(voices_music_filename_expected, voices_queue->name);

        if (voices_music_filename)
        {
            free(voices_music_filename);
            voices_music_filename = NULL;
        }

        voices_music_filename = strdup(voices_queue->name);

        voices_music = voices_queue;
        voices_queue = NULL;
    }

    /* Missing voice, restart! */

    else if (!voices_music)
    {
        if (voices_music_filename &&
            strcmp(voices_music_filename, voices_music_filename_expected) == 0)
        {
            if ((voices_music = voice_init(voices_music_filename, 0.0f)))
                voices_music->damp = voices_music_damp;
        }
        else if ((voices_music = voice_init(voices_music_filename_expected, 0.0f)))
            voices_music->damp = voices_music_damp;

        if (voices_music)
            voices_music->loop = voices_music_loop;
    }

    /* Mix the background ambient. */

    if (voices_ambient)
    {
        if (voices_ambient->play &&
            voice_step(voices_ambient, (1.0f - music_vol) * sound_vol, stream, length)) {
#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
            voices_ambient->play = 0;
#else
            voice_free(voices_ambient);
            voices_ambient = NULL;
#endif
        }
    }

    /* Iterate over all active sound voices. */

    for (int i = 0; i < SOUND_VOICE_COUNT; i++)
        while (Vs[i])
        {
            /* Mix this sound voice. */

            if (Vs[i]->play && voice_step(Vs[i], voices_vols[i], stream, length))
            {
                /* Delete a success voice... */

                struct voice *VT = Vs[i];

                if (VPs[i])
                    Vs[i] = VPs[i]->next = Vs[i]->next;
                else switch (i)
                {
                    case 0: Vs[i] = voices_sfx       = Vs[i]->next; break;
                    case 1: Vs[i] = voices_narrators = Vs[i]->next; break;
                }

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
                VT->play = 0;
#else
                voice_free(VT);
                VT = NULL;
#endif
            }
            else
            {
                /* ... or continue to the next. */

                VPs[i] = Vs[i];
                Vs[i]  = Vs[i]->next;
            }
        }

    lock_hold = 0;
}

/*---------------------------------------------------------------------------*/

int audio_available(void)
{
    return audio_state;
}

/*---------------------------------------------------------------------------*/

void audio_init(void)
{
    if (audio_state) return;
    if (accessibility_get_d(ACCESSIBILITY_SLOWDOWN) < 40)
        return;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
#else
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
#endif
    {
        log_printf("Failure to initialize audio (%s)\n", SDL_GetError());
        audio_state = 0; return;
    }

    /* Configure the audio. */

    memset(&device_spec, 0, sizeof (device_spec));
    memset(&spec,        0, sizeof (spec));

    device_spec.channels = AUDIO_CHAN;
    device_spec.freq     = AUDIO_RATE * (float) (accessibility_get_d(ACCESSIBILITY_SLOWDOWN) / 100.0f);

    spec.channels = AUDIO_CHAN;
    spec.freq     = AUDIO_RATE * (float) (accessibility_get_d(ACCESSIBILITY_SLOWDOWN) / 100.0f);

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    device_spec.format = SDL_AUDIO_S16LE;
    spec.format        = SDL_AUDIO_S16LE;
#else
    device_spec.format   = AUDIO_S16;
    device_spec.samples  = config_get_d(CONFIG_AUDIO_BUFF);
    device_spec.callback = audio_step;
    spec.format          = AUDIO_S16;
    spec.samples         = config_get_d(CONFIG_AUDIO_BUFF);
    spec.callback        = audio_step;
#endif

    /* Allocate an input buffer. */

    if ((buffer = (short *) malloc(config_get_d(CONFIG_AUDIO_BUFF) * 4)))
    {
        /**
         * Start the audio thread.
         */

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        if ((audio_device_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio_step, NULL)))
#else
        audio_device_id = -1;
        if ((audio_device_id = SDL_OpenAudioDevice(
            0,
            0,
            &spec, &device_spec,
            0
        )) > 0)
#endif
        {
            audio_state = 1;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_ResumeAudioStreamDevice(audio_device_stream);
#else
            SDL_PauseAudioDevice(audio_device_id, 0);
#endif
        }
        else log_errorf("Failure to open audio device (%s)\n", GAMEDBG_GETSTRERROR_CHOICES_SDL);
    }

    if (audio_state == 0)
    {
        free(buffer);
        buffer = NULL;

        return;
    }

    /* Set the initial volumes. */

    audio_volume(CLAMP(0, config_get_d(CONFIG_MASTER_VOLUME),   10),
                 CLAMP(0, config_get_d(CONFIG_SOUND_VOLUME),    10),
                 CLAMP(0, config_get_d(CONFIG_MUSIC_VOLUME),    10),
                 CLAMP(0, config_get_d(CONFIG_NARRATOR_VOLUME), 10));

    audio_music_call_end(1.0f);
}

void audio_free(void)
{
    if (!audio_state) return;

    struct voice *V;

    /* Halt the audio thread. */

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    if (audio_state)
        SDL_DestroyAudioStream(audio_device_stream);

    audio_device_stream = NULL;
#else
    if (audio_state)
        SDL_CloseAudioDevice(audio_device_id);

    audio_device_id = -1;
#endif

    /* Release the input buffer. */

    if (buffer)
    {
        free(buffer);
        buffer = NULL;
    }

    /* Free the voices. */

#if !defined(__WII__) && NB_PB_AUDIO_HIGH_PERF==1
    for (int i = 0; i < VOICE_CACHE_COUNT; i++)
    {
        if (voice_cache[i])
        {
            voice_quit(voice_cache[i]);
            voice_cache[i] = NULL;
        }
    }
#else

    /* HACK: Compressed as macro function. - Ersohn Styne */
#define AUDIO_QUIT_FREE_VOICES(_v)                                           \
    do {                                                                     \
        if (_v) {                                                            \
            voice_quit(_v);                                                  \
            _v = NULL;                                                       \
        }                                                                    \
        if (_v)                                                              \
            log_errorf("Potentional leak: " #_v ": freeing voice buffer\n"); \
        for (V = _v; V;) {                                                   \
            struct voice *N = V ? V->next : NULL;                            \
            voice_free(V);                                                   \
            V = N;                                                           \
        }                                                                    \
    } while (0)

    /* vvv AFTER REPLACE vvv */

    AUDIO_QUIT_FREE_VOICES(voices_music_intensedanger);
    AUDIO_QUIT_FREE_VOICES(voices_queue_intensedanger);
    AUDIO_QUIT_FREE_VOICES(voices_music);
    AUDIO_QUIT_FREE_VOICES(voices_queue);
    AUDIO_QUIT_FREE_VOICES(voices_ambient);
    AUDIO_QUIT_FREE_VOICES(voices_sfx);
    AUDIO_QUIT_FREE_VOICES(voices_narrators);

#undef AUDIO_QUIT_FREE_VOICES

#endif

    SDL_QuitSubSystem(SDL_INIT_AUDIO);

    audio_state = 0;
}

void audio_suspend(void)
{
    if (audio_paused) return;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    while (lock_hold) {}

    lock_hold = 1;
    SDL_LockAudioStream(audio_device_stream);
    SDL_PauseAudioStreamDevice(audio_device_stream);
    SDL_UnlockAudioStream(audio_device_stream);
    lock_hold = 0;
#endif

    audio_paused = 1;
}

void audio_resume(void)
{
    if (!audio_paused) return;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    while (lock_hold) {}

    lock_hold = 1;
    SDL_LockAudioStream(audio_device_stream);
    SDL_ResumeAudioStreamDevice(audio_device_stream);
    SDL_UnlockAudioStream(audio_device_stream);
    lock_hold = 0;
#endif

    audio_paused = 0;
}

/*---------------------------------------------------------------------------*/

void audio_play(const char *filename, float a)
{
    /* Can't play game sound, master volume or sound volume was set to 0. */

    if (config_get_d(CONFIG_MASTER_VOLUME) == 0 ||
        config_get_d(CONFIG_SOUND_VOLUME)  == 0 || a <= 0.0f) return;

    if (audio_state && !audio_paused && config_get_d(CONFIG_SOUND_VOLUME))
    {
        if (!filename || !filename[0])
        {
            log_errorf("filename returned 0!\n");
            return;
        }

        while (lock_hold) {}
        struct voice *VSFX;

        /* If we're already playing this sound, preempt the running copy. */

        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        {
            for (VSFX = voices_sfx; VSFX; VSFX = VSFX->next)
                if (VSFX->name && strcmp(VSFX->name, filename) == 0)
                {
                    ov_raw_seek(&VSFX->vf, 0);

                    VSFX->amp = a;

                    if (VSFX->amp > 1.0f) VSFX->amp = 1.0;
                    if (VSFX->amp < 0.0f) VSFX->amp = 0.0;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
                    SDL_UnlockAudioStream(audio_device_stream);
#endif
                    lock_hold = 0;
                    return;
                }
        }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;

        /* Create a new voice structure. */

        if ((VSFX = voice_init(filename, a)))
        {
            /* Add it to the list of sounding voices. */

            lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_LockAudioStream(audio_device_stream);
#endif
            {
                VSFX->next = voices_sfx;
                voices_sfx = VSFX;
            }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_UnlockAudioStream(audio_device_stream);
#endif
            lock_hold = 0;
        }
    }
    else if (!audio_state && !audio_paused)
    {
        log_errorf("Failure to open audio file!: %s / Audio must be initialized!\n",
                   filename);
#if _DEBUG
        SDL_TriggerBreakpoint();
#endif
    }
}

void audio_narrator_play(const char *filename)
{
    /* Can't play narrator sound, master volume or narrator volume was set to 0. */

    if (config_get_d(CONFIG_MASTER_VOLUME)   == 0 ||
        config_get_d(CONFIG_NARRATOR_VOLUME) == 0) return;

    if (audio_state && !audio_paused && config_get_d(CONFIG_NARRATOR_VOLUME))
    {
        if (!filename || !filename[0])
        {
            log_errorf("filename returned 0!\n");
            return;
        }

        while (lock_hold) {}
        struct voice *VNFX;

        /* If we're already playing this sound, preempt the running copy. */

        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        {
            for (VNFX = voices_narrators; VNFX; VNFX = VNFX->next)
                if (VNFX->name && strcmp(VNFX->name, filename) == 0)
                {
                    ov_raw_seek(&VNFX->vf, 0);

                    VNFX->amp = 1.0f;

                    if (VNFX->amp > 1.0f) VNFX->amp = 1.0;
                    if (VNFX->amp < 0.0f) VNFX->amp = 0.0;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
                    SDL_UnlockAudioStream(audio_device_stream);
#endif
                    lock_hold = 0;
                    return;
                }
        }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;

        /* Create a new voice structure. */

        if ((VNFX = voice_init(filename, 1.0f)))
        {
            /* Add it to the list of sounding voices. */

            lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_LockAudioStream(audio_device_stream);
#endif
            {
                VNFX->next = voices_narrators;
                voices_narrators = VNFX;
            }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_UnlockAudioStream(audio_device_stream);
#endif
            lock_hold = 0;
        }
    }
    else if (!audio_state && !audio_paused)
    {
        log_errorf("Failure to open audio file!: %s / Audio must be initialized!\n",
                   filename);
#if _DEBUG
        SDL_TriggerBreakpoint();
#endif
    }
}

/*---------------------------------------------------------------------------*/

static struct voice *audio_music_play(const char *filename, int loop)
{
    struct voice *V_out = NULL;

    if (audio_state && !audio_paused)
    {
        if (!filename || !filename[0])
        {
            log_errorf("filename returned 0!\n");
            return V_out;
        }

        if ((V_out = voice_init(filename, 0.0f)))
            V_out->loop = loop;
    }
    else if (!audio_state && !audio_paused)
    {
        log_errorf("Failure to open audio file!: %s / Audio must be initialized!\n",
                   filename);
#if _DEBUG
        SDL_TriggerBreakpoint();
#endif
    }

    return V_out;
}

static struct voice *audio_music_queue(struct voice *V_target, const char *filename, float t, int loop)
{
    struct voice *V_out = NULL;

    float clampedTime = CLAMP(0.001f, t, 1.0f);

    if (audio_state)
    {
        while (lock_hold) {}
        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        {
            if (V_target )
                V_target->loop = 0;

            if ((V_out = voice_init(filename, 0.0f)))
            {
                V_out->loop = loop;

                if (clampedTime > 0.0f)
                    V_out->damp = +1.0f / (AUDIO_RATE * clampedTime);
            }
        }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;
    }
    else if (!audio_state && !audio_paused)
    {
        log_errorf("Failure to open audio file!: %s / Audio must be initialized!\n",
                   filename);
#if _DEBUG
        SDL_TriggerBreakpoint();
#endif
    }

    return V_out;
}

void audio_music_stop(void)
{
    if (audio_state)
    {
        if (voices_music_intensedanger_filename)
        {
            free(voices_music_intensedanger_filename);
            voices_music_intensedanger_filename = NULL;
        }

        if (voices_music_filename)
        {
            free(voices_music_filename);
            voices_music_filename = NULL;
        }
        
        memset(voices_music_intensedanger_filename, 0, sizeof (voices_music_intensedanger_filename));
        memset(voices_music_filename_expected, 0, sizeof (voices_music_filename));

#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
        if (voices_music)
            voice_free(voices_music);
        if (voices_music_intensedanger)
            voice_free(voices_music_intensedanger);
        if (voices_queue)
            voice_free(voices_queue);
        if (voices_queue_intensedanger)
            voice_free(voices_queue_intensedanger);
#else
        while (lock_hold) {}
        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        if (voices_queue_intensedanger)
        {
            voice_free(voices_queue_intensedanger);
            voices_queue_intensedanger = NULL;
        }
        if (voices_queue)
        {
            voice_free(voices_queue);
            voices_queue = NULL;
        }
        if (voices_music_intensedanger)
        {
            voice_free(voices_music_intensedanger);
            voices_music_intensedanger = NULL;
        }
        if (voices_music)
        {
            voice_free(voices_music);
            voices_music = NULL;
        }

        voices_music_intensedanger_loop = 0;
        voices_music_loop = 0;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;
#endif
    }
}

/*---------------------------------------------------------------------------*/

void audio_music_fade_out(float t)
{
    audio_music_intensedanger_fade_out(t);

    float clamped_time = CLAMP(0.001f, t, 1.0f);

    while (lock_hold) {}
    lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif
    {
        voices_music_damp = -1.0f / (AUDIO_RATE * clamped_time);
        if (voices_music) voices_music->damp = -1.0f / (AUDIO_RATE * clamped_time);
    }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif
    lock_hold = 0;
}

void audio_music_intensedanger_fade_out(float t)
{
    float clamped_time = CLAMP(0.001f, t, 1.0f);

    while (lock_hold) {}
    lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif
    {
        voices_music_intensedanger_damp = -1.0f / (AUDIO_RATE * clamped_time);
        if (voices_music_intensedanger) voices_music_intensedanger->damp = -1.0f / (AUDIO_RATE * clamped_time);
    }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif
    lock_hold = 0;
}

void audio_music_fade_in(float t)
{
    //audio_music_intensedanger_fade_in(t);

    float clamped_time = CLAMP(0.001f, t, 1.0f);

    while (lock_hold) {}
    lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif
    {
        voices_music_damp = +1.0f / (AUDIO_RATE * clamped_time);
        if (voices_music) voices_music->damp = +1.0f / (AUDIO_RATE * clamped_time);
    }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif
    lock_hold = 0;
}

void audio_music_intensedanger_fade_in(float t)
{
    float clamped_time = CLAMP(0.001f, t, 1.0f);

    while (lock_hold) {}
    lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif
    {
        voices_music_intensedanger_damp = +1.0f / (AUDIO_RATE * clamped_time);
        if (voices_music_intensedanger) voices_music_intensedanger->damp = +1.0f / (AUDIO_RATE * clamped_time);
    }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif
    lock_hold = 0;
}

void audio_music_fade_to(float t, const char *filename, int loop)
{
    float clamped_time  = CLAMP(0.001f, t, 1.0f);
    float splitted_time = clamped_time / 2.0f;

    while (lock_hold) {}
    lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif
    if (filename && *filename)
        SAFECPY(voices_music_filename_expected, filename);

    if (voices_music_filename)
    {
        free(voices_music_filename);
        voices_music_filename = NULL;
    }

    voices_music_filename = strdup(filename);
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif
    lock_hold = 0;

    if (voices_music)
    {
        if (voices_music->name && strcmp(filename, voices_music->name) == 0)
        {
            /*
             * We're fading to the current track.  Chances are,
             * whatever track is still in the queue, we don't want to
             * hear it anymore.
             */

            if (voices_queue)
            {
                voice_free(voices_queue);
                voices_queue = NULL;
            }

            audio_music_fade_in(clamped_time);
        }
        else if (!voices_music->name || strcmp(filename, voices_music->name) != 0)
        {
            /* Just fade music transitions! */

            while (lock_hold) {}
            lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_LockAudioStream(audio_device_stream);
#endif
            {
                if (voices_music) voices_music->transition_ready = 1;
            }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_UnlockAudioStream(audio_device_stream);
#endif
            lock_hold = 0;

            audio_music_fade_out(splitted_time);

            if (voices_queue) voice_free(voices_queue);

            if ((voices_queue = audio_music_queue(voices_music, filename, splitted_time, loop)))
            {
                voices_music_loop = 0;
                voices_queue->loop = loop;
                voices_queue->damp = +1.0f / (AUDIO_RATE * clamped_time);
                SAFECPY(voices_queue_filename, filename);
            }

            while (lock_hold) {}
            lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_LockAudioStream(audio_device_stream);
#endif

            memset(voices_music_filename_expected, 0, sizeof(voices_music_filename_expected));

            if (voices_music_filename)
            {
                free(voices_music_filename);
                voices_music_filename = NULL;
            }

            if (voices_queue)
            {
                if (voices_queue->name)
                    SAFECPY(voices_music_filename_expected, voices_queue->name);

                voices_music_filename = strdup(voices_queue->name);
            }

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_UnlockAudioStream(audio_device_stream);
#endif
            lock_hold = 0;
        }
    }
    else
    {
        /* Track is not playing, just start immediately. */

        if (voices_queue) voice_free(voices_queue);

        while (lock_hold) {}
        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        if (voices_music) voice_free(voices_music);
        voices_music = audio_music_play(filename, loop);
        voices_music_loop = loop;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;

        audio_music_fade_in(clamped_time);
    }
}

void audio_music_intensedanger_fade_to(float t, const char *filename, int loop)
{
    float clamped_time = CLAMP(0.001f, t, 1.0f);
    float splitted_time = clamped_time / 2.0f;

    while (lock_hold) {}
    lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif
    if (filename && *filename)
        SAFECPY(voices_music_intensedanger_filename_expected, filename);

    if (voices_music_intensedanger_filename)
    {
        free(voices_music_intensedanger_filename);
        voices_music_intensedanger_filename = NULL;
    }

    voices_music_intensedanger_filename = strdup(filename);
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif
    lock_hold = 0;

    if (voices_music_intensedanger)
    {
        if (voices_music_intensedanger->name && strcmp(filename, voices_music_intensedanger->name) == 0)
        {
            if (voices_queue_intensedanger)
            {
                voice_free(voices_queue_intensedanger);
                voices_queue_intensedanger = NULL;
            }

            audio_music_intensedanger_fade_in(clamped_time);
        }
        else if (!voices_music_intensedanger->name || strcmp(filename, voices_music_intensedanger->name) != 0)
        {
            while (lock_hold) {}
            lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_LockAudioStream(audio_device_stream);
#endif
            {
                if (voices_music_intensedanger) voices_music_intensedanger->transition_ready = 1;
            }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_UnlockAudioStream(audio_device_stream);
#endif
            lock_hold = 0;

            audio_music_intensedanger_fade_out(splitted_time);

            if (voices_queue_intensedanger) voice_free(voices_queue_intensedanger);
            if ((voices_queue_intensedanger = audio_music_queue(voices_music_intensedanger, filename, splitted_time, loop)))
            {
                voices_music_intensedanger_loop = 0;
                voices_queue_intensedanger->loop = loop;
                voices_queue_intensedanger->damp = +1.0f / (AUDIO_RATE * clamped_time);
                SAFECPY(voices_queue_intensedanger_filename, filename);
            }
        }
    }
    else
    {
        if (voices_queue_intensedanger) voice_free(voices_queue_intensedanger);

        while (lock_hold) {}
        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        if (voices_music_intensedanger) voice_free(voices_music_intensedanger);
        voices_music_intensedanger = audio_music_play(filename, loop);
        voices_music_intensedanger_loop = loop;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;

        audio_music_intensedanger_fade_in(clamped_time);
    }
}

void audio_music_enq(const char *filename, int loop)
{
    float clamped_time = 0.001f;

    if (voices_music)
    {
        if (voices_music->name && strcmp(filename, voices_music->name) == 0)
        {
            /* Enqueue with same filename not possible. */

            if (voices_queue)
            {
                voice_free(voices_queue);
                voices_queue = NULL;
            }
        }
        else
        {
            if (voices_queue) voice_free(voices_queue);

            if ((voices_queue = audio_music_queue(voices_music, filename, clamped_time, loop)))
            {
                voices_music_loop = 0;
                voices_queue->loop = loop;
                voices_queue->damp = +1.0f / (AUDIO_RATE * clamped_time);
                SAFECPY(voices_queue_filename, filename);
            }
        }
    }
    else
    {
        if (voices_queue) voice_free(voices_queue);

        while (lock_hold) {}
        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        if (voices_music) voice_free(voices_music);
        voices_music = audio_music_play(filename, loop);
        voices_music_loop = loop;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;

        audio_music_fade_in(clamped_time);
    }
}

void audio_music_enq_multi(const char *filename_normal, const char *filename_intense, int loop)
{
    float clamped_time = 0.001f;

    audio_music_enq(filename_normal, loop);

    if (voices_music_intensedanger)
    {
        if (voices_music_intensedanger->name && strcmp(filename_intense, voices_music_intensedanger->name) == 0)
        {
            /* Enqueue with same filename not possible. */

            if (voices_queue_intensedanger)
            {
                voice_free(voices_queue_intensedanger);
                voices_queue_intensedanger = NULL;
            }
        }
        else
        {
            if (voices_queue_intensedanger) voice_free(voices_queue_intensedanger);

            if ((voices_queue_intensedanger = audio_music_queue(voices_music_intensedanger, filename_intense, clamped_time, loop)))
            {
                voices_music_intensedanger_loop = 0;
                voices_queue_intensedanger->loop = loop;
                voices_queue_intensedanger->damp = +1.0f / (AUDIO_RATE * clamped_time);
                SAFECPY(voices_queue_intensedanger_filename, filename_intense);
            }
        }
    }
    else
    {
        if (voices_queue_intensedanger) voice_free(voices_queue_intensedanger);

        while (lock_hold) {}
        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        if (voices_music_intensedanger) voice_free(voices_music_intensedanger);
        voices_music_intensedanger = audio_music_play(filename_intense, loop);
        voices_music_intensedanger_loop = loop;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;

        audio_music_intensedanger_fade_in(clamped_time);
    }
}

/*---------------------------------------------------------------------------*/

void audio_music_call_start(float t)
{
    float clamped_time = CLAMP(0.001f, t, 1.0f);
    incomecall_damp = -1.0f / t;
}

void audio_music_call_end(float t)
{
    float clamped_time = CLAMP(0.001f, t, 1.0f);
    incomecall_damp = +1.0f / t;
}

void audio_music_call_step(float dt)
{
    while (lock_hold) {}
    lock_hold = 1;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif

    incomecall_amp = CLAMP(0.0f, incomecall_amp + (incomecall_damp * dt), 1.0f);

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif
    lock_hold = 0;
}

/*---------------------------------------------------------------------------*/

void audio_ambient_play(const char *filename)
{
    if (audio_state && !audio_paused)
    {
        if (!filename || !filename[0])
        {
            log_errorf("filename returned 0!\n");
            return;
        }

        if (voices_ambient && voices_ambient->name &&
            strcmp(filename, voices_ambient->name) == 0)
            return;

        while (lock_hold) {}
        audio_ambient_stop();

        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        {
            if ((voices_ambient = voice_init(filename, 0.0f)))
            {
                voices_ambient->loop = 1;
                voices_ambient->amp  = 0.0f;
            }
        }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;
    }
    else if (!audio_state && !audio_paused)
    {
        log_errorf("Failure to open audio file!: %s / Audio must be initialized!\n",
                   filename);
#if _DEBUG
        SDL_TriggerBreakpoint();
#endif
    }
}

void audio_ambient_stop(void)
{
    if (audio_state)
    {
#if defined(__WII__) || NB_PB_AUDIO_HIGH_PERF==1
        if (voices_ambient)
            voice_free(voices_ambient);
#else
        while (lock_hold) {}
        lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_LockAudioStream(audio_device_stream);
#endif
        if (voices_ambient)
        {
            voice_free(voices_ambient);
            voices_ambient = NULL;
        }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_UnlockAudioStream(audio_device_stream);
#endif
        lock_hold = 0;
#endif
    }
}

void audio_ambient_fade_in(float t)
{
    float clamped_time = CLAMP(0.001f, t, 1.0f);

    while (lock_hold) {}
    lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif
    {
        if (voices_ambient) voices_ambient->damp = +1.0f / (AUDIO_RATE * clamped_time);
    }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif
    lock_hold = 0;
}

void audio_ambient_fade_out(float t)
{
    float clamped_time = CLAMP(0.001f, t, 1.0f);

    while (lock_hold) {}
    lock_hold = 1;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif
    {
        if (voices_ambient) voices_ambient->damp = -1.0f / (AUDIO_RATE * clamped_time);
    }
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif
    lock_hold = 0;
}

/*---------------------------------------------------------------------------*/

/*
 * Logarithmic volume control (must have calculating stuffs perks).
 */
void audio_volume(int master, int sound, int music, int narrator)
{
    while (lock_hold) {}
    lock_hold = 1;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_LockAudioStream(audio_device_stream);
#endif

    float master_logarithmic   = (float)  master   / 10.0f;
    float sound_logarithmic    = (float) (sound    / 10.0f) * master_logarithmic;
    float music_logarithmic    = (float) (music    / 10.0f) * master_logarithmic;
    float narrator_logarithmic = (float) (narrator / 10.0f) * master_logarithmic;

    master_vol   = LOGF_VOLUME(master_logarithmic);
    sound_vol    = LOGF_VOLUME(sound_logarithmic);
    music_vol    = LOGF_VOLUME(music_logarithmic);
    narrator_vol = LOGF_VOLUME(narrator_logarithmic);

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_UnlockAudioStream(audio_device_stream);
#endif

    lock_hold = 0;
}

/*---------------------------------------------------------------------------*/

#endif
