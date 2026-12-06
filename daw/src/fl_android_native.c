/* SPDX-License-Identifier: GPL-3.0-only */
/* Native ARM64 ABI 6 fm1core for FrankenLucca Unleashed (RemoteFM1Android).
 * Compiles Felucca Unleashed's browser/emulator unit (web/emu/felucca_web.c) on top
 * of FM1VST's felucca_web family glue (fw_core.h) and Tier 2 parameter map
 * (core_felucca_params.c), adding:
 *   - Persistent high-priority pthread CPU2 worker (C1_ON / C1_RUN / C1_WAIT)
 *   - 64-bit pointer-safe fb1 (up to 480x360 RGB565 BE) & touch1 exports
 *   - Stereo audio input push (fm1core_audio_in)
 *   - Native fs1 host dispatch hooks (fm1core_set_fs_host / fl_native_fs_*) */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <pthread.h>
#include <sched.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#if defined(__linux__)
#include <sys/resource.h>
#include <sys/syscall.h>
#endif

#ifndef FM1CORE_ID
#define FM1CORE_ID "frankenlucca"
#endif
#ifndef FM1CORE_NAME
#define FM1CORE_NAME "FrankenLucca Unleashed"
#endif
#ifndef FM1CORE_VERSION
#define FM1CORE_VERSION "0.90"
#endif
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v0.90"
#endif
#ifndef FM1CORE_FAMILY
#define FM1CORE_FAMILY "felucca_web"
#endif
#ifndef FM1CORE_LICENSE
#define FM1CORE_LICENSE "GPL-3.0-only"
#endif
#ifndef FELUCCA_ID
#define FELUCCA_ID "FM-1_918"
#endif
#ifndef FELUCCA_UNLEASHED
#define FELUCCA_UNLEASHED 1
#endif
#ifndef FELUCCA_ADPCM
#define FELUCCA_ADPCM 1
#endif
#ifndef FELUCCA_SLICE
#define FELUCCA_SLICE 1
#endif
#ifndef FM1CORE_RFM1
#define FM1CORE_RFM1 1
#endif
#ifndef FELUCCA_CPU2
#define FELUCCA_CPU2 1
#endif
#ifndef FM1CORE_NATIVE_FS1
#define FM1CORE_NATIVE_FS1 1
#endif

/* ------------------------------------------------ CPU2 pthread worker --- */
static pthread_t fl_c1_thread;
static pthread_mutex_t fl_c1_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t fl_c1_cv_work = PTHREAD_COND_INITIALIZER;
static pthread_cond_t fl_c1_cv_done = PTHREAD_COND_INITIALIZER;
static void (*fl_c1_fn)(uint32_t);
static uint32_t fl_c1_arg;
static int fl_c1_has_job;
static int fl_c1_stop;
static int fl_c1_started;
static int fl_c1_online;

static void *fl_c1_worker(void *unused)
{
    (void)unused;
#if defined(__linux__) || defined(__ANDROID__)
    pthread_setname_np(pthread_self(), "fl_cpu2");
    {
        struct sched_param sp;
        memset(&sp, 0, sizeof sp);
        sp.sched_priority = 2;
        if (pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp) != 0) {
            setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), -19);
        }
    }
#endif
    pthread_mutex_lock(&fl_c1_mu);
    for (;;) {
        void (*fn)(uint32_t);
        uint32_t arg;
        while (!fl_c1_has_job && !fl_c1_stop)
            pthread_cond_wait(&fl_c1_cv_work, &fl_c1_mu);
        if (fl_c1_stop && !fl_c1_has_job)
            break;
        fn = fl_c1_fn;
        arg = fl_c1_arg;
        pthread_mutex_unlock(&fl_c1_mu);
        if (fn)
            fn(arg);
        pthread_mutex_lock(&fl_c1_mu);
        fl_c1_has_job = 0;
        pthread_cond_signal(&fl_c1_cv_done);
    }
    pthread_mutex_unlock(&fl_c1_mu);
    return NULL;
}

static void fl_c1_init(void)
{
    long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
    if (ncpu < 2) {
        fl_c1_online = 0;
        return;
    }
    pthread_mutex_lock(&fl_c1_mu);
    if (!fl_c1_started) {
        fl_c1_stop = 0;
        fl_c1_has_job = 0;
        fl_c1_fn = NULL;
        fl_c1_arg = 0;
        if (pthread_create(&fl_c1_thread, NULL, fl_c1_worker, NULL) == 0) {
            fl_c1_started = 1;
            fl_c1_online = 1;
        } else {
            fl_c1_online = 0;
        }
    } else {
        fl_c1_online = 1;
    }
    pthread_mutex_unlock(&fl_c1_mu);
}

static void fl_c1_shutdown(void)
{
    pthread_mutex_lock(&fl_c1_mu);
    if (!fl_c1_started) {
        fl_c1_online = 0;
        pthread_mutex_unlock(&fl_c1_mu);
        return;
    }
    fl_c1_online = 0;
    fl_c1_stop = 1;
    pthread_cond_signal(&fl_c1_cv_work);
    pthread_mutex_unlock(&fl_c1_mu);
    pthread_join(fl_c1_thread, NULL);
    pthread_mutex_lock(&fl_c1_mu);
    fl_c1_started = 0;
    fl_c1_stop = 0;
    fl_c1_has_job = 0;
    fl_c1_fn = NULL;
    pthread_mutex_unlock(&fl_c1_mu);
}

static int fl_c1_on(void)
{
    return fl_c1_online;
}

static int fl_c1_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!fl_c1_online)
        return 0;
    pthread_mutex_lock(&fl_c1_mu);
    if (!fl_c1_started || fl_c1_stop || fl_c1_has_job) {
        pthread_mutex_unlock(&fl_c1_mu);
        return 0;
    }
    fl_c1_fn = fn;
    fl_c1_arg = arg;
    fl_c1_has_job = 1;
    pthread_cond_signal(&fl_c1_cv_work);
    pthread_mutex_unlock(&fl_c1_mu);
    return 1;
}

static int fl_c1_wait(void)
{
    pthread_mutex_lock(&fl_c1_mu);
    while (fl_c1_has_job)
        pthread_cond_wait(&fl_c1_cv_done, &fl_c1_mu);
    pthread_mutex_unlock(&fl_c1_mu);
    return 0;
}

#define C1_ON() fl_c1_on()
#define C1_RUN(fn, arg) fl_c1_run((fn), (arg))
#define C1_WAIT() fl_c1_wait()

/* ---------------------------------------------- fs1 native host hooks --- */
typedef int32_t (*fm1_fs_req_fn)(int32_t op, const char *path, int32_t path_len, int64_t offset, void *buf, int32_t len, void *ctx);
typedef int32_t (*fm1_fs_poll_fn)(int32_t id, void *ctx);
typedef void (*fm1_fs_cancel_fn)(int32_t id, void *ctx);
typedef int32_t (*fm1_fs_changed_fn)(void *ctx);
typedef void (*fm1_fs_apply_fn)(void *ctx);

static void *fl_fs_ctx;
static fm1_fs_req_fn fl_fs_req;
static fm1_fs_poll_fn fl_fs_poll;
static fm1_fs_cancel_fn fl_fs_cancel;
static fm1_fs_changed_fn fl_fs_changed;
static fm1_fs_apply_fn fl_fs_apply;

int32_t fl_native_fs_request(int32_t op, const char *path, int32_t path_len, int64_t offset, void *buf, int32_t len)
{
    return fl_fs_req ? fl_fs_req(op, path, path_len, offset, buf, len, fl_fs_ctx) : -8;
}

int32_t fl_native_fs_poll(int32_t id)
{
    return fl_fs_poll ? fl_fs_poll(id, fl_fs_ctx) : -8;
}

void fl_native_fs_cancel(int32_t id)
{
    if (fl_fs_cancel)
        fl_fs_cancel(id, fl_fs_ctx);
}

int32_t fl_native_fs_changed(void)
{
    return fl_fs_changed ? fl_fs_changed(fl_fs_ctx) : 0;
}

static void fl_fs_apply_now(void)
{
    if (fl_fs_apply)
        fl_fs_apply(fl_fs_ctx);
}

/* --------------------------------------------------- felucca_web unit --- */
#define FM1CORE_FW_P fe
#define FM1CORE_FW_WEB_C "web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "firmware/src/editor.c"
#define FM1CORE_FW_OTA_C "firmware/bsp/chip/ota.c"
#define FM1CORE_FW_HOST_FRAMES 1
#define FM1CORE_FW_KB_VEL 1

static int felucca_unleashed_sx_accept(const uint8_t *f, uint32_t n);
static void felucca_unleashed_lcd_out(void);
#define FM1CORE_FW_BEFORE_BOOT() (fm1core_fw_sxi.accept = felucca_unleashed_sx_accept)
#define FM1CORE_FW_LCD_OUT(p) ((void)(p), felucca_unleashed_lcd_out())

#include "fw_core.h"

/* ---------------------------------------- fb1 / touch1 / audio_in / fs1 --- */
#define FL_FB1_MAGIC   0x31424652u
#define FL_FB1_VERSION 1u
#define FL_FB1_MAX_W   480u
#define FL_FB1_MAX_H   360u

typedef struct {
    uint32_t magic;    /* 0x31424652u ('RFB1') */
    uint32_t version;  /* 1u */
    uint16_t max_w, max_h, width, height, stride, pad;
    uint32_t writes, flags;
    const uint16_t *px;
} fm1core_fb_info_t;

static fm1core_fb_info_t fl_fb_info;

static void fl_fb1_sync(void)
{
    fl_fb_info.magic   = FL_FB1_MAGIC;
    fl_fb_info.version = FL_FB1_VERSION;
    fl_fb_info.max_w   = FL_FB1_MAX_W;
    fl_fb_info.max_h   = FL_FB1_MAX_H;
    fl_fb_info.width   = (uint16_t)web_fb_w;
    fl_fb_info.height  = (uint16_t)web_fb_h;
    fl_fb_info.stride  = (uint16_t)web_fb_w;
    fl_fb_info.pad     = 0u;
    fl_fb_info.writes  = web_draws;
    fl_fb_info.flags   = (web_fb_w > 240u || web_fb_h > 240u) ? 1u : 0u;
    fl_fb_info.px      = web_fb;
}

static void felucca_unleashed_lcd_out(void)
{
    fm1panel_t *p = FM1CORE_PANEL;
    fl_fb1_sync();
    if (web_draws == p->lcd_writes)
        return;
    if (web_fb_w == FM1P_LCD_W && web_fb_h == FM1P_LCD_H) {
        fm1p_lcd_out(p, web_fb, web_draws);
        return;
    }
    {
        const uint32_t cw = web_fb_w < FM1P_LCD_W ? web_fb_w : FM1P_LCD_W;
        const uint32_t ch = web_fb_h < FM1P_LCD_H ? web_fb_h : FM1P_LCD_H;
        uint32_t y;
        for (y = 0; y < ch; y++) {
            memcpy(&p->lcd[y * FM1P_LCD_W], &web_fb[y * web_fb_w], cw * sizeof(uint16_t));
            if (cw < FM1P_LCD_W)
                memset(&p->lcd[y * FM1P_LCD_W + cw], 0, (FM1P_LCD_W - cw) * sizeof(uint16_t));
        }
        if (ch < FM1P_LCD_H)
            memset(&p->lcd[ch * FM1P_LCD_W], 0, (FM1P_LCD_H - ch) * FM1P_LCD_W * sizeof(uint16_t));
    }
    p->lcd_writes = web_draws;
}

FM1CORE_EXPORT const fm1core_fb_info_t *fm1core_fb(void)
{
    ul_fb1_host = 1u;
    fl_fb1_sync();
    return &fl_fb_info;
}

FM1CORE_EXPORT int32_t fm1core_fb_resize(int32_t w, int32_t h)
{
    int32_t rc;
    ul_fb1_host = 1u;
    if (w < (int32_t)FM1P_LCD_W || w > (int32_t)FL_FB1_MAX_W ||
        h < (int32_t)FM1P_LCD_H || h > (int32_t)FL_FB1_MAX_H)
        return 0;
    rc = ul_fb_resize(w, h);
    if (rc) {
        fl_fb1_sync();
        if (web_booted && !web_boot_ms)
            ui_draw();
        fm1core_fw_out();
    }
    return rc;
}

FM1CORE_EXPORT int32_t fm1core_touch(int32_t kind, int32_t x, int32_t y, int32_t pointer_id)
{
    int32_t handled;
    if (!web_booted || web_boot_ms)
        return 0;
    handled = ul_touch_event(kind, x, y, pointer_id);
    if (handled) {
        ui_draw();
        fm1core_fw_out();
    }
    return handled;
}

FM1CORE_EXPORT void fm1core_audio_in(const int16_t *stereo, uint32_t frames)
{
    ul_ain_push_stereo(stereo, frames);
}

FM1CORE_EXPORT void fm1core_set_fs_host(void *ctx, fm1_fs_req_fn req, fm1_fs_poll_fn poll,
                                        fm1_fs_cancel_fn cancel, fm1_fs_changed_fn changed,
                                        fm1_fs_apply_fn apply)
{
    fl_fs_ctx = ctx;
    fl_fs_req = req;
    fl_fs_poll = poll;
    fl_fs_cancel = cancel;
    fl_fs_changed = changed;
    fl_fs_apply = apply;
}

/* Accept raw Sequential Prophet-5 Rev 4 SysEx (F0 01 31/32 02/03/06 ... F7),
 * Sequential Prophet-600 (F0 01 02 ... F7), GliGli P600 (F0 00 61 16 01 ... F7),
 * and Guru-600 frames (F0 7D 47 36 ... F7) in addition to Felucca editor (7D 46 4C). */
static int felucca_unleashed_sx_accept(const uint8_t *f, uint32_t n)
{
    if (n >= 3u && f[0] == 1u && (f[1] == 0x31u || f[1] == 0x32u) &&
        (f[2] == 2u || f[2] == 3u || f[2] == 6u))
        return 1;
    if (n >= 3u && f[0] == 0x01u && f[1] == 0x02u)
        return 1;
    if (n >= 5u && f[0] == 0x00u && f[1] == 0x61u && f[2] == 0x16u && f[3] == 0x01u)
        return 1;
    if (n >= 4u && f[0] == 0x7Du && f[1] == 0x47u && f[2] == 0x36u)
        return 1;
    return fm1core_fw_sx_accept(f, n);
}

/* Tier 2 parameter map and live knob targets (reaches the firmware's statics). */
#include "core_felucca_params.c"

/* ------------------------------------------- lifecycle / fs1 wrappers --- */
static void fl_native_init(int demo)
{
    fl_c1_init();
    fm1core_fe_init(demo);
    fm1core_atexit(fl_c1_shutdown);
}

static void fl_native_tick(uint32_t ms)
{
    fl_fs_apply_now();
    fm1core_fe_tick(ms);
}

static void fl_native_frame(void)
{
    fl_fs_apply_now();
    fm1core_fe_frame();
}

static void fl_native_idle(void)
{
    fl_fs_apply_now();
    fm1core_fe_idle();
}

static void fl_native_audio(int16_t *stereo, uint32_t frames)
{
    fl_fs_apply_now();
    fm1core_fe_audio(stereo, frames);
}

static void fl_native_shutdown(void)
{
    fm1core_fe_shutdown();
    fl_c1_shutdown();
}

/* ------------------------------------------------ ABI 6 descriptor --- */
static fm1core_t FRANKENLUCCA_CORE = {
    .abi_version = FM1CORE_ABI,
    .id = FM1CORE_ID,
    .name = FM1CORE_NAME,
    .version = FM1CORE_VERSION,
    .source_url = "https://github.com/cibernakaq/Felucca-Unleashed",
    .family = FM1CORE_FAMILY,
    .license = FM1CORE_LICENSE,
    .gated = NULL,
    .flash_size = 0x100000u,
    .button_names = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC",
                     "OCT-", "OCT+"},
    .params = NULL,
    .nparams = 0,
    .panel = &fm1core_fe_panel,
    .keymap = NULL,
    .options = fm1core_fe_options,
    .boot_options = fm1core_fe_boot_options,
    .init = fl_native_init,
    .tick = fl_native_tick,
    .frame = fl_native_frame,
    .idle = fl_native_idle,
    .audio = fl_native_audio,
    .midi_in = fm1core_fe_midi_in,
    .midi_out_take = fm1core_fe_midi_out_take,
    .dump = fm1core_fe_dump,
    .stats = fm1core_fe_stats,
    .ui_info = fm1core_fe_ui_info,
    .shutdown = fl_native_shutdown,
    .halted = fm1core_fe_halted,
    .flash_stage = fm1core_fe_flash_stage,
    .flash = fm1core_fe_flash,
    .flash_dirty = fm1core_fe_flash_dirty,
    .flash_sync = fm1core_fe_flash_sync,
    .param_epoch = fm1core_fe_param_epoch,
    .knob_target = fm1core_fe_knob_target,
    .credits = NULL,
};

FM1CORE_EXPORT const fm1core_t *fm1core_get(uint32_t abi_version)
{
    if (abi_version != FM1CORE_ABI)
        return NULL;
    if (!FRANKENLUCCA_CORE.keymap)
        FRANKENLUCCA_CORE.keymap = fm1core_fe_keymap();
    if (!FRANKENLUCCA_CORE.params)
        FRANKENLUCCA_CORE.params = fm1core_fe_params(&FRANKENLUCCA_CORE.nparams);
    return &FRANKENLUCCA_CORE;
}
