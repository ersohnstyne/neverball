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

/*
 * HACK: Remembering the code file differences:
 * Developers  who  programming  C++  can see more bedrock declaration
 * than C.  Developers  who  programming  C  can  see  few  procedural
 * declaration than  C++.  Keep  in  mind  when making  sure that your
 * extern code must associated. The valid file types are *.c and *.cpp,
 * so it's always best when making cross C++ compiler to keep both.
 * - Ersohn Styne
 */

#if __cplusplus
#include <vcruntime_exception.h>
#endif
#ifndef NDEBUG
#include <assert.h>
#elif defined(_MSC_VER) && defined(_AFXDLL)
#include <afx.h>
/**
 * HACK: assert() for Microsoft Windows Apps in Release builds
 * will be replaced to VERIFY() - Ersohn Styne
 */
#define assert VERIFY
#else
#define assert(_x) (_x)
#endif

#ifdef __EMSCRIPTEN__
#include <gl4esinit.h>
#endif

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
#define SDL_ENABLE_OLD_NAMES
#include <SDL3/SDL.h>
#include <SDL3/SDL_oldnames.h>
#elif _WIN32 && __MINGW32__
#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>
#elif _WIN32 && _MSC_VER
#include <SDL.h>
#include <SDL_syswm.h>
#elif _WIN32
#error Security compilation error: No target include file in path for Windows specified!
#else
#include <SDL.h>
#endif

#if __cplusplus
extern "C" {
#endif

/*
 * HACK: Used with console version
 */
#include "console_control_gui.h"

#include "dbg_config.h"

#include "video.h"
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#include "video_dualdisplay.h"
#endif
#include "common.h"
#include "image.h"
#include "vec3.h"
#include "glext.h"
#include "glsl.h"
#include "config.h"
#include "gui.h"
#include "hmd.h"
#include "log.h"
#if ENABLE_MOTIONBLUR!=0
#include "fbo.h"
#endif
#if __cplusplus
}
#endif

#if !__cplusplus
extern const char TITLE[];
extern const char ICON [];
#endif

int opt_touch;
int video_has_touch;

struct video video;

/*---------------------------------------------------------------------------*/

#if _WIN32
static BOOL video_win32_enum_proc(HMONITOR hMonitor, HDC hdc, LPRECT pRect, LPARAM lParam)
{
    if (!lParam || *(int *) lParam >= 9 || !pRect)
        return FALSE;

    *(int *) lParam += 1;
    return TRUE;
}
#endif

#if __cplusplus
extern "C"
#endif
#if _WIN32
const char *video_get_display_name(int id, PINT dpy_count)
#else
const char *video_get_display_name(int id, int *dpy_count)
#endif
{
#if defined(__EMSCRIPTEN__)
    if (dpy_count) *dpy_count = 1;
    return "Emscripten Video Display";
#elif _WIN32
    /*
     * HACK: Windows will do it!: EnumDisplayMonitors, EnumDisplayDevices
     * - Ersohn Styne
     */

#define VIDEO_WIN32_MAX_DISPLAY_COUNT 9

    int  display_count = 0;
    int  display_monitor_names_given[VIDEO_WIN32_MAX_DISPLAY_COUNT];
    int  display_monitor_names_written[VIDEO_WIN32_MAX_DISPLAY_COUNT];
    char display_monitor_names[VIDEO_WIN32_MAX_DISPLAY_COUNT][64], display_monitor_names_real[VIDEO_WIN32_MAX_DISPLAY_COUNT][64];

    for (int i = 0; i < VIDEO_WIN32_MAX_DISPLAY_COUNT; i++) {
        display_monitor_names_given[i]   = FALSE;
        display_monitor_names_written[i] = FALSE;
        memset(display_monitor_names[i],      0, sizeof (display_monitor_names[i]));
        memset(display_monitor_names_real[i], 0, sizeof (display_monitor_names_real[i]));
    }

    if (!EnumDisplayMonitors(NULL, NULL, video_win32_enum_proc, (LPARAM) &display_count))
        return NULL;

    UINT deviceIndex = 0;
    DISPLAY_DEVICEA displayDeviceA, displayDeviceB;
    displayDeviceA.cb = sizeof (DISPLAY_DEVICEA);
    displayDeviceB.cb = sizeof (DISPLAY_DEVICEA);

    while (EnumDisplayDevices(NULL, deviceIndex, &displayDeviceA, 0)) {
        UINT monitorIndex = 0;
        while (EnumDisplayDevices(displayDeviceA.DeviceName, monitorIndex, &displayDeviceB, 0)) {
            LONG rc = 0;
            UINT32 path_count = 0, mode_count = 0;
            DISPLAYCONFIG_PATH_INFO *paths = NULL;
            DISPLAYCONFIG_MODE_INFO *modes = NULL;
            BOOL display_device_real_name = FALSE;

            do {
                if (paths) { free(paths); paths = NULL; }
                if (modes) { free(modes); modes = NULL; }

                rc = GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS | QDC_VIRTUAL_MODE_AWARE, &path_count, &mode_count);
                if (rc != ERROR_SUCCESS) break; // didn't work than expected

                paths = (DISPLAYCONFIG_PATH_INFO *) malloc(sizeof (DISPLAYCONFIG_PATH_INFO) * path_count);
                modes = (DISPLAYCONFIG_MODE_INFO *) malloc(sizeof (DISPLAYCONFIG_MODE_INFO) * mode_count);

                if (!paths || !modes) {
                    if (paths) { free(paths); paths = NULL; }
                    if (modes) { free(modes); modes = NULL; }

                    // didn't work than expected
                    break;
                }

                rc = QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS | QDC_VIRTUAL_MODE_AWARE, &path_count, paths, &mode_count, modes, 0);
            } while (rc == ERROR_INSUFFICIENT_BUFFER);

            if (rc == ERROR_SUCCESS && paths != NULL && modes != NULL) {
                for (UINT32 i = 0; i < path_count; i++) {
                    DISPLAYCONFIG_SOURCE_DEVICE_NAME sourceName;
                    DISPLAYCONFIG_TARGET_DEVICE_NAME targetName;
                    
                    sourceName.header.size      = sizeof (sourceName);
                    sourceName.header.type      = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
                    sourceName.header.adapterId = paths[i].targetInfo.adapterId;
                    sourceName.header.id        = paths[i].sourceInfo.id;
                    rc = DisplayConfigGetDeviceInfo(&sourceName.header);
                    if (rc != ERROR_SUCCESS) break;
                    
                    targetName.header.size      = sizeof (targetName);
                    targetName.header.type      = DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME;
                    targetName.header.adapterId = paths[i].targetInfo.adapterId;
                    targetName.header.id        = paths[i].targetInfo.id;
                    rc = DisplayConfigGetDeviceInfo(&targetName.header);
                    if (rc == ERROR_SUCCESS) {
                        size_t num_converted = 0;
                        wcstombs_s(&num_converted, display_monitor_names_real[i], 64, targetName.monitorFriendlyDeviceName, 64);
                        display_monitor_names_given[i] = TRUE;
                    }
                }
            }

            if (paths) { free(paths); paths = NULL; }
            if (modes) { free(modes); modes = NULL; }

            if (!display_monitor_names_written[deviceIndex] && deviceIndex < display_count) {
                if (display_monitor_names_given[deviceIndex]) {
                    BOOL real_name_done = FALSE, real_name_skip = FALSE;

                    if (display_monitor_names_real[deviceIndex][0] == displayDeviceB.DeviceString[0]) {
                        UINT32 i = 0;

                        for (i = 0; i < 64 && !real_name_done && !real_name_skip; i++)
                            if (display_monitor_names_real[deviceIndex][i] != displayDeviceB.DeviceString[i]) {
                                if (i >= 4) real_name_done = TRUE;

                                real_name_skip = TRUE;
                                break;
                            }
                    }

                    if (real_name_done)
                        SAFECPY(display_monitor_names[deviceIndex], display_monitor_names_real[deviceIndex]);
                    else sprintf_s(display_monitor_names[deviceIndex], sizeof (display_monitor_names[deviceIndex]), "%s (%s)", display_monitor_names_real[deviceIndex], displayDeviceB.DeviceString);
                }
                else SAFECPY(display_monitor_names[deviceIndex], displayDeviceB.DeviceString);

                display_monitor_names_written[deviceIndex] = TRUE;
            }

            monitorIndex++;
        }
        deviceIndex++;
    }

    if (dpy_count) *dpy_count = display_count;

    if (id >= 0 && id < display_count)
        return display_monitor_names[id];

    return NULL;
#else
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    int num_displays = 0;
    SDL_DisplayID *display_id = SDL_GetDisplays(&num_displays);

    if (display_id == NULL || num_displays == 0)
    {
        if (display_id) SDL_free(display_id);
        return NULL;
    }

    if (display_id) SDL_free(display_id);
    if (dpy_count) *dpy_count = num_displays;
#endif
    return SDL_GetDisplayName(id);
#endif
}

/*---------------------------------------------------------------------------*/

/* Normally...... show the system cursor and hide the virtual cursor.        */
/* In HMD mode... show the virtual cursor and hide the system cursor.        */

#if __cplusplus
extern "C"
#endif
void video_show_cursor(void)
{
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__SWITCH__)
    if (opt_touch)
    {
        gui_set_cursor(0);
        return;
    }

    int cursor_visible = 0;

#ifdef SWITCHBALL_GUI
    gui_set_cursor(1);
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3!=1
    cursor_visible = SDL_DISABLE;
#endif
#else
    if (hmd_stat())
    {
        gui_set_cursor(1);
        cursor_visible = SDL_DISABLE;
    }
    else
    {
        gui_set_cursor(0);
        cursor_visible = SDL_ENABLE;
    }
#endif

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    if (cursor_visible) SDL_ShowCursor();
#else
    SDL_ShowCursor(cursor_visible);
#endif
#elif defined(__WII__) || defined(__WIIU__)
    gui_set_cursor(1);
#endif
}

/* When the cursor is to be hidden, make sure neither the virtual cursor     */
/* nor the system cursor is visible.                                         */

#if __cplusplus
extern "C"
#endif
void video_hide_cursor(void)
{
    gui_set_cursor(0);

    if (opt_touch) return;

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_HideCursor();
#else
    SDL_ShowCursor(SDL_DISABLE);
#endif
#endif
}

/*---------------------------------------------------------------------------*/

static char snapshot_path[MAXSTR] = "";

static void snapshot_init(void)
{
    snapshot_path[0] = 0;
}

static void snapshot_prep(const char *path)
{
    if (path && *path) SAFECPY(snapshot_path, path);
}

static void snapshot_take(void)
{
    if (snapshot_path[0])
    {
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        image_snap(snapshot_path);
#endif
        snapshot_path[0] = 0;
    }
}

#if __cplusplus
extern "C"
#endif
void video_snap(const char *path)
{
    snapshot_prep(path);
}

/*---------------------------------------------------------------------------*/

#if !defined(__WII__)
static SDL_Window    *window;
static SDL_GLContext  context;

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
struct SDL_Window *video_get_window(void) { return window; }
#endif
#endif

#if !_MSC_VER && !defined(__APPLE__) && !defined(__EMSCRIPTEN__) && !defined(__WII__)
static void set_window_icon(const char *filename)
{
    if (!window) return;

    SDL_Surface *icon;

    if ((icon = load_surface(filename)))
    {
        SDL_SetWindowIcon(window, icon);

        free(icon->pixels);
        icon->pixels = NULL;

        SDL_FreeSurface(icon);
    }
}
#endif

/*
 * Enter/exit fullscreen mode.
 */
#if __cplusplus
extern "C"
#endif
int video_fullscreen(int f)
{
#if !defined(__WII__)
    /* HACK: Tell which connected display amount are dependent. */
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    int r = SDL_SetWindowFullscreen(window, !config_get_d(CONFIG_FULLSCREEN));

    if (r) config_set_d(CONFIG_FULLSCREEN, f ? 1 : 0);
    else log_errorf("Failure to %s fullscreen (%s)\n", f ? "enter" : "exit",
                    GAMEDBG_GETSTRERROR_CHOICES_SDL);

    return r;
#else
    int fullscreen_flags = SDL_GetNumVideoDisplays() <= 1 ? SDL_WINDOW_FULLSCREEN :
                                                            SDL_WINDOW_FULLSCREEN_DESKTOP;

    int code = SDL_SetWindowFullscreen(window,
                                       f ? fullscreen_flags : 0);

    if (code == 0) config_set_d(CONFIG_FULLSCREEN, f ? 1 : 0);
    else log_errorf("Failure to %s fullscreen (%s)\n", f ? "enter" : "exit",
                    GAMEDBG_GETSTRERROR_CHOICES_SDL);

    return (code == 0);
#endif
#else
    return video_mode(1, config_get_d(CONFIG_WIDTH), config_get_d(CONFIG_HEIGHT));
#endif
}

/*
 * Handle a window resize event.
 */
#if __cplusplus
extern "C"
#endif
void video_resize(int window_w, int window_h)
{
#if !defined(__WII__)
    if (window)
    {
        /* Update window size (for mouse events). */

        video.window_w = window_w;
        video.window_h = window_h;

        /* User experience thing: don't save fullscreen size to config. */

        if (!config_get_d(CONFIG_FULLSCREEN))
        {
            config_set_d(CONFIG_WIDTH,  video.window_w);
            config_set_d(CONFIG_HEIGHT, video.window_h);
        }

        /* Update drawable size (for rendering). */

        int wszW, wszH;

        SDL_GetWindowSize(window, &wszW, &wszH);
        SDL_GetWindowSizeInPixels(window, &video.device_w, &video.device_h);

        video.scale_w = floorf((float) wszW / (float) video.device_w);
        video.scale_h = floorf((float) wszH / (float) video.device_h);

        video.device_scale = (float) video.device_h / (float) video.window_h;

        /* Update viewport. */

        glViewport(0, 0,
                   video.scale_w >= 0.01f ? video.device_w * video.scale_w : video.device_w,
                   video.scale_h >= 0.01f ? video.device_h * video.scale_h : video.device_h);

        video.aspect_ratio = (float) video.device_w / (float) video.window_h;
    }
#else
    video_mode(1, window_w, window_h);
#endif

    if (!video_init_fbo())
        video_quit_fbo();
}

#if __cplusplus
extern "C"
#endif
void video_set_window_size(int w, int h)
{
    /*
     * On Emscripten, SDL_SetWindowSize does all of these:
     *
     *   1) updates SDL's cached window->w and window->h values
     *   2) updates canvas.width and canvas.height (drawing buffer size)
     *   3) triggers a SDL_WINDOWEVENT_SIZE_CHANGED event, which updates our
            viewport/UI.
     */

    /*
     * BTW, for this to work with element.requestFullscreen(),
     * a change needs to be applied to the SDL2 Emscripten port:
     * https://github.com/emscripten-ports/SDL2/issues/138
     */

#if defined(__WII__)
    video_mode(1, w, h);
#else
    SDL_SetWindowSize(window, w, h);
#endif
}

#if __cplusplus
extern "C"
#endif
void video_set_display(int dpy)
{
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
    SDL_DisplayMode ddm;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_DisplayID *_dpys = SDL_GetDisplays(NULL);
    const SDL_DisplayMode *_tmp_ddm = SDL_GetCurrentDisplayMode(dpy);
    if (_tmp_ddm == 0)
#else
    if (SDL_GetDesktopDisplayMode(dpy, &ddm) != 0)
#endif
    {
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_free(_dpys);
#endif
        log_errorf("No display connected!: %d\n", dpy);
        return;
    }

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    ddm = *_tmp_ddm;
#endif

    SDL_Rect monitor_area_location;
    SDL_GetDisplayBounds(dpy, &monitor_area_location);

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_free(_dpys);
#endif

    int X = monitor_area_location.x + (ddm.w / 2) - (video.window_w / 2);
    int Y = monitor_area_location.y + (ddm.h / 2) - (video.window_h / 2);

    /*if (video.window_w > ddm.w ||
        video.window_h > ddm.h)
    {
        log_errorf("Window size exceeds the desktop resolution limit!: Current: %d/%d; Limit: %d/%d\n",
                   video.window_w, video.window_h, ddm.w, ddm.h);
        video_set_window_size(ddm.w, ddm.h);
    }*/

    if (X - monitor_area_location.x > ddm.w + monitor_area_location.x / 2 ||
        Y - monitor_area_location.y > ddm.h + monitor_area_location.y / 2)
    {
        log_errorf("Window position exceeds the desktop resolution limit!: Current: %d/%d; Limit: %d/%d\n",
                   X, Y, ddm.w, ddm.h);
        X = MAX((ddm.w / 2) - (video.window_w / 2), 0) + monitor_area_location.x;
        Y = MAX((ddm.h / 2) - (video.window_h / 2), 0) + monitor_area_location.y;
    }

    SDL_SetWindowPosition(window, X, Y);
#endif
}

#if __cplusplus
extern "C"
#endif
int video_display(void)
{
#if !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__SWITCH__)
    return window ? SDL_GetWindowDisplayIndex(window) : -1;
#else
    return 0;
#endif
}

#if __cplusplus
extern "C"
#endif
int video_init(void)
{
#if defined(__WII__)
    wiigl_create_context();
    video_mode(1,
               config_get_d(CONFIG_WIDTH),
               config_get_d(CONFIG_HEIGHT));
#else
    if (!video_mode(config_get_d(CONFIG_FULLSCREEN),
                    config_get_d(CONFIG_WIDTH),
                    config_get_d(CONFIG_HEIGHT)))
    {
        log_errorf("Failure to create window (%s)\n",
                   GAMEDBG_GETSTRERROR_CHOICES_SDL);
        return 0;
    }
#endif

    return 1;
}

#if __cplusplus
extern "C"
#endif
void video_quit(void)
{
    hmd_free();

#if !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__SWITCH__)
    if (context)
    {
#ifdef __EMSCRIPTEN__
        close_gl4es();
#endif

        SDL_GL_DeleteContext(context);
        context = NULL;
    }

//#if NB_STEAM_API==0 && !defined(__EMSCRIPTEN__)
    if (window)
    {
        SDL_DestroyWindow(window);
        window = NULL;
    }
//#endif
#endif

    video.hatsunemiku = 0;
}

#if __cplusplus
extern "C"
#endif
int video_mode(int f, int w, int h)
{
#if defined(__WII__)
    video.window_w     = video.device_w = w;
    video.window_h     = video.device_h = h;
    video.device_scale = (float) video.device_h / (float) video.window_h;

    glext_init();

    glViewport(0, 0,
               video.scale_w >= 0.01f ? video.device_w * video.scale_w : video.device_w,
               video.scale_h >= 0.01f ? video.device_h * video.scale_h : video.device_h);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

    glEnable(GL_NORMALIZE);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);

    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL,
                  GL_SEPARATE_SPECULAR_COLOR);

    glPixelStorei(GL_PACK_ALIGNMENT,   1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthFunc(GL_LEQUAL);

    video_show_cursor();
    return 1;
#else
#if ENABLE_OPENGLES
    int init_gles = 1;
#endif

    int stereo   = config_get_d(CONFIG_STEREO)      ? 1 : 0;
    int stencil  = config_get_d(CONFIG_REFLECTION)  ? 1 : 0;
    int buffers  = config_get_d(CONFIG_MULTISAMPLE) > 0 ? 1 : 0;
    int samples  = config_get_d(CONFIG_MULTISAMPLE);
    int texture  = config_get_d(CONFIG_TEXTURES);
    int vsync    = config_get_d(CONFIG_VSYNC)       ? 1 : 0;
    int hmd      = config_get_d(CONFIG_HMD)         ? 1 : 0;
    int highdpi  = config_get_d(CONFIG_HIGHDPI)     ? 1 : 0;

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
    stencil = 1;
#endif

video_mode_reconf:

    stereo   = config_get_d(CONFIG_STEREO)      ? 1 : 0;
    stencil  = config_get_d(CONFIG_REFLECTION)  ? 1 : 0;
    buffers  = config_get_d(CONFIG_MULTISAMPLE) > 0 ? 1 : 0;
    samples  = config_get_d(CONFIG_MULTISAMPLE);
    texture  = config_get_d(CONFIG_TEXTURES);
    vsync    = config_get_d(CONFIG_VSYNC)       ? 1 : 0;
    hmd      = config_get_d(CONFIG_HMD)         ? 1 : 0;
    highdpi  = config_get_d(CONFIG_HIGHDPI)     ? 1 : 0;

    int num_displays = 0;
    video_get_display_name(config_get_d(CONFIG_DISPLAY), &num_displays);

#if defined(__EMSCRIPTEN__)
    int dpy = config_get_d(CONFIG_DISPLAY);
#else
    int dpy =
        CLAMP(0, config_get_d(CONFIG_DISPLAY), num_displays - 1);
#endif

    if (num_displays < 1)
    {
        log_errorf("No displays provided!\n");
        return 0;
    }

    SDL_DisplayMode ddm;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_DisplayID *_dpys = SDL_GetDisplays(&num_displays);
    const SDL_DisplayMode *_tmp_ddm = SDL_GetCurrentDisplayMode(dpy);
    if (_tmp_ddm == 0)
#else
    if (SDL_GetDesktopDisplayMode(dpy, &ddm) != 0)
#endif
    {
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_free(_dpys);
#endif
        log_errorf("No display connected!: %d\n", dpy);
        return 0;
    }

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    ddm = *_tmp_ddm;
#endif

    SDL_Rect monitor_area_location;
    SDL_GetDisplayBounds(dpy, &monitor_area_location);

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_free(_dpys);
#endif

    int X = monitor_area_location.x + (ddm.w / 2) - (w / 2);
    int Y = monitor_area_location.y + (ddm.h / 2) - (h / 2);

    /*if (w > ddm.w ||
        h > ddm.h)
    {
        log_errorf("Window size exceeds the desktop resolution limit!: Current: %d/%d; Limit: %d/%d\n",
                   w, h, ddm.w, ddm.h);
        w = ddm.w;
        h = ddm.h;
    }*/

    if (X - monitor_area_location.x > ddm.w + monitor_area_location.x / 2 ||
        Y - monitor_area_location.y > ddm.h + monitor_area_location.y / 2)
    {
        log_errorf("Window position exceeds the desktop resolution limit during creation!: Current: %d/%d; Limit: %d/%d\n",
                   X, Y, ddm.w, ddm.h);
        X = MAX((ddm.w / 2) - (w / 2), 0) + monitor_area_location.x;
        Y = MAX((ddm.h / 2) - (h / 2), 0) + monitor_area_location.y;
    }

    hmd_free();

    video_quit();

#if ENABLE_OPENGLES
    if (init_gles) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,  SDL_GL_CONTEXT_PROFILE_ES);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    } else {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,  0);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    }
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,  0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
#endif

#ifndef ENABLE_HMD
    /* If the HMD is not ready, use these. */
    config_set_d(CONFIG_HMD, 0);
    hmd = 0;
#endif

    SDL_GL_SetAttribute(SDL_GL_STEREO,             stereo);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,       stencil);

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, buffers);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
#else
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);
#endif

    /*
     * Optional 16-bit double buffer with 16-bit depth buffer.
     *
     * Default RGB size: 3 - Either 5 (16-bit) or 8 (32-bit)
     * Default depth size: 8 - Either 8 or 16
     */

    const int rgb_size_fixed   = 3;
    const int depth_size_fixed = 8;

    SDL_GL_SetAttribute(SDL_GL_RED_SIZE,   rgb_size_fixed);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, rgb_size_fixed);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE,  rgb_size_fixed);

    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,   depth_size_fixed);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    /* Try to set the currently specified mode. */

    log_printf("Creating a window (%dx%d, %s)\n",
               w, h, (f ? "fullscreen" : "windowed"));

    /* HACK: Tell which connected display amount are dependent. */

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    const int fullscreen_flags = SDL_WINDOW_FULLSCREEN;
#else
    int fullscreen_flags = num_displays <= 1 ? SDL_WINDOW_FULLSCREEN :
                                               SDL_WINDOW_FULLSCREEN_DESKTOP;
#endif

#if NB_STEAM_API==1 && !defined(__EMSCRIPTEN__)
    if (!window) {
#endif
#if __cplusplus
        try {
#endif
#ifndef __EMSCRIPTEN__
        if (w && h && TITLE)
#endif
        {
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            window = SDL_CreateWindow(TITLE, MAX(w, 320), MAX(h, 240),
#else
            window = SDL_CreateWindow(TITLE, X, Y, MAX(w, 320), MAX(h, 240),
#endif
                SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI
#ifndef __EMSCRIPTEN__
#ifdef RESIZEABLE_WINDOW
                | SDL_WINDOW_RESIZABLE
                | (config_get_d(CONFIG_MAXIMIZED) ? SDL_WINDOW_MAXIMIZED : 0)
#endif
                | (f ? fullscreen_flags : 0)
#endif
            );
        }

#if _WIN32 && _MSC_VER
        GAMEDBG_CHECK_SEGMENTATIONS_BOOL(UNREFERENCED_PARAMETER(0));
#endif

#ifdef RESIZEABLE_WINDOW
        if (config_get_d(CONFIG_MAXIMIZED)) SDL_MaximizeWindow(window);
#endif
#if __cplusplus
        } catch (const std::exception& xO) {
            log_errorf("Failure to create window!: Exception caught! (%s)\n", xO.what());
            return 0;
        } catch (const char *xS) {
            log_errorf("Failure to create window!: Exception caught! (%s)\n", xS);
            return 0;
        } catch (...) {
            log_errorf("Failure to create window!: Exception caught! (Unknown type)\n");
            return 0;
        }
#endif
#if NB_STEAM_API==1 && !defined(__EMSCRIPTEN__)
    }
    else
    {
        SDL_SetWindowFullscreen(window, f ? fullscreen_flags : 0);
        SDL_SetWindowPosition(window, X, Y);
        SDL_SetWindowSize(window, w, h);
    }
#endif

    int solution_buf = 0, solution_smp = 0, solution_stencil_size = 0;

    if (window)
    {
#ifndef __EMSCRIPTEN__
#if _WIN32
        SDL_SetWindowMinimumSize(window, 800, 600);
#else
        SDL_SetWindowMinimumSize(window, 320, 240);
#endif
#endif

        if ((context = SDL_GL_CreateContext(window)))
        {
#ifdef __EMSCRIPTEN__
            /* Weird hack to force gl4es to get MAX_TEXTURE_SIZE from WebGL. */
            extern void *emscripten_GetProcAddress(const char *name);
            set_getprocaddress(emscripten_GetProcAddress);

            initialize_gl4es();
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
            /*
             * Check whether the sampling and buffer values are
             * NOT in negative values in the multisampling settings.
             */

            if (buffers < 0)
            {
#ifdef __EMSCRIPTEN__
                close_gl4es();
#endif
                log_errorf("Buffers cannot be negative!\n");
                SDL_GL_DeleteContext(context);
                context = NULL;
            }

            if (samples < 0)
            {
#ifdef __EMSCRIPTEN__
                close_gl4es();
#endif
                log_errorf("Samples cannot be negative!\n");
                SDL_GL_DeleteContext(context);
                context = NULL;
            }

            int buf = 0, smp = 0, stencil_size = 0;

            if (context) {
                SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &buf);
                SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &smp);
                SDL_GL_GetAttribute(SDL_GL_STENCIL_SIZE,       &stencil_size);
                solution_buf = buf;
                solution_smp = smp;
                solution_stencil_size = stencil_size;
            }

            if ((buf < buffers || smp < samples || stencil_size < stencil) && context)
            {
#ifdef __EMSCRIPTEN__
                close_gl4es();
#endif
                log_errorf("GL context does not meet minimum specifications!\n");
                SDL_GL_DeleteContext(context);
                context = NULL;
            }
#endif
        }
    }

    if (window && context)
    {
#if !_MSC_VER && !defined(__APPLE__) && !defined(__EMSCRIPTEN__) && !defined(__WII__)
        set_window_icon(ICON);
#endif

        log_printf("Created a window (%u, %dx%d, %s)\n",
                   SDL_GetWindowID(window),
                   w, h,
                   (f ? "fullscreen" : "windowed"));

        config_set_d(CONFIG_DISPLAY,    video_display());
        config_set_d(CONFIG_FULLSCREEN, f);

        if (SDL_GL_SetSwapInterval(vsync) != 0)
            config_set_d(CONFIG_VSYNC, 0);

        if (!glext_init())
            goto video_mode_failinit_window_context;

        video_resize(w, h);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

        glEnable(GL_NORMALIZE);
        glEnable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);

#if !ENABLE_OPENGLES
        glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL,
                      GL_SEPARATE_SPECULAR_COLOR);
#endif

        glPixelStorei(GL_PACK_ALIGNMENT,   1);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthFunc(GL_LEQUAL);

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        /* If GL supports multisample, and SDL got a multisample buffer... */

        if (glext_check_ext("ARB_multisample"))
        {
            SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &buffers);
            if (buffers) glEnable(GL_MULTISAMPLE);
        }
        else
        {
            glDisable(GL_MULTISAMPLE);
            config_set_d(CONFIG_MULTISAMPLE, 0);
        }
#endif

#if ENABLE_HMD
        /* Set up HMD display if requested. */

        if (hmd) hmd_init();
#endif

        /* Initialize screen snapshotting. */

        snapshot_init();

        video_show_cursor();

        /* Grab input immediately in HMD mode. */

        if (hmd_stat())
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_SetWindowMouseGrab(window, SDL_TRUE);
#else
            SDL_SetWindowGrab(window, SDL_TRUE);
#endif

        /* Recenter the cursor back in full screen mode. */

        if (config_get_d(CONFIG_FULLSCREEN))
            SDL_WarpMouseInWindow(window,
                                  video.window_w / 2,
                                  video.window_h / 2);

        config_set_d(CONFIG_DISPLAY, dpy);
        config_set_d(CONFIG_WIDTH,   video.window_w);
        config_set_d(CONFIG_HEIGHT,  video.window_h);
        video.aspect_ratio = (float) video.window_w / video.window_h;

        if (!video_init_fbo())
            video_quit_fbo();

        /* HACK: Get the monitor display device as Hatsune Miku. */

        video_get_hatsune_miku();

        config_save();
        return 1;
    }

video_mode_failinit_window_context:

#if NB_STEAM_API==0 && !defined(__EMSCRIPTEN__)
#if ENABLE_HMD
    /* If the mode failed, try it without stereo. */

    if (stereo)
    {
        config_set_d(CONFIG_STEREO, 0);
        goto video_mode_reconf;
    }
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
    /* If the mode failed, try decreasing the level of multisampling. */

    if (buffers)
    {
        config_set_d(CONFIG_MULTISAMPLE, samples / 2);
        goto video_mode_reconf;
    }
#endif

    /* If the mode failed, try decreasing the level of textures. */

    if (texture != 2)
    {
        config_set_d(CONFIG_TEXTURES, 2);
        goto video_mode_reconf;
    }

    /* If that mode failed, try it without reflections. */

    if (stencil)
    {
        config_set_d(CONFIG_REFLECTION, 0);
        goto video_mode_reconf;
    }

    /* If that mode failed, try it without v-sync. */

    if (vsync)
    {
        config_set_d(CONFIG_VSYNC, 0);
        goto video_mode_reconf;
    }

    /* If that mode failed, try it without background. */

    if (config_get_d(CONFIG_BACKGROUND) == 1)
    {
        config_set_d(CONFIG_BACKGROUND, 0);
        goto video_mode_reconf;
    }

    /* If that mode failed, try it without shadow. */

    if (config_get_d(CONFIG_SHADOW) == 1)
    {
        config_set_d(CONFIG_SHADOW, 0);
        goto video_mode_reconf;
    }

#if ENABLE_OPENGLES
    /* If that mode failed, try it without GLES. */

    if (init_gles)
    {
        init_gles = 0;
        goto video_mode_reconf;
    }
#endif

#if defined(ENABLE_MULTISAMPLE_SOLUTION) && \
    !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
    /* If that mode failed, get the solution. */

    if (window)
    {
        if (solution_buf < solution_smp)
            config_set_d(CONFIG_MULTISAMPLE, solution_smp);
        else if (solution_buf > solution_smp)
            config_set_d(CONFIG_MULTISAMPLE, solution_buf);
        else
            config_set_d(CONFIG_MULTISAMPLE, solution_smp);

#ifndef NDEBUG
        assert(solution_buf > -1 && solution_smp > -1);
#endif

        log_printf("Sampling buffer solution found!: Samples: %d; Buffers: %d\n", solution_smp, solution_buf);

        goto video_mode_reconf;
    }
#endif

    /* If THAT mode failed, punt. */
#else
#if defined(ENABLE_MULTISAMPLE_SOLUTION)
    /* Get the solution first. */

    if (window)
    {
        if (solution_buf < solution_smp)
            config_set_d(CONFIG_MULTISAMPLE, solution_smp);
        else if (solution_buf > solution_smp)
            config_set_d(CONFIG_MULTISAMPLE, solution_buf);
        else
            config_set_d(CONFIG_MULTISAMPLE, solution_smp);

#ifndef NDEBUG
        assert(solution_buf > -1 && solution_smp > -1);
#endif

        log_printf("Sampling buffer solution found!: Samples: %d; Buffers: %d\n", solution_smp, solution_buf);

        goto video_mode_reconf;
    }
#endif

    /* For some reasons, this may not work on oldest hardware. */

#endif

    return 0;
#endif
}

#if __cplusplus
extern "C"
#endif
int video_mode_auto_config(int f, int w, int h)
{
#if defined(__WII__)
    video.window_w     = video.device_w = w;
    video.window_h     = video.device_h = h;
    video.device_scale = (float) video.device_h / (float) video.window_h;

    glext_init();

    glViewport(0, 0,
               video.scale_w >= 0.01f ? video.device_w * video.scale_w : video.device_w,
               video.scale_h >= 0.01f ? video.device_h * video.scale_h : video.device_h);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

    glEnable(GL_NORMALIZE);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);

    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL,
                  GL_SEPARATE_SPECULAR_COLOR);

    glPixelStorei(GL_PACK_ALIGNMENT,   1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthFunc(GL_LEQUAL);

    video_show_cursor();
    return 1;
#else
#if ENABLE_OPENGLES
    int init_gles = 1;
#endif

    int stereo   = config_get_d(CONFIG_STEREO)      ? 1 : 0;
    int hmd      = config_get_d(CONFIG_HMD)         ? 1 : 0;

video_mode_auto_config_reconf:
    stereo   = config_get_d(CONFIG_STEREO)      ? 1 : 0;
    hmd      = config_get_d(CONFIG_HMD)         ? 1 : 0;

    int num_displays = 0;
    video_get_display_name(config_get_d(CONFIG_DISPLAY), &num_displays);

#if defined(__EMSCRIPTEN__)
    int dpy = config_get_d(CONFIG_DISPLAY);
#else
    int dpy =
        CLAMP(0, config_get_d(CONFIG_DISPLAY), num_displays - 1);
#endif

    if (num_displays < 1)
    {
        log_errorf("No displays provided!\n");
        return 0;
    }

    SDL_DisplayMode ddm;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_DisplayID *_dpys = SDL_GetDisplays(&num_displays);
    const SDL_DisplayMode *_tmp_ddm = SDL_GetCurrentDisplayMode(dpy);
    if (_tmp_ddm == 0)
#else
    if (SDL_GetDesktopDisplayMode(dpy, &ddm) != 0)
#endif
    {
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_free(_dpys);
#endif
        log_errorf("No display connected!: %d\n", dpy);
        return 0;
    }

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    ddm = *_tmp_ddm;
#endif

    SDL_Rect monitor_area_location;
    SDL_GetDisplayBounds(dpy, &monitor_area_location);

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_free(_dpys);
#endif

    int X = monitor_area_location.x + (ddm.w / 2) - (w / 2);
    int Y = monitor_area_location.y + (ddm.h / 2) - (h / 2);

    /*if (w > ddm.w ||
        h > ddm.h)
    {
        log_errorf("Window size exceeds the desktop resolution limit!: Current: %d/%d; Limit: %d/%d\n",
                   w, h, ddm.w, ddm.h);
        w = ddm.w;
        h = ddm.h;
    }*/

    if (X - monitor_area_location.x > ddm.w + monitor_area_location.x / 2 ||
        Y - monitor_area_location.y > ddm.h + monitor_area_location.y / 2)
    {
        log_errorf("Window position exceeds the desktop resolution limit during creation!: Current: %d/%d; Limit: %d/%d\n",
                   X, Y, ddm.w, ddm.h);
        X = MAX((ddm.w / 2) - (w / 2), 0) + monitor_area_location.x;
        Y = MAX((ddm.h / 2) - (h / 2), 0) + monitor_area_location.y;
    }

    hmd_free();

    video_quit();

#if ENABLE_OPENGLES
    if (init_gles) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,  SDL_GL_CONTEXT_PROFILE_ES);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    } else {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,  0);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    }
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,  0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
#endif

    SDL_GL_SetAttribute(SDL_GL_STEREO,             stereo);

    int auto_stencils = 1;
    int stencil_ok    = SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, auto_stencils);

    int auto_samples = 16;

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
    int smpbuf_ok    = SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, auto_samples ? 1 : 0);
    int smp_ok       = SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, auto_samples);
#else
    int smpbuf_ok    = SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0);
    int smp_ok       = SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);
#endif

    /*
     * Optional 16-bit double buffer with 16-bit depth buffer.
     *
     * TODO: Uncomment, if you want to set the required buffer.
     * Default RGB size: 2 - Either 5 (16-bit) or 8 (32-bit)
     * Default depth size: 8 - Either 8 or 16
     */

    const int rgb_size_fixed   = 2;
    const int depth_size_fixed = 8;

    SDL_GL_SetAttribute(SDL_GL_RED_SIZE,   rgb_size_fixed);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, rgb_size_fixed);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE,  rgb_size_fixed);

    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,   depth_size_fixed);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    log_printf("Creating a window (%dx%d, %s (auto configuration))\n",
               w, h, (f ? "fullscreen" : "windowed"));

    /* HACK: Tell which connected display amount are dependent. */

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    const int fullscreen_flags = SDL_WINDOW_FULLSCREEN;
#else
    int fullscreen_flags = num_displays <= 1 ? SDL_WINDOW_FULLSCREEN :
                                               SDL_WINDOW_FULLSCREEN_DESKTOP;
#endif

#if NB_STEAM_API==1 && !defined(__EMSCRIPTEN__)
    if (!window) {
#endif
#if __cplusplus
        try {
#endif
#ifndef __EMSCRIPTEN__
        if (w && h && TITLE)
#endif
        {
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            window = SDL_CreateWindow(TITLE, MAX(w, 320), MAX(h, 240),
#else
            window = SDL_CreateWindow(TITLE, X, Y, MAX(w, 320), MAX(h, 240),
#endif
                SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI
#ifndef __EMSCRIPTEN__
#ifdef RESIZEABLE_WINDOW
                | SDL_WINDOW_RESIZABLE
                | (config_get_d(CONFIG_MAXIMIZED) ? SDL_WINDOW_MAXIMIZED : 0)
#endif
                | (f ? fullscreen_flags : 0)
#endif
            );
        }

#if _WIN32 && _MSC_VER
        GAMEDBG_CHECK_SEGMENTATIONS_BOOL(UNREFERENCED_PARAMETER(0));
#endif

#ifdef RESIZEABLE_WINDOW
        if (config_get_d(CONFIG_MAXIMIZED)) SDL_MaximizeWindow(window);
#endif
#if __cplusplus
        } catch (const std::exception& xO) {
            log_errorf("Failure to create window!: Exception caught! (%s)\n", xO.what());
            return 0;
        } catch (const char *xS) {
            log_errorf("Failure to create window!: Exception caught! (%s)\n", xS);
            return 0;
        } catch (...) {
            log_errorf("Failure to create window!: Exception caught! (Unknown type)\n");
            return 0;
        }
#endif
#if NB_STEAM_API==1 && !defined(__EMSCRIPTEN__)
    }
    else
    {
        SDL_SetWindowFullscreen(window, f ? fullscreen_flags : 0);
        SDL_SetWindowPosition(window, X, Y);
        SDL_SetWindowSize(window, w, h);
    }
#endif

    int got_geforce = 0;

    while (auto_stencils > 0 && got_geforce == 0)
    {
        if (stencil_ok == 0)
        {
            if ((context = SDL_GL_CreateContext(window)))
            {
                int stn;

                if (SDL_GL_GetAttribute(SDL_GL_STENCIL_SIZE, &stn) != 0)
                    return 0;

                if (stn >= auto_stencils)
                {
#ifdef __EMSCRIPTEN__
                    close_gl4es();
#endif
                    SDL_GL_DeleteContext(context);
                    context = NULL;
                    config_set_d(CONFIG_REFLECTION, auto_stencils);
                    got_geforce = 1;
                }
                else if (auto_stencils != 0)
                {
#ifdef __EMSCRIPTEN__
                    close_gl4es();
#endif
                    SDL_GL_DeleteContext(context);
                    context = NULL;
                    auto_stencils /= 2;
                    if (SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, auto_stencils) == -1)
                        return 0;
                }
                else
                    return 0;
            }
        }
        else
            return 0;
    }

    got_geforce = 0;
    while (auto_samples > 0 && got_geforce == 0)
    {
        if (smpbuf_ok == 0 && smp_ok == 0)
        {
            if ((context = SDL_GL_CreateContext(window)))
            {
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
                int buf, smp;

                if (SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &buf) != 0 ||
                    SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &smp) != 0)
                    return 0;

                if (buf >= 1 && smp >= auto_samples)
                {
#ifdef __EMSCRIPTEN__
                    close_gl4es();
#endif
                    SDL_GL_DeleteContext(context);
                    context = NULL;
                    config_set_d(CONFIG_MULTISAMPLE, auto_samples);
                    got_geforce = 1;
                }
                else if (auto_samples != 0)
                {
#ifdef __EMSCRIPTEN__
                    close_gl4es();
#endif
                    SDL_GL_DeleteContext(context);
                    context = NULL;
                    auto_samples /= 2;
                    if (SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, auto_samples) != 0 &&
                        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, auto_samples ? 1 : 0) != 0)
                        return 0;
                }
                else
                    return 0;
#endif
            }
        }
        else
            return 0;
    }

    int solution_buf = 0, solution_smp = 0, solution_stencil_size = 0;

    if (window)
    {
#ifndef __EMSCRIPTEN__
#if _WIN32
        SDL_SetWindowMinimumSize(window, 800, 600);
#else
        SDL_SetWindowMinimumSize(window, 320, 240);
#endif
#endif

        config_set_d(CONFIG_HIGHDPI, 1);
        if ((context = SDL_GL_CreateContext(window)))
        {
#ifdef __EMSCRIPTEN__
            /* Weird hack to force gl4es to get MAX_TEXTURE_SIZE from WebGL. */
            extern void *emscripten_GetProcAddress(const char *name);
            set_getprocaddress(emscripten_GetProcAddress);

            initialize_gl4es();
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
            int buf = 0, smp = 0, stencil_size = 0;

            SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &buf);
            SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &smp);
            SDL_GL_GetAttribute(SDL_GL_STENCIL_SIZE,       &stencil_size);
            solution_buf = buf;
            solution_smp = smp;
            solution_stencil_size = stencil_size;

            if (buf < (auto_samples > 0 ? 1 : 0) || smp < auto_samples || stencil_size < auto_stencils)
            {
                log_errorf("GL context does not meet minimum specifications!\n");
                SDL_GL_DeleteContext(context);
                context = NULL;
                return 0;
            }
#endif
        }
    }

    if (window && context)
    {
#if !_MSC_VER && !defined(__APPLE__) && !defined(__EMSCRIPTEN__) && !defined(__WII__)
        set_window_icon(ICON);
#endif

        log_printf("Created a window (%u, %dx%d, %s (auto configuration))\n",
                   SDL_GetWindowID(window),
                   w, h,
                   (f ? "fullscreen" : "windowed"));

        config_set_d(CONFIG_DISPLAY,    video_display());
        config_set_d(CONFIG_FULLSCREEN, f);
        config_set_d(CONFIG_VSYNC,      1);

        if (SDL_GL_SetSwapInterval(1) != 0)
            config_set_d(CONFIG_VSYNC, 0);

        if (!glext_init())
            goto video_mode_auto_config_failinit_window_context;

        video_resize(w, h);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

        glEnable(GL_NORMALIZE);
        glEnable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);

#if !ENABLE_OPENGLES
        glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL,
                      GL_SEPARATE_SPECULAR_COLOR);
#endif

        glPixelStorei(GL_PACK_ALIGNMENT,   1);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthFunc(GL_LEQUAL);

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        /* If GL supports multisample, and SDL got a multisample buffer... */

        if (glext_check_ext("ARB_multisample"))
        {
            int buffers;
            SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &buffers);
            if (buffers) glEnable(GL_MULTISAMPLE);
        }
        else
        {
            glDisable(GL_MULTISAMPLE);
            config_set_d(CONFIG_MULTISAMPLE, 0);
        }
#endif

#if ENABLE_HMD
        /* Set up HMD display if requested. */

        if (hmd) hmd_init();
#endif

        /* Initialize screen snapshotting. */

        snapshot_init();

        video_show_cursor();

        /* Grab input immediately in HMD mode. */

        if (hmd_stat())
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            SDL_SetWindowMouseGrab(window, SDL_TRUE);
#else
            SDL_SetWindowGrab(window, SDL_TRUE);
#endif

        /* Set it back for recommended configurations. */

        config_set_d(CONFIG_MOTIONBLUR, glext_get_recommended());

        config_set_d(CONFIG_TEXTURES,   1);
        config_set_d(CONFIG_SHADOW,     1);
        config_set_d(CONFIG_BACKGROUND, 1);
#ifdef GL_GENERATE_MIPMAP_SGIS
        config_set_d(CONFIG_MIPMAP,     1);
#endif
#if defined(GL_TEXTURE_MAX_ANISOTROPY_EXT) && \
    GL_TEXTURE_MAX_ANISOTROPY_EXT != 0 && GL_TEXTURE_MAX_ANISOTROPY_EXT != -1
        config_set_d(CONFIG_ANISO,      2);
#endif

        /* Recenter the cursor back in full screen mode. */

        if (config_get_d(CONFIG_FULLSCREEN))
            SDL_WarpMouseInWindow(window,
                                  video.window_w / 2,
                                  video.window_h / 2);

        config_set_d(CONFIG_DISPLAY, dpy);
        config_set_d(CONFIG_WIDTH,   video.window_w);
        config_set_d(CONFIG_HEIGHT,  video.window_h);
        video.aspect_ratio = (float) video.window_w / video.window_h;

        if (!video_init_fbo())
            video_quit_fbo();

        /* HACK: Get the monitor display device as Hatsune Miku. */

        video_get_hatsune_miku();

        config_save();

        return 1;
    }

video_mode_auto_config_failinit_window_context:

#if ENABLE_OPENGLES
    if (init_gles)
    {
        init_gles = 0;
        goto video_mode_auto_config_reconf;
    }
#endif

#if defined(ENABLE_MULTISAMPLE_SOLUTION) && \
    !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
    /* Get the solution first. */

    if (window)
    {
        if (solution_buf < solution_smp)
            config_set_d(CONFIG_MULTISAMPLE, solution_smp);
        else if (solution_buf > solution_smp)
            config_set_d(CONFIG_MULTISAMPLE, solution_buf);
        else
            config_set_d(CONFIG_MULTISAMPLE, solution_smp);

#ifndef NDEBUG
        assert(solution_buf > -1 && solution_smp > -1);
#endif

        log_printf("Sampling buffer solution found!: Samples: %d; Buffers: %d\n", solution_smp, solution_buf);

        goto video_mode_auto_config_reconf;
    }
#endif
    /* For some reasons, this may not work on oldest hardware. */

    return 0;
#endif
}

/*---------------------------------------------------------------------------*/

int video_can_swap_window = 1;

static float ms     = 0;
static int   fps    = 0;
static int   last   = 0;
static int   ticks  = 0;
static int   frames = 0;

#if __cplusplus
extern "C"
#endif
int  video_perf(void)
{
    return fps;
}

#if __cplusplus
extern "C"
#endif
void video_swap(void)
{
    if (!video_can_swap_window) return;

    video_can_swap_window = 0;

    /* Windows Exclusive */

#if _WIN32 && NB_PB_SDL3==1 && !defined(__EMSCRIPTEN__)
    HWND curr_hwnd = GetForegroundWindow();
    char curr_hwnd_name[MAXSTR];

    GetWindowTextA(curr_hwnd, curr_hwnd_name, sizeof (curr_hwnd_name));

    if (strcmp(curr_hwnd_name, TITLE) == 0) {
        if (!video.disable_screencapture && config_cheat())
        {
            SetWindowDisplayAffinity(curr_hwnd, WDA_EXCLUDEFROMCAPTURE);
            video.disable_screencapture = 1;
        }
        else if (video.disable_screencapture && !config_cheat())
        {
            SetWindowDisplayAffinity(curr_hwnd, WDA_NONE);
            video.disable_screencapture = 0;
        }
    }
#elif _WIN32 && !defined(__EMSCRIPTEN__)
    SDL_SysWMinfo wm_info;
    SDL_VERSION(&wm_info.version);

    if (SDL_GetWindowWMInfo(window, &wm_info)) {
        HWND hWnd = wm_info.info.win.window;

        if (!video.disable_screencapture && config_cheat())
        {
            SetWindowDisplayAffinity(hWnd, WDA_EXCLUDEFROMCAPTURE);
            video.disable_screencapture = 1;
        }
        else if (video.disable_screencapture && !config_cheat())
        {
            SetWindowDisplayAffinity(hWnd, WDA_NONE);
            video.disable_screencapture = 0;
        }
    }
#endif

    int dt;

#if ENABLE_MOTIONBLUR!=0
    if (config_get_d(CONFIG_MOTIONBLUR)) video_motionblur_swap();
#endif

#if defined(__WII__)
    wiigl_swap_buffers();
#else
    if (hmd_stat()) hmd_swap();

    /* Take a screenshot of the complete back buffer and swap it. */

    snapshot_take();

    SDL_GL_SwapWindow(window);
#endif

    /* Accumulate time passed and frames rendered. */

    dt    = (int) SDL_GetTicks() - last;
    last += dt;

#ifdef FPS_REALTIME
    /* Compute frame time and frames-per-second stats. */

    if (dt > 0 && dt < 100)
    {
        fps = 1 / (0.001f * dt);
        ms  =      0.001f * dt;
    }

#if NB_STEAM_API==0 && !defined(LOG_NO_STATS)
    /* Output statistics if configured. */

    if (config_get_d(CONFIG_STATS) && dt > 0 && dt < 100)
        fprintf(stdout, "%4d %8.4f\n", fps, (double) ms);
#endif
#else
    frames += 1;
    ticks  += dt;

    /* Average over 250ms. */

    if (ticks > 1000)
    {
        /* Round the frames-per-second value to the nearest integer. */

        double k = 1000.0 * frames / ticks;
        double f = floor(k);
        double c = ceil (k);

        /* Compute frame time and frames-per-second stats. */

        fps = (int)   ((c - k < k - f) ? c : f);
        ms  = (float)  ticks / (float) frames;

        /* Reset the counters for the next update. */

        frames  = 0;
        ticks  -= 1000;

#if NB_STEAM_API==0 && !defined(LOG_NO_STATS)
        /* Output statistics if configured. */

        if (config_get_d(CONFIG_STATS) && dt > 0 && dt < 100)
            fprintf(stdout, "%4d %8.4f\n", fps, (double) ms);
#endif
    }
#endif
}

/*---------------------------------------------------------------------------*/

static int grabbed = 0;

#if __cplusplus
extern "C"
#endif
void video_set_grab(int w)
{
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
    if (opt_touch) return;

    if (w)
    {
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        SDL_SetEventEnabled(SDL_MOUSEMOTION, SDL_FALSE);

        SDL_WarpMouseInWindow(window,
                              video.window_w / 2,
                              video.window_h / 2);

        SDL_SetEventEnabled(SDL_MOUSEMOTION, SDL_TRUE);
#else
        SDL_EventState(SDL_MOUSEMOTION, SDL_IGNORE);

        SDL_WarpMouseInWindow(window,
                              video.window_w / 2,
                              video.window_h / 2);

        SDL_EventState(SDL_MOUSEMOTION, SDL_ENABLE);
#endif
    }

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_SetWindowRelativeMouseMode(window, SDL_TRUE);
    SDL_SetWindowMouseGrab(window, SDL_TRUE);
#else
    SDL_SetRelativeMouseMode(SDL_TRUE);
    SDL_SetWindowGrab(window, SDL_TRUE);
#endif
#endif
    video_hide_cursor();

    grabbed = 1;
}

#if __cplusplus
extern "C"
#endif
void video_clr_grab(void)
{
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_SetWindowRelativeMouseMode(window, SDL_FALSE);

    /* Never release the grab in HMD mode. */

    if (!hmd_stat()) SDL_SetWindowMouseGrab(window, SDL_FALSE);
#else
    SDL_SetRelativeMouseMode(SDL_FALSE);

    /* Never release the grab in HMD mode. */

    if (!hmd_stat()) SDL_SetWindowGrab(window, SDL_FALSE);
#endif
#endif

    video_show_cursor();

    grabbed = 0;
}

#if __cplusplus
extern "C"
#endif
int  video_get_grab(void)
{
    return grabbed;
}

/*---------------------------------------------------------------------------*/

#define VIDEO_FBO_WIDTH  (video.scale_w >= 0.01f ? video.device_w * video.scale_w : video.device_w) * 1.0f
#define VIDEO_FBO_HEIGHT (video.scale_h >= 0.01f ? video.device_h * video.scale_h : video.device_h) * 1.0f

#if !ENABLE_OPENGLES && !defined(__EMSCRIPTEN__)
static glsl video_glsl;

static struct fbo video_fbo = { 0, 0, 0 };
#endif

static GLuint video_vbo = 0;

static const char *video_vert[] = {
    "void main()\n",
    "{\n",
        "gl_TexCoord[0] = gl_MultiTexCoord0;\n",
        "gl_Position    = gl_Vertex;\n",
    "}\n",
};

/*
 * ES3 Vertex Shader (OpenGL only)
 */
static const char *video_vert_es3[] = {
    "#version 330 core\n",

    "layout (location = 0) in vec3 fbo_position;\n",
    "layout (location = 1) in vec2 fbo_texcoord;\n",

    "out vec2 fbo_uv;\n",

    "void main() {\n",
        "fbo_uv      = fbo_texcoord;\n",
        "gl_Position = vec4(fbo_position, 1.0);\n",
    "}\n",
};

static const char *video_frag[] = {
    "#version 120\n",

    "uniform sampler2D fbo_texture;\n",

    "void main() {\n",
        "vec2 fbo_uv = vec2(gl_TexCoord[0].x, gl_TexCoord[0].y);",
        //"gl_FragColor = vec4(fbo_uv.x, fbo_uv.y, 0.0, 1.0);\n",
        "gl_FragColor = texture2D(fbo_texture, fbo_uv);\n",
    "}\n",
};

/*
 * ES3 Fragment Shader (OpenGL only)
 */
static const char *video_frag_es3[] = {
    "#version 330 core\n",

    "in  vec2 fbo_uv;\n",

    "out vec4 fbo_frag_color;\n",

    "uniform sampler2D fbo_texture;\n",

    "void main() {\n",
        //"fbo_frag_color = vec4(fbo_uv.x, 1.0 - fbo_uv.y, 0.0, 1.0);\n",
        "fbo_frag_color = texture(fbo_texture, fbo_uv);\n",
    "}\n",
};

struct fbo_point {
    GLfloat x;
    GLfloat y;
    GLfloat u;
    GLfloat v;
};

#define scl 1

static const struct fbo_point fbo_rect[] = {
    { -1, -1, 0, 0 }, { +1, -1, 1, 0 },
    { -1, +1, 0, 1 }, { +1, +1, 1, 1 }
};

#undef scl

#if __cplusplus
extern "C"
#endif
int video_init_fbo(void)
{
#if !ENABLE_OPENGLES && !defined(__EMSCRIPTEN__)
    video_quit_fbo();

    if (gli.shader_objects && gli.framebuffer_object &&
        video.device_w * video.scale_w > 0 &&
        video.device_h * video.scale_h > 0)
    {
        GLboolean res = glsl_create(&video_glsl, sizeof (video_vert) / sizeof (char *), video_vert,
                                                 sizeof (video_frag) / sizeof (char *), video_frag);

        if (res != GL_TRUE)
            return 0;

        glGenBuffers_(1,              &video_vbo);
        glBindBuffer_(GL_ARRAY_BUFFER, video_vbo);
        glBufferData_(GL_ARRAY_BUFFER, sizeof (fbo_rect), fbo_rect, GL_STATIC_DRAW);
        glBindBuffer_(GL_ARRAY_BUFFER, 0);

        fbo_create(&video_fbo, VIDEO_FBO_WIDTH, VIDEO_FBO_HEIGHT);
    }

    if (!gli.shader_objects || !gli.framebuffer_object)
        log_errorf("GLEXT shader or frame buffer not initialized!\n");
    else if (!video_fbo.framebuffer)
    {
        log_errorf("Init framebuffer error!\n");
        video_quit_fbo();
    }

    return video_fbo.framebuffer;
#else
    return 0;
#endif
}

#if __cplusplus
extern "C"
#endif
void video_quit_fbo(void)
{
#if !ENABLE_OPENGLES && !defined(__EMSCRIPTEN__)
    if (gli.framebuffer_object)
    {
        if (video_fbo.framebuffer != 0)
        {
            glBindFramebuffer_(GL_FRAMEBUFFER, 0);
            fbo_delete(&video_fbo);

            video_fbo.framebuffer = 0;
        }

        if (video_vbo)
        {
            glDeleteBuffers_(1, &video_vbo);
            video_vbo = 0;
        }
    }

    if (gli.shader_objects && video_glsl.program)
        glsl_delete(&video_glsl);
#endif
}

#if __cplusplus
extern "C"
#endif
int video_bind_fbo(int f)
{
#if NB_HAVE_PB_BOTH==1 && \
    !ENABLE_OPENGLES && !defined(__EMSCRIPTEN__) && !defined(NDEBUG)
    if (gli.framebuffer_object && f != 0 &&
        video_vbo && video_fbo.framebuffer)
    {
        glBindFramebuffer_(GL_FRAMEBUFFER, video_fbo.framebuffer);
        glViewport(0, 0, VIDEO_FBO_WIDTH, VIDEO_FBO_HEIGHT);
        //glViewport(0, 0,
        //           video.scale_w >= 0.01f ? video.device_w * video.scale_w : video.device_w,
        //           video.scale_h >= 0.01f ? video.device_h * video.scale_h : video.device_h);
        glClear(GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT |
                (config_get_d(CONFIG_REFLECTION) ? GL_STENCIL_BUFFER_BIT : 0));

        if (glCheckFramebufferStatus_(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE)
            return 1;
        else return 0;
    }

    glBindFramebuffer_(GL_FRAMEBUFFER, 0);
    glViewport(0, 0,
               video.scale_w >= 0.01f ? video.device_w * video.scale_w : video.device_w,
               video.scale_h >= 0.01f ? video.device_h * video.scale_h : video.device_h);

    if (!video_glsl.program || !video_fbo.color_texture || !video_vbo)
        return 0;
    
    /*glClear(GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT |
            (config_get_d(CONFIG_REFLECTION) ? GL_STENCIL_BUFFER_BIT : 0));*/

    video_set_ortho();

#if !ENABLE_OPENGLES && !defined(__EMSCRIPTEN__)
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
#endif

    glDisableClientState(GL_NORMAL_ARRAY);
    glDisable           (GL_DEPTH_TEST);
    glDisable           (GL_STENCIL_TEST);
    glUseProgram_       (video_glsl.program);
    {
        const size_t s = sizeof (struct fbo_point);

        glColor4f_(1, 1, 1, 1);
        glBindBuffer_(GL_ARRAY_BUFFER, video_vbo);
        glBindTexture_(GL_TEXTURE_2D, video_fbo.color_texture);

        glVertexPointer  (2, GL_FLOAT, s, (GLvoid *) 0u);
        glTexCoordPointer(2, GL_FLOAT, s, (GLvoid *) 8u);

        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        glBindBuffer_(GL_ARRAY_BUFFER, 0);
    }
    glUseProgram_      (0);
    glEnable           (GL_DEPTH_TEST);
    glEnableClientState(GL_NORMAL_ARRAY);

#if !ENABLE_OPENGLES && !defined(__EMSCRIPTEN__)
    if (gli.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
#endif
#endif

    return 1;
}

/*---------------------------------------------------------------------------*/

#if ENABLE_MOTIONBLUR!=0
static int motionblur_renderable[VIDEO_MOTIONBLUR_MAX_TEXTURE];

static unsigned int motionblur_vbo;
static unsigned int motionblur_ebo;

static int   motionblur_index;
static float motionblur_alpha;

#if __cplusplus
extern "C"
#endif
void video_motionblur_init(void)
{
}

#if __cplusplus
extern "C"
#endif
void video_motionblur_quit(void)
{
}

#if __cplusplus
extern "C"
#endif
void video_motionblur_alpha_set(float a)
{
    motionblur_alpha = a;
}

#if __cplusplus
extern "C"
#endif
float video_motionblur_alpha_get(void)
{
    return motionblur_alpha;
}

#if __cplusplus
extern "C"
#endif
void video_motionblur_prep(void)
{
    if (motionblur_index >= VIDEO_MOTIONBLUR_MAX_TEXTURE) return;

    if (motionblur_renderable[motionblur_index] != 0) return;

    glViewport(0, 0,
               video.scale_w >= 0.01f ? video.device_w * video.scale_w : video.device_w,
               video.scale_h >= 0.01f ? video.device_h * video.scale_h : video.device_h);

    glClear(GL_DEPTH_BUFFER_BIT |
            (config_get_d(CONFIG_REFLECTION) ? GL_STENCIL_BUFFER_BIT : 0));
}

#if __cplusplus
extern "C"
#endif
void video_motionblur_swap(void)
{
    motionblur_index = 0;
}
#endif

/*---------------------------------------------------------------------------*/

#if __cplusplus
extern "C"
#endif
void video_calc_view(float *M, const float *c,
                               const float *p,
                               const float *u)
{
    float x[3];
    float y[3];
    float z[3];

    v_sub(z, p, c);
    v_nrm(z, z);
    v_crs(x, u, z);
    v_nrm(x, x);
    v_crs(y, z, x);

    m_basis(M, x, y, z);
}

/*---------------------------------------------------------------------------*/

#if __cplusplus
extern "C"
#endif
void video_set_perspective(float fov, float n, float f)
{
    if (hmd_stat()) hmd_persp(n, f);
    else
    {
        GLfloat r = fov / 2 * V_PI / 180;
        GLfloat s = fsinf(r);
        GLfloat c = fcosf(r) / s;

        GLfloat a = ((GLfloat) video.device_w /
                     (GLfloat) video.device_h);

        if (config_get_d(CONFIG_VIEW_FOV_NOSTALGIC) && a > 4.0f / 3.0f)
        {
            GLfloat a_eff = MIN(a, 16.0f / 9.0f);
            c *= (3.0f / 4.0f) * a_eff;
        }

        glMatrixMode(GL_PROJECTION);
        {
#if defined(__WII__)
            /* TODO: figure out why the matrix isn't working */
            GLfloat fH = ftanf(fov / 360.0 * V_PI) * n;
            GLfloat fW = fH * a;
            glFrustum(-fW, fW, -fH, fH, n, f);
#else
            GLfloat m[16] = {
                c / a, 0.0f,  0.0f,                    0.0f,
                0.0f,  c,     0.0f,                    0.0f,
                0.0f,  0.0f, -(f + n) / (f - n),      -1.0f,
                0.0f,  0.0f, -2.0f * n * f / (f - n),  0.0f
            };

            if (a >= 2.4444)
            {
                /*GLint panorama_width = 2560;
                GLint panorama_height = 1440;

                GLfloat panorama_r = 45.f * V_PI / 180;
                GLfloat panorama_s = fsinf(panorama_r);
                GLfloat panorama_c = fcosf(panorama_r) / panorama_s;

                GLfloat panorama_a = ((GLfloat) panorama_width /
                                      (GLfloat) panorama_height);

                GLfloat panorama_proj[16] = {
                    panorama_c / panorama_a, 0.0f,        0.0f,                    0.0f,
                    0.0f,                    panorama_c,  0.0f,                    0.0f,
                    0.0f,                    0.0f,       -(f + n) / (f - n),      -1.0f,
                    0.0f,                    0.0f,       -2.0f * n * f / (f - n),  0.0f
                };

                glLoadMatrixf(panorama_proj);*/
            }

            glLoadMatrixf(m);
#endif
        }

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }
}

#if __cplusplus
extern "C"
#endif
void video_set_ortho(void)
{
    if (hmd_stat()) hmd_ortho();
    else
    {
        GLfloat w = (GLfloat) video.device_w;
        GLfloat h = (GLfloat) video.device_h;

        glMatrixMode(GL_PROJECTION);

        glLoadIdentity();
        glOrtho_(0.0, w, 0.0, h, -1.0, +1.0);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }
}

#if __cplusplus
extern "C"
#endif
void video_set_current(void)
{
#if !defined(__WII__)
    if (!window || !context) return;
#endif

#if ENABLE_DUALDISPLAY==1
    //SDL_GL_MakeCurrent(window, context);
#endif
}

#if __cplusplus
extern "C"
#endif
void video_clear(void)
{
    glViewport(0, 0,
               video.scale_w >= 0.01f ? video.device_w * video.scale_w : video.device_w,
               video.scale_h >= 0.01f ? video.device_h * video.scale_h : video.device_h);

    glClear(GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT |
            (config_get_d(CONFIG_REFLECTION) ? GL_STENCIL_BUFFER_BIT : 0));
}

/*---------------------------------------------------------------------------*/

int video_get_hatsune_miku(void)
{
    if (video.hatsunemiku) return 1;
    if (!glext_get_hatsune_miku()) return 0;

    /*
     * HACK: Let's assume, how to use the Hatsune Miku Edition in case:
     * * XG27ACMEG-G with Hatsune Miku
     *
     * - Ersohn Styne
     */

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
#if NB_PB_SDL3==1
    int num_displays = 0;
    SDL_DisplayID *display_id = SDL_GetDisplays(&num_displays);

    if (display_id == NULL || num_displays == 0)
    {
        if (display_id) SDL_free(display_id);
        return 0;
    }
    else SDL_free(display_id);
#else
    const int num_displays = SDL_GetNumVideoDisplays();
    if (num_displays < 1) return 0;
#endif

    for (int i = 0; i < num_displays; i++)
    {
        int out_num_displays = 0;
        const char *name = video_get_display_name(i, &out_num_displays);

        if (name && *name && name[0])
            if (SDL_strcasestr(name, "XG27ACMEG-G") != NULL &&
                SDL_strcasestr(name, "hatsune")     != NULL &&
                SDL_strcasestr(name, "miku")        != NULL) {
                /* If the video display index was mismatched... */

                if (config_get_d(CONFIG_DISPLAY) != i) {
                    video_set_display(i);
                    config_set_d(CONFIG_DISPLAY, i);
                }

                video.hatsunemiku = 1;
                return 1;
            }
    }
#endif

    return 0;
}

/*---------------------------------------------------------------------------*/
