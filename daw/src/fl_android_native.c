/* SPDX-License-Identifier: GPL-3.0-only */
/* Native ARM64 ABI 6 fm1core for FrankenLucca Unleashed (RemoteFM1Android).
 * Compiles Felucca Unleashed's browser/emulator unit (web/emu/felucca_web.c) on top
 * of FM1VST's felucca_web family glue (fw_core.h) and Tier 2 parameter map
 * (core_felucca_params.c), adding:
 *   - Persistent lock-free/futex multi-core worker pool (up to 6 workers, NATIVE MC)
 *   - ARM64 Big/Prime cluster sched_setaffinity pinning via sysfs cpuinfo_max_freq
 *   - Optional Android APerformanceHintSession (ADPF) reporting for coordinator + workers
 *   - 64-bit pointer-safe fb1 (up to 480x360 RGB565 BE) & touch1 exports
 *   - Stereo audio input push (fm1core_audio_in)
 *   - Native fs1 host dispatch hooks (fm1core_set_fs_host / fl_native_fs_*) */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#if defined(__linux__) || defined(__ANDROID__)
#include <linux/futex.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#endif

#include "../../firmware/src/generated/about_meta.h"

#ifndef FM1CORE_ID
#define FM1CORE_ID "frankenlucca"
#endif
#ifndef FM1CORE_NAME
#define FM1CORE_NAME "FrankenLucca Unleashed"
#endif
#ifndef FM1CORE_VERSION
#define FM1CORE_VERSION FL_ABOUT_VERSION_NUM
#endif
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION FL_ABOUT_VERSION_TAG
#endif
#ifndef FM1CORE_FAMILY
#define FM1CORE_FAMILY "felucca_web"
#endif
#ifndef FM1CORE_LICENSE
#define FM1CORE_LICENSE FL_ABOUT_LICENSE
#endif
#ifndef FM1CORE_CREDITS
#define FM1CORE_CREDITS FL_ABOUT_FIRMWARE_CREDITS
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

/* --------------------------------------- Multi-Core futex worker pool --- */
#define FL_MC_MAX_WORKERS 6u
#define FL_MC_MAX_CPUS    64u

/* Slot states:
 *   0 = idle (awake/spinning)
 *   4 = idle (sleeping in futex)
 *   1 = job pending (worker executing / queued)
 *   3 = job pending + coordinator waiting in futex
 *   2 = shutdown requested */
enum {
    FL_ST_IDLE = 0u,
    FL_ST_PENDING = 1u,
    FL_ST_STOP = 2u,
    FL_ST_PENDING_WAIT = 3u,
    FL_ST_IDLE_SLEEP = 4u
};

typedef struct {
    _Alignas(64) _Atomic uint32_t state;
    void (*fn)(uintptr_t);
    uintptr_t arg;
    _Atomic int32_t tid;
    uint32_t index;
    int pin_big;
    pthread_t thread;
} fl_mc_slot_t;

static fl_mc_slot_t fl_mc_slots[FL_MC_MAX_WORKERS];
static uint32_t fl_mc_nworkers;
static uint32_t fl_mc_dispatched_mask;
static int fl_mc_started;
static int fl_mc_online;
static int fl_mc_big_cores;
static int fl_mc_big_pinned_workers;

#if defined(__linux__) || defined(__ANDROID__)
static cpu_set_t fl_mc_big_mask;
static cpu_set_t fl_mc_all_mask;
static int fl_mc_has_big_mask;
static int fl_mc_has_all_mask;

static inline void fl_futex_wait(_Atomic uint32_t *addr, uint32_t expected)
{
    syscall(SYS_futex, (void *)addr, FUTEX_WAIT_PRIVATE, (int)expected, NULL, NULL, 0);
}

static inline void fl_futex_wake(_Atomic uint32_t *addr, int count)
{
    syscall(SYS_futex, (void *)addr, FUTEX_WAKE_PRIVATE, count, NULL, NULL, 0);
}

static uint32_t fl_read_sysfs_u32(const char *path)
{
    FILE *f = fopen(path, "r");
    unsigned long v = 0ul;
    if (!f)
        return 0u;
    if (fscanf(f, "%lu", &v) != 1)
        v = 0ul;
    fclose(f);
    return (uint32_t)v;
}

static void fl_probe_cpu_topology(uint32_t *out_workers, int *out_big_cores)
{
    cpu_set_t proc_mask;
    int have_proc = (sched_getaffinity(0, sizeof proc_mask, &proc_mask) == 0);
    uint32_t freq[FL_MC_MAX_CPUS];
    uint8_t online[FL_MC_MAX_CPUS];
    uint32_t max_khz = 0u, min_khz = 0xFFFFFFFFu;
    uint32_t n_allowed = 0u, n_big = 0u, i;

    CPU_ZERO(&fl_mc_big_mask);
    CPU_ZERO(&fl_mc_all_mask);
    fl_mc_has_big_mask = 0;
    fl_mc_has_all_mask = 0;
    memset(freq, 0, sizeof freq);
    memset(online, 0, sizeof online);

    long nconf = sysconf(_SC_NPROCESSORS_CONF);
    uint32_t nscan = (nconf > 0 && nconf <= (long)FL_MC_MAX_CPUS) ? (uint32_t)nconf : FL_MC_MAX_CPUS;

    for (i = 0u; i < nscan; i++) {
        char path[96];
        if (have_proc && !CPU_ISSET((int)i, &proc_mask))
            continue;
        snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%u/online", i);
        {
            FILE *fo = fopen(path, "r");
            int is_on = 1;
            if (fo) {
                if (fscanf(fo, "%d", &is_on) != 1)
                    is_on = 1;
                fclose(fo);
            } else {
                snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%u/cpufreq/cpuinfo_max_freq", i);
                if (i > 0u && fl_read_sysfs_u32(path) == 0u) {
                    long nonl = sysconf(_SC_NPROCESSORS_ONLN);
                    if (nonl > 0 && i >= (uint32_t)nonl)
                        is_on = 0;
                }
            }
            if (!is_on)
                continue;
        }
        online[i] = 1u;
        CPU_SET((int)i, &fl_mc_all_mask);
        n_allowed++;

        snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%u/cpufreq/cpuinfo_max_freq", i);
        freq[i] = fl_read_sysfs_u32(path);
        if (freq[i] > max_khz)
            max_khz = freq[i];
        if (freq[i] > 0u && freq[i] < min_khz)
            min_khz = freq[i];
    }

    if (n_allowed == 0u) {
        long nonl = sysconf(_SC_NPROCESSORS_ONLN);
        if (nonl < 1) nonl = 1;
        n_allowed = (uint32_t)nonl;
        if (n_allowed > FL_MC_MAX_CPUS) n_allowed = FL_MC_MAX_CPUS;
        for (i = 0u; i < n_allowed; i++) {
            online[i] = 1u;
            CPU_SET((int)i, &fl_mc_all_mask);
        }
    }
    fl_mc_has_all_mask = (n_allowed > 0u);

    if (max_khz > 0u && min_khz < max_khz) {
        /* Consider cores within >=70% of peak frequency (Prime + Big/Mid performance tiers). */
        uint32_t thresh = (max_khz * 70u) / 100u;
        for (i = 0u; i < nscan; i++) {
            if (online[i] && freq[i] >= thresh) {
                CPU_SET((int)i, &fl_mc_big_mask);
                n_big++;
            }
        }
    } else {
        fl_mc_big_mask = fl_mc_all_mask;
        n_big = n_allowed;
    }
    fl_mc_has_big_mask = (n_big > 0u);

    uint32_t w = 0u;
    if (n_allowed >= 2u) {
        if (n_big >= 4u) {
            /* Match Big/Prime cluster without oversubscribing slow LITTLE cores on barriers:
             * 4 Big/Prime -> 3 workers (+1 coordinator = 4C),
             * 6+ Big/Perf -> 5..6 workers (+1 coordinator). */
            w = n_big - 1u;
        } else {
            w = n_allowed - 1u;
            if (w > 4u)
                w = 4u;
        }
        if (w > FL_MC_MAX_WORKERS)
            w = FL_MC_MAX_WORKERS;
        if (w == 0u)
            w = 1u;
    }
    *out_workers = w;
    *out_big_cores = (int)n_big;
}
#endif

static void *fl_mc_worker(void *arg_ptr)
{
    fl_mc_slot_t *s = (fl_mc_slot_t *)arg_ptr;
#if defined(__linux__) || defined(__ANDROID__)
    char tname[16];
    snprintf(tname, sizeof tname, "fl_mc_%u", s->index);
    pthread_setname_np(pthread_self(), tname);
    atomic_store_explicit(&s->tid, (int32_t)syscall(SYS_gettid), memory_order_release);

    if (s->pin_big && fl_mc_has_big_mask)
        sched_setaffinity(0, sizeof fl_mc_big_mask, &fl_mc_big_mask);
    else if (fl_mc_has_all_mask)
        sched_setaffinity(0, sizeof fl_mc_all_mask, &fl_mc_all_mask);

    {
        struct sched_param sp;
        memset(&sp, 0, sizeof sp);
        sp.sched_priority = 2;
        if (pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp) != 0)
            setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), -19);
    }
#endif

    for (;;) {
        uint32_t st = atomic_load_explicit(&s->state, memory_order_acquire);
        uint32_t spin = 0u;
        while (st == FL_ST_IDLE) {
            if (spin < 64u) {
                spin++;
#if defined(__aarch64__)
                __asm__ volatile("yield" ::: "memory");
#endif
                st = atomic_load_explicit(&s->state, memory_order_acquire);
            } else {
                uint32_t exp = FL_ST_IDLE;
                if (atomic_compare_exchange_strong_explicit(
                        &s->state, &exp, FL_ST_IDLE_SLEEP,
                        memory_order_acq_rel, memory_order_acquire)) {
#if defined(__linux__) || defined(__ANDROID__)
                    do {
                        fl_futex_wait(&s->state, FL_ST_IDLE_SLEEP);
                        st = atomic_load_explicit(&s->state, memory_order_acquire);
                    } while (st == FL_ST_IDLE_SLEEP);
#else
                    sched_yield();
                    st = atomic_load_explicit(&s->state, memory_order_acquire);
#endif
                } else {
                    st = exp;
                }
            }
        }
        if (st == FL_ST_STOP)
            break;

        if (s->fn)
            s->fn(s->arg);

        uint32_t prev = atomic_exchange_explicit(&s->state, FL_ST_IDLE, memory_order_acq_rel);
#if defined(__linux__) || defined(__ANDROID__)
        if (prev == FL_ST_PENDING_WAIT)
            fl_futex_wake(&s->state, 1);
#else
        (void)prev;
#endif
    }
    return NULL;
}

static void fl_mc_init(void)
{
    if (fl_mc_started) {
        fl_mc_online = (fl_mc_nworkers > 0u);
        return;
    }
    uint32_t nw = 0u, i;
    int n_big = 1;
#if defined(__linux__) || defined(__ANDROID__)
    fl_probe_cpu_topology(&nw, &n_big);
#else
    long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
    if (ncpu >= 2) {
        nw = (uint32_t)(ncpu - 1);
        if (nw > FL_MC_MAX_WORKERS)
            nw = FL_MC_MAX_WORKERS;
        n_big = (int)ncpu;
    }
#endif
    fl_mc_big_cores = n_big;
    fl_mc_nworkers = 0u;
    fl_mc_big_pinned_workers = 0;
    fl_mc_dispatched_mask = 0u;

    for (i = 0u; i < nw; i++) {
        fl_mc_slot_t *s = &fl_mc_slots[i];
        atomic_init(&s->state, FL_ST_IDLE);
        atomic_init(&s->tid, 0);
        s->fn = NULL;
        s->arg = 0u;
        s->index = i;
        s->pin_big = (n_big >= 2 && (int)i < n_big) ? 1 : 0;
        if (pthread_create(&s->thread, NULL, fl_mc_worker, s) != 0)
            break;
        if (s->pin_big)
            fl_mc_big_pinned_workers++;
        fl_mc_nworkers++;
    }
    fl_mc_started = (fl_mc_nworkers > 0u);
    fl_mc_online = fl_mc_started;
}

/* Optional ADPF (APerformanceHintManager / APerformanceHintSession) forward decl for shutdown cleanup. */
static void fl_adpf_shutdown(void);

static void fl_mc_shutdown(void)
{
    uint32_t i;
    fl_adpf_shutdown();
    if (!fl_mc_started) {
        fl_mc_online = 0;
        return;
    }
    fl_mc_online = 0;
    for (i = 0u; i < fl_mc_nworkers; i++) {
        fl_mc_slot_t *s = &fl_mc_slots[i];
        uint32_t prev = atomic_exchange_explicit(&s->state, FL_ST_STOP, memory_order_acq_rel);
#if defined(__linux__) || defined(__ANDROID__)
        if (prev == FL_ST_IDLE_SLEEP)
            fl_futex_wake(&s->state, 1);
#else
        (void)prev;
#endif
    }
    for (i = 0u; i < fl_mc_nworkers; i++)
        pthread_join(fl_mc_slots[i].thread, NULL);
    fl_mc_started = 0;
    fl_mc_nworkers = 0u;
    fl_mc_dispatched_mask = 0u;
}

static uint32_t fl_mc_workers(void)
{
    return fl_mc_online ? fl_mc_nworkers : 0u;
}

static int fl_mc_submit(void (*fn)(uintptr_t), uintptr_t arg)
{
    uint32_t i;
    if (!fl_mc_online)
        return 0;
    for (i = 0u; i < fl_mc_nworkers; i++) {
        if (fl_mc_dispatched_mask & (1u << i))
            continue;
        fl_mc_slot_t *s = &fl_mc_slots[i];
        uint32_t cur = atomic_load_explicit(&s->state, memory_order_acquire);
        if (cur != FL_ST_IDLE && cur != FL_ST_IDLE_SLEEP)
            continue;
        s->fn = fn;
        s->arg = arg;
        fl_mc_dispatched_mask |= (1u << i);
        uint32_t prev = atomic_exchange_explicit(&s->state, FL_ST_PENDING, memory_order_acq_rel);
#if defined(__linux__) || defined(__ANDROID__)
        if (prev == FL_ST_IDLE_SLEEP)
            fl_futex_wake(&s->state, 1);
#else
        (void)prev;
#endif
        return 1;
    }
    return 0;
}

static void fl_mc_wait_all(void)
{
    uint32_t i;
    uint32_t mask = fl_mc_dispatched_mask;
    if (!mask)
        return;
    for (i = 0u; i < fl_mc_nworkers; i++) {
        if (!(mask & (1u << i)))
            continue;
        fl_mc_slot_t *s = &fl_mc_slots[i];
        uint32_t spin = 0u;
        for (;;) {
            uint32_t st = atomic_load_explicit(&s->state, memory_order_acquire);
            if (st == FL_ST_IDLE || st == FL_ST_IDLE_SLEEP)
                break;
            if (spin < 32u) {
                spin++;
#if defined(__aarch64__)
                __asm__ volatile("yield" ::: "memory");
#endif
                continue;
            }
            if (st == FL_ST_PENDING) {
                uint32_t exp = FL_ST_PENDING;
                if (!atomic_compare_exchange_strong_explicit(
                        &s->state, &exp, FL_ST_PENDING_WAIT,
                        memory_order_acq_rel, memory_order_acquire))
                    continue;
                st = FL_ST_PENDING_WAIT;
            }
            if (st == FL_ST_PENDING_WAIT) {
#if defined(__linux__) || defined(__ANDROID__)
                fl_futex_wait(&s->state, FL_ST_PENDING_WAIT);
#else
                sched_yield();
#endif
            }
        }
    }
    fl_mc_dispatched_mask = 0u;
}

/* Legacy C1_ON / C1_RUN / C1_WAIT bridge over slot 0 of the futex pool */
static void (*fl_c1_legacy_fn)(uint32_t);
static void fl_c1_legacy_thunk(uintptr_t arg)
{
    if (fl_c1_legacy_fn)
        fl_c1_legacy_fn((uint32_t)arg);
}

static int fl_c1_on(void) { return fl_mc_online; }

static int fl_c1_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!fl_mc_online || fl_mc_dispatched_mask)
        return 0;
    fl_c1_legacy_fn = fn;
    return fl_mc_submit(fl_c1_legacy_thunk, (uintptr_t)arg);
}

static int fl_c1_wait(void)
{
    fl_mc_wait_all();
    return 0;
}

#define C1_ON() fl_c1_on()
#define C1_RUN(fn, arg) fl_c1_run((fn), (arg))
#define C1_WAIT() fl_c1_wait()
#define MC_WORKERS() fl_mc_workers()
#define MC_SUBMIT(fn, arg) fl_mc_submit((fn), (uintptr_t)(arg))
#define MC_WAIT_ALL() fl_mc_wait_all()

/* --------------------------- Optional Android ADPF (APerformanceHint) --- */
#if defined(__ANDROID__)
typedef struct APerformanceHintManager APerformanceHintManager;
typedef struct APerformanceHintSession APerformanceHintSession;
typedef APerformanceHintManager *(*fl_adpf_get_mgr_t)(void);
typedef APerformanceHintSession *(*fl_adpf_create_t)(APerformanceHintManager *, const int32_t *, size_t, int64_t);
typedef int (*fl_adpf_report_t)(APerformanceHintSession *, int64_t);
typedef int (*fl_adpf_update_t)(APerformanceHintSession *, int64_t);
typedef void (*fl_adpf_close_t)(APerformanceHintSession *);

static void *fl_adpf_lib;
static int fl_adpf_probed;
static APerformanceHintSession *fl_adpf_session;
static fl_adpf_report_t fl_adpf_report;
static fl_adpf_update_t fl_adpf_update;
static fl_adpf_close_t fl_adpf_close;
static int64_t fl_adpf_target_ns;

static void fl_adpf_ensure(uint32_t block_frames)
{
    if (fl_adpf_probed)
        return;
    fl_adpf_probed = 1;
    fl_adpf_lib = dlopen("libandroid.so", RTLD_NOW);
    if (!fl_adpf_lib)
        return;
    fl_adpf_get_mgr_t get_mgr = (fl_adpf_get_mgr_t)dlsym(fl_adpf_lib, "APerformanceHint_getManager");
    fl_adpf_create_t create_sess = (fl_adpf_create_t)dlsym(fl_adpf_lib, "APerformanceHint_createSession");
    fl_adpf_report = (fl_adpf_report_t)dlsym(fl_adpf_lib, "APerformanceHint_reportActualWorkDuration");
    fl_adpf_update = (fl_adpf_update_t)dlsym(fl_adpf_lib, "APerformanceHint_updateTargetWorkDuration");
    fl_adpf_close = (fl_adpf_close_t)dlsym(fl_adpf_lib, "APerformanceHint_closeSession");
    if (!get_mgr || !create_sess || !fl_adpf_report)
        return;
    APerformanceHintManager *mgr = get_mgr();
    if (!mgr)
        return;
    int32_t tids[FL_MC_MAX_WORKERS + 1u];
    size_t ntids = 0u, i;
    tids[ntids++] = (int32_t)syscall(SYS_gettid);
    for (i = 0u; i < fl_mc_nworkers && ntids < FL_MC_MAX_WORKERS + 1u; i++) {
        int32_t wtid = atomic_load_explicit(&fl_mc_slots[i].tid, memory_order_acquire);
        if (wtid > 0)
            tids[ntids++] = wtid;
    }
    int64_t target = (int64_t)((((uint64_t)(block_frames ? block_frames : 128u)) * 1000000000ull) / 44100ull);
    fl_adpf_session = create_sess(mgr, tids, ntids, target);
    if (fl_adpf_session)
        fl_adpf_target_ns = target;
}

static void fl_adpf_report_ns(int64_t elapsed_ns, uint32_t block_frames)
{
    fl_adpf_ensure(block_frames);
    if (!fl_adpf_session || !fl_adpf_report || elapsed_ns <= 0)
        return;
    int64_t target = (int64_t)((((uint64_t)(block_frames ? block_frames : 128u)) * 1000000000ull) / 44100ull);
    if (fl_adpf_update && target != fl_adpf_target_ns) {
        if (fl_adpf_update(fl_adpf_session, target) == 0)
            fl_adpf_target_ns = target;
    }
    fl_adpf_report(fl_adpf_session, elapsed_ns);
}

static void fl_adpf_shutdown(void)
{
    if (fl_adpf_session && fl_adpf_close) {
        fl_adpf_close(fl_adpf_session);
        fl_adpf_session = NULL;
    }
    fl_adpf_target_ns = 0;
    fl_adpf_probed = 0;
    if (fl_adpf_lib) {
        dlclose(fl_adpf_lib);
        fl_adpf_lib = NULL;
    }
}
#else
static void fl_adpf_report_ns(int64_t elapsed_ns, uint32_t block_frames)
{
    (void)elapsed_ns;
    (void)block_frames;
}
static void fl_adpf_shutdown(void) {}
#endif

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
    fl_mc_init();
    fm1core_fe_init(demo);
    fm1core_atexit(fl_mc_shutdown);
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
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    fl_fs_apply_now();
    fm1core_fe_audio(stereo, frames);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    int64_t elapsed_ns = ((int64_t)(t1.tv_sec - t0.tv_sec) * 1000000000LL) + (int64_t)(t1.tv_nsec - t0.tv_nsec);
    fl_adpf_report_ns(elapsed_ns, frames);
}

static void fl_native_shutdown(void)
{
    fm1core_fe_shutdown();
    fl_mc_shutdown();
}

/* --------------------------------- Multi-core & ADPF runtime telemetry --- */
FM1CORE_EXPORT int32_t fm1core_mc_workers(void)
{
    return fl_mc_online ? (int32_t)fl_mc_nworkers : 0;
}

FM1CORE_EXPORT int32_t fm1core_mc_cores(void)
{
    return fl_mc_online ? (1 + (int32_t)fl_mc_nworkers) : 1;
}

FM1CORE_EXPORT int32_t fm1core_mc_big_cores(void)
{
    return fl_mc_big_cores;
}

FM1CORE_EXPORT int32_t fm1core_mc_big_pinned(void)
{
    return fl_mc_online ? fl_mc_big_pinned_workers : 0;
}

FM1CORE_EXPORT int32_t fm1core_mc_adpf_active(void)
{
#if defined(__ANDROID__)
    return fl_adpf_session != NULL ? 1 : 0;
#else
    return 0;
#endif
}

/* ------------------------------------------------ ABI 6 descriptor --- */
static fm1core_t FRANKENLUCCA_CORE = {
    .abi_version = FM1CORE_ABI,
    .id = FM1CORE_ID,
    .name = FM1CORE_NAME,
    .version = FM1CORE_VERSION,
    .source_url = FL_ABOUT_REPO_URL,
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
    .credits = FM1CORE_CREDITS,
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
