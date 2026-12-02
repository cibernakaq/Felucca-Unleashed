/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Fantasy CFW shared folder interface (rfm1_host_1 / capability "fs1", VIRTUAL-CARTS.md).
 * Provides asynchronous, non-blocking access to unlimited user files under /data/:
 *   /data/projects/<name>.f11   - Full FUN11 multi-track projects
 *   /data/patterns/<name>.fpt   - Full per-track 512-step patterns + timing + track motion
 *   /data/songs/<name>.fsg      - 127-section Song chains
 *   /data/p600/<name>.syx       - Prophet-600 Sequential / GliGli SysEx patches & banks
 * Never blocks the audio ISR; degrades gracefully on FS_ENOFOLDER or non-fs1 hosts. */
#ifndef UNLEASHED_FS1_UL_C
#define UNLEASHED_FS1_UL_C

enum {
    FS1_OP_STAT = 1,
    FS1_OP_LIST = 2,
    FS1_OP_READ = 3,
    FS1_OP_WRITE = 4,
    FS1_OP_DELETE = 5,
    FS1_OP_MKDIR = 6
};

enum {
    FS1_OK = 0,
    FS1_PENDING = -1,
    FS1_ENOENT = -2,
    FS1_EACCES = -3,
    FS1_EIO = -4,
    FS1_ENOSPC = -5,
    FS1_EBUSY = -6,
    FS1_ECANCELED = -7,
    FS1_ENOFOLDER = -8
};

enum {
    FS1_KIND_PROJ = 0,
    FS1_KIND_PAT  = 1,
    FS1_KIND_SONG = 2,
    FS1_KIND_P600 = 3,
    FS1_KIND_WTAB = 4,
    FS1_KIND_SMP  = 5,
    FS1_KIND_N    = 6
};

#define FS1_MAX_FILES 64u
#define FS1_NAME_LEN  24u
#define FS1_BUF_CAP   (2048u * 1024u)
#define FS1_CHUNK_CAP (512u * 1024u)

static const char *const FS1_DIRS[FS1_KIND_N] = {
    "/data/projects",
    "/data/patterns",
    "/data/songs",
    "/data/p600",
    "/data/wavetables",
    "/data/samples"
};
static const char *const FS1_EXTS[FS1_KIND_N] = {
    ".f11",
    ".fpt",
    ".fsg",
    ".syx",
    ".wt",
    ".wav"
};
static const char *const FS1_KIND_SHORT[FS1_KIND_N] = {
    "PROJ",
    "PAT",
    "SONG",
    "P600",
    "WTAB",
    "SAMP"
};

#if defined(__wasm32__) && defined(FM1CORE_RFM1)
#ifdef __attribute__
#pragma push_macro("__attribute__")
#undef __attribute__
#define FS1_RESTORE_ATTR 1
#endif
__attribute__((import_module("rfm1_host_1"), import_name("fs_request")))
extern int32_t rfm1_fs_request(int32_t op, const char *path, int32_t path_len,
                               int64_t offset, void *buf, int32_t len);
__attribute__((import_module("rfm1_host_1"), import_name("fs_poll")))
extern int32_t rfm1_fs_poll(int32_t id);
__attribute__((import_module("rfm1_host_1"), import_name("fs_cancel")))
extern void rfm1_fs_cancel(int32_t id);
__attribute__((import_module("rfm1_host_1"), import_name("fs_changed")))
extern int32_t rfm1_fs_changed(void);
#ifdef FS1_RESTORE_ATTR
#pragma pop_macro("__attribute__")
#undef FS1_RESTORE_ATTR
#endif
#else
static int32_t rfm1_fs_request(int32_t op, const char *path, int32_t path_len,
                               int64_t offset, void *buf, int32_t len)
{
    (void)op; (void)path; (void)path_len; (void)offset; (void)buf; (void)len;
    return FS1_ENOFOLDER;
}
static int32_t rfm1_fs_poll(int32_t id) { (void)id; return FS1_ENOFOLDER; }
static void rfm1_fs_cancel(int32_t id) { (void)id; }
static int32_t rfm1_fs_changed(void) { return 0; }
#endif

enum {
    FS1_JOB_NONE = 0,
    FS1_JOB_MKDIR,
    FS1_JOB_LIST,
    FS1_JOB_WRITE,
    FS1_JOB_READ,
    FS1_JOB_DELETE
};

typedef void (*fs1_done_fn)(int rc, uint32_t bytes);

static struct {
    uint8_t ready;          /* 1 after folder probed and /data subdirs checked */
    uint8_t available;      /* 1 if host has RemoteFM1 folder active */
    uint8_t kind;           /* selected browser category FS1_KIND_* */
    uint8_t cursor[FS1_KIND_N];
    uint8_t count[FS1_KIND_N];
    uint8_t scanned[FS1_KIND_N];
    char names[FS1_KIND_N][FS1_MAX_FILES][FS1_NAME_LEN];
    int32_t last_changed;
    uint32_t ui_ver;

    int32_t req_id;
    uint8_t job;
    uint8_t job_kind;
    uint8_t mkdir_step;
    uint8_t pend_op;
    uint8_t pend_kind;
    int32_t last_rc;
    char pend_name[FS1_NAME_LEN];
    uint32_t list_off;
    uint32_t job_len;
    uint32_t job_off;
    char job_path[64];
    fs1_done_fn cb;
    uint8_t buf[FS1_BUF_CAP];
    uint8_t list_buf[2048];
} fs1 __attribute__((section(".pool")));

static uint32_t fs1_str_len(const char *s)
{
    uint32_t n = 0;
    while (s[n]) n++;
    return n;
}

static void fs1_build_path(char *out, uint32_t cap, uint32_t kind, const char *name)
{
    const char *dir = FS1_DIRS[kind % FS1_KIND_N];
    const char *ext = FS1_EXTS[kind % FS1_KIND_N];
    uint32_t i = 0, j = 0, dl = fs1_str_len(dir), nl = fs1_str_len(name), el = fs1_str_len(ext);
    int has_ext = nl >= el;
    if ((kind == FS1_KIND_WTAB || kind == FS1_KIND_SMP) && nl >= 4u) {
        char e0 = name[nl - 4], e1 = name[nl - 3], e2 = name[nl - 2], e3 = name[nl - 1];
        if (e1 >= 'A' && e1 <= 'Z') e1 = (char)(e1 + 32);
        if (e2 >= 'A' && e2 <= 'Z') e2 = (char)(e2 + 32);
        if (e3 >= 'A' && e3 <= 'Z') e3 = (char)(e3 + 32);
        if (e0 == '.' && e1 == 'w' && e2 == 'a' && e3 == 'v')
            has_ext = 1;
    }
    if (has_ext && nl >= el && ext[2] != name[nl - 1]) {
        /* keep explicit .wav extension for WTAB */
    } else if (has_ext) {
        for (j = 0; j < el; j++) {
            char a = name[nl - el + j], b = ext[j];
            if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
            if (a != b) { has_ext = 0; break; }
        }
    }
    for (j = 0; j < dl && i + 2u < cap; j++) out[i++] = dir[j];
    out[i++] = '/';
    for (j = 0; j < nl && i + 1u < cap; j++) {
        char c = name[j];
        if (c == '/' || c == '\\' || c < 32) c = '_';
        out[i++] = c;
    }
    if (!has_ext)
        for (j = 0; j < el && i + 1u < cap; j++) out[i++] = ext[j];
    out[i] = 0;
}

static void fs1_invalidate_all(void)
{
    uint32_t k;
    for (k = 0; k < FS1_KIND_N; k++)
        fs1.scanned[k] = 0;
}

static int fs1_busy(void) { return fs1.job != FS1_JOB_NONE; }

static void fs1_cancel_job(void)
{
    if (fs1.req_id > 0)
        rfm1_fs_cancel(fs1.req_id);
    fs1.req_id = 0;
    fs1.job = FS1_JOB_NONE;
    fs1.cb = 0;
}

static int fs1_save_named(uint32_t kind, const char *name);
static int fs1_start_list(uint32_t kind);
static int fs1_start_read(uint32_t kind, const char *name, fs1_done_fn cb);
static void fs1_on_read_done(int rc, uint32_t bytes);

static void fs1_queue_boot_op(uint8_t op, uint32_t kind, const char *name)
{
    fs1.pend_op = op;
    fs1.pend_kind = (uint8_t)(kind % FS1_KIND_N);
    if (name && name[0])
        str_cpy(fs1.pend_name, name, sizeof fs1.pend_name);
    else
        fs1.pend_name[0] = 0;
}

static int fs1_start_mkdir(uint32_t step)
{
    static const char *const DIRS[6] = {
        "/data/projects", "/data/patterns", "/data/songs", "/data/p600", "/data/wavetables", "/data/samples"
    };
    if (step >= 6u) {
        uint8_t pop = fs1.pend_op, pk = fs1.pend_kind;
        fs1.job = FS1_JOB_NONE;
        fs1.ready = 1;
        fs1.available = 1;
        fs1.pend_op = 0;
        if (pop == 1u)
            (void)fs1_save_named(pk, fs1.pend_name[0] ? fs1.pend_name : 0);
        else if (pop == 2u)
            (void)fs1_start_read(pk, fs1.pend_name, fs1_on_read_done);
        else if (pop == 3u)
            (void)fs1_start_list(pk);
        return 0;
    }
    fs1.job = FS1_JOB_MKDIR;
    fs1.mkdir_step = (uint8_t)step;
    fs1.req_id = rfm1_fs_request(FS1_OP_MKDIR, DIRS[step], (int32_t)fs1_str_len(DIRS[step]), 0, 0, 0);
    if (fs1.req_id <= 0) {
        if (fs1.req_id == FS1_ENOFOLDER)
            fs1.available = 0;
        fs1.job = FS1_JOB_NONE;
        fs1.ready = 1;
        fs1.pend_op = 0;
        return fs1.req_id;
    }
    fs1.available = 1;
    return 1;
}

static int fs1_start_list(uint32_t kind)
{
    const char *dir = FS1_DIRS[kind % FS1_KIND_N];
    if (fs1.job == FS1_JOB_MKDIR) {
        fs1_queue_boot_op(3u, kind, 0);
        return 1;
    }
    if (fs1_busy()) return FS1_EBUSY;
    fs1.job = FS1_JOB_LIST;
    fs1.job_kind = (uint8_t)(kind % FS1_KIND_N);
    fs1.list_off = 0;
    fs1.count[fs1.job_kind] = 0;
    fs1.scanned[fs1.job_kind] = 0;
    fs1.req_id = rfm1_fs_request(FS1_OP_LIST, dir, (int32_t)fs1_str_len(dir),
                                 0, fs1.list_buf, (int32_t)sizeof fs1.list_buf);
    if (fs1.req_id <= 0) {
        int32_t rc = fs1.req_id;
        if (rc == FS1_ENOFOLDER) fs1.available = 0;
        fs1.job = FS1_JOB_NONE;
        return rc;
    }
    return 1;
}

static int fs1_start_write(uint32_t kind, const char *name, const void *data, uint32_t len, fs1_done_fn cb)
{
    uint32_t chunk;
    if (fs1_busy()) return FS1_EBUSY;
    if (!data || len > FS1_BUF_CAP) return FS1_EIO;
    fs1_build_path(fs1.job_path, sizeof fs1.job_path, kind, name);
    if (data != fs1.buf)
        memcpy(fs1.buf, data, len);
    fs1.job = FS1_JOB_WRITE;
    fs1.job_kind = (uint8_t)(kind % FS1_KIND_N);
    fs1.job_len = len;
    fs1.job_off = 0;
    fs1.cb = cb;
    chunk = len > FS1_CHUNK_CAP ? FS1_CHUNK_CAP : len;
    fs1.req_id = rfm1_fs_request(FS1_OP_WRITE, fs1.job_path, (int32_t)fs1_str_len(fs1.job_path),
                                 -1, fs1.buf, (int32_t)chunk);
    if (fs1.req_id <= 0) {
        int32_t rc = fs1.req_id;
        if (rc == FS1_ENOFOLDER) fs1.available = 0;
        fs1.job = FS1_JOB_NONE;
        if (cb) cb(rc, 0);
        return rc;
    }
    return 1;
}

static int fs1_start_read(uint32_t kind, const char *name, fs1_done_fn cb)
{
    uint32_t chunk;
    if (fs1.job == FS1_JOB_MKDIR) {
        fs1_queue_boot_op(2u, kind, name);
        return 1;
    }
    if (fs1_busy()) return FS1_EBUSY;
    fs1_build_path(fs1.job_path, sizeof fs1.job_path, kind, name);
    fs1.job = FS1_JOB_READ;
    fs1.job_kind = (uint8_t)(kind % FS1_KIND_N);
    fs1.job_len = 0;
    fs1.job_off = 0;
    fs1.cb = cb;
    chunk = FS1_BUF_CAP > FS1_CHUNK_CAP ? FS1_CHUNK_CAP : FS1_BUF_CAP;
    fs1.req_id = rfm1_fs_request(FS1_OP_READ, fs1.job_path, (int32_t)fs1_str_len(fs1.job_path),
                                 0, fs1.buf, (int32_t)chunk);
    if (fs1.req_id <= 0) {
        int32_t rc = fs1.req_id;
        if (rc == FS1_ENOFOLDER) fs1.available = 0;
        fs1.job = FS1_JOB_NONE;
        if (cb) cb(rc, 0);
        return rc;
    }
    return 1;
}

static int fs1_start_delete(uint32_t kind, const char *name, fs1_done_fn cb)
{
    if (fs1_busy()) return FS1_EBUSY;
    fs1_build_path(fs1.job_path, sizeof fs1.job_path, kind, name);
    fs1.job = FS1_JOB_DELETE;
    fs1.job_kind = (uint8_t)(kind % FS1_KIND_N);
    fs1.cb = cb;
    fs1.req_id = rfm1_fs_request(FS1_OP_DELETE, fs1.job_path, (int32_t)fs1_str_len(fs1.job_path),
                                 0, 0, 0);
    if (fs1.req_id <= 0) {
        int32_t rc = fs1.req_id;
        if (rc == FS1_ENOFOLDER) fs1.available = 0;
        fs1.job = FS1_JOB_NONE;
        if (cb) cb(rc, 0);
        return rc;
    }
    return 1;
}

static void fs1_parse_list_chunk(uint32_t kind, uint32_t entries)
{
    uint32_t pos = 0, i;
    for (i = 0; i < entries && pos + 2u <= sizeof fs1.list_buf; i++) {
        uint8_t is_dir = fs1.list_buf[pos++];
        uint8_t nlen = fs1.list_buf[pos++];
        if (pos + nlen > sizeof fs1.list_buf) break;
        if (!is_dir && nlen > 0u && fs1.count[kind] < FS1_MAX_FILES) {
            uint32_t c = fs1.count[kind]++, k;
            uint32_t cp = nlen < FS1_NAME_LEN - 1u ? nlen : FS1_NAME_LEN - 1u;
            for (k = 0; k < cp; k++)
                fs1.names[kind][c][k] = (char)fs1.list_buf[pos + k];
            fs1.names[kind][c][cp] = 0;
        }
        pos += nlen;
    }
}

static void fs1_boot(void)
{
    memset(&fs1, 0, sizeof fs1);
    fs1.last_changed = rfm1_fs_changed();
    (void)fs1_start_mkdir(0);
}

static uint8_t ul_usr_auto_slot __attribute__((section(".pool")));
static ul_usr_proj_t ul_usr_auto_cfg __attribute__((section(".pool")));

static void fs1_on_auto_smp_done(int rc, uint32_t bytes)
{
    uint32_t slot = ul_usr_auto_slot % UL_USR_SMP_SLOTS;
    if (rc == FS1_OK && bytes > 0u &&
        ul_usr_import_wav(slot, fs1.buf, bytes, ul_usr_auto_cfg.name)) {
        ul_usr_meta_t *m = &ul_usr_meta[slot];
        if (ul_usr_auto_cfg.root16 > 0)
            m->root16 = ul_usr_auto_cfg.root16;
        if (ul_usr_auto_cfg.loop_on && ul_usr_auto_cfg.loop_e > ul_usr_auto_cfg.loop_s + 16u &&
            ul_usr_auto_cfg.loop_e <= m->len) {
            m->loop_s  = ul_usr_auto_cfg.loop_s;
            m->loop_e  = ul_usr_auto_cfg.loop_e;
            m->loop_on = 1u;
        }
        fs1.ui_ver++;
        ui.force = 1;
    }
}

static void fs1_poll_tick(void)
{
    int32_t chg = rfm1_fs_changed();
    int32_t r;
    if (chg != fs1.last_changed) {
        fs1.last_changed = chg;
        fs1_invalidate_all();
        if (!fs1.available && !fs1_busy())
            (void)fs1_start_mkdir(0);
    }
    if (!fs1_busy()) {
        if (fs1.ready && fs1.available) {
            uint32_t s;
            for (s = 0u; s < UL_USR_SMP_SLOTS; s++) {
                if (!ul_usr_pend[s].active) continue;
                ul_usr_proj_t cfg = ul_usr_pend[s];
                ul_usr_pend[s].active = 0u;
                if (cfg.name[0]) {
                    if (ul_usr_meta[s].loaded && strcmp(ul_usr_meta[s].name, cfg.name) == 0) {
                        if (cfg.root16 > 0) ul_usr_meta[s].root16 = cfg.root16;
                        if (cfg.loop_on && cfg.loop_e > cfg.loop_s + 16u && cfg.loop_e <= ul_usr_meta[s].len) {
                            ul_usr_meta[s].loop_s  = cfg.loop_s;
                            ul_usr_meta[s].loop_e  = cfg.loop_e;
                            ul_usr_meta[s].loop_on = 1u;
                        }
                    } else {
                        ul_usr_auto_slot = (uint8_t)s;
                        ul_usr_auto_cfg = cfg;
                        (void)fs1_start_read(FS1_KIND_SMP, cfg.name, fs1_on_auto_smp_done);
                        break;
                    }
                }
            }
        }
        return;
    }
    if (fs1.req_id <= 0)
        return;
    r = rfm1_fs_poll(fs1.req_id);
    if (r == FS1_PENDING)
        return;
    fs1.last_rc = r;
    fs1.req_id = 0;
    if (fs1.job == FS1_JOB_MKDIR) {
        if (r == FS1_ENOFOLDER) {
            fs1.available = 0;
            fs1.ready = 1;
            fs1.job = FS1_JOB_NONE;
            fs1.pend_op = 0;
        } else {
            /* FS1_OK or already-exists (EIO/EACCES): proceed to next subdir */
            (void)fs1_start_mkdir((uint32_t)fs1.mkdir_step + 1u);
        }
        return;
    }
    if (fs1.job == FS1_JOB_LIST) {
        if (r <= 0) {
            fs1.scanned[fs1.job_kind] = 1;
            fs1.job = FS1_JOB_NONE;
            if (fs1.cursor[fs1.job_kind] >= fs1.count[fs1.job_kind] && fs1.count[fs1.job_kind] > 0)
                fs1.cursor[fs1.job_kind] = (uint8_t)(fs1.count[fs1.job_kind] - 1u);
        } else {
            fs1_parse_list_chunk(fs1.job_kind, (uint32_t)r);
            fs1.list_off += (uint32_t)r;
            if (fs1.count[fs1.job_kind] >= FS1_MAX_FILES) {
                fs1.scanned[fs1.job_kind] = 1;
                fs1.job = FS1_JOB_NONE;
            } else {
                const char *dir = FS1_DIRS[fs1.job_kind];
                fs1.req_id = rfm1_fs_request(FS1_OP_LIST, dir, (int32_t)fs1_str_len(dir),
                                             (int64_t)fs1.list_off, fs1.list_buf, (int32_t)sizeof fs1.list_buf);
                if (fs1.req_id <= 0) {
                    fs1.scanned[fs1.job_kind] = 1;
                    fs1.job = FS1_JOB_NONE;
                }
            }
        }
        return;
    }
    if (fs1.job == FS1_JOB_READ) {
        fs1_done_fn cb = fs1.cb;
        if (r > 0) {
            uint32_t add = (uint32_t)r;
            if (fs1.job_off + add > FS1_BUF_CAP)
                add = FS1_BUF_CAP - fs1.job_off;
            fs1.job_off += add;
            if (fs1.job_off < FS1_BUF_CAP) {
                uint32_t rem = FS1_BUF_CAP - fs1.job_off;
                uint32_t chunk = rem > FS1_CHUNK_CAP ? FS1_CHUNK_CAP : rem;
                fs1.req_id = rfm1_fs_request(FS1_OP_READ, fs1.job_path, (int32_t)fs1_str_len(fs1.job_path),
                                             (int64_t)fs1.job_off, fs1.buf + fs1.job_off, (int32_t)chunk);
                if (fs1.req_id > 0)
                    return;
            }
        }
        fs1.job = FS1_JOB_NONE;
        fs1.cb = 0;
        if (cb)
            cb(r < 0 ? r : FS1_OK, fs1.job_off);
        return;
    }
    if (fs1.job == FS1_JOB_WRITE) {
        fs1_done_fn cb = fs1.cb;
        if (r > 0 && fs1.job_off + (uint32_t)r < fs1.job_len) {
            fs1.job_off += (uint32_t)r;
            uint32_t rem = fs1.job_len - fs1.job_off;
            uint32_t chunk = rem > FS1_CHUNK_CAP ? FS1_CHUNK_CAP : rem;
            fs1.req_id = rfm1_fs_request(FS1_OP_WRITE, fs1.job_path, (int32_t)fs1_str_len(fs1.job_path),
                                         (int64_t)fs1.job_off, fs1.buf + fs1.job_off, (int32_t)chunk);
            if (fs1.req_id > 0)
                return;
        }
        if (r >= 0) {
            fs1.scanned[fs1.job_kind] = 0;
            fs1.ui_ver++;
        }
        fs1.job = FS1_JOB_NONE;
        fs1.cb = 0;
        if (cb)
            cb(r < 0 ? r : FS1_OK, r > 0 ? fs1.job_off + (uint32_t)r : fs1.job_off);
        return;
    }
    if (fs1.job == FS1_JOB_DELETE) {
        fs1_done_fn cb = fs1.cb;
        if (r >= 0) {
            fs1.scanned[fs1.job_kind] = 0;
            fs1.ui_ver++;
        }
        fs1.job = FS1_JOB_NONE;
        fs1.cb = 0;
        if (cb)
            cb(r < 0 ? r : FS1_OK, 0u);
        return;
    }
    fs1.ui_ver++;
}

/* ---------------- Binary Pattern (.fpt) & Song (.fsg) serializers -------- */
#define FPT_MAGIC 0x31545046u /* "FPT1" */
#define FSG_MAGIC 0x31475346u /* "FSG1" */

static int (*fs1_p600_load_fn)(const uint8_t *buf, uint32_t len);
static uint32_t (*fs1_p600_export_fn)(uint8_t *buf, uint32_t cap);

static inline void fs1_wr16(uint8_t *b, uint16_t v) { memcpy(b, &v, 2); }
static inline uint16_t fs1_rd16(const uint8_t *b) { uint16_t v; memcpy(&v, b, 2); return v; }
static inline void fs1_wr32(uint8_t *b, uint32_t v) { memcpy(b, &v, 4); }
static inline uint32_t fs1_rd32(const uint8_t *b) { uint32_t v; memcpy(&v, b, 4); return v; }

static uint32_t fs1_pack_pattern(uint8_t *dst, uint32_t cap, const track_t *t)
{
    uint32_t k = trk_index(t), i, used = 0, mc = 0, pos = 0, crc;
    for (i = 0; i < NSTEP; i++)
        if (!proj_step_is_empty(&t->step[i]))
            used++;
    for (i = 0; i < motion.count; i++)
        if (MOTION_TRK(&motion.event[i]) == k)
            mc++;
    if (24u + used * 11u + mc * 6u + 4u > cap)
        return 0;
    fs1_wr32(dst + 0, FPT_MAGIC);
    fs1_wr16(dst + 4, 1u);
    fs1_wr16(dst + 6, (uint16_t)used);
    fs1_wr16(dst + 8, (uint16_t)t->p[P_SLEN]);
    fs1_wr16(dst + 10, (uint16_t)t->p[P_SDIV]);
    fs1_wr16(dst + 12, (uint16_t)t->p[P_SQNT]);
    fs1_wr16(dst + 14, (uint16_t)t->p[P_SSWING]);
    dst[16] = t->eng_req;
    dst[17] = t->preset;
    fs1_wr16(dst + 18, (uint16_t)mc);
    pos = 20u;
    for (i = 0; i < NSTEP; i++) {
        if (proj_step_is_empty(&t->step[i]))
            continue;
        fs1_wr16(dst + pos, (uint16_t)i);
        pos += 2u;
        pos += proj_step_pack(dst + pos, &t->step[i]);
    }
    for (i = 0; i < motion.count; i++) {
        const motion_event_t *e = &motion.event[i];
        if (MOTION_TRK(e) != k)
            continue;
        fs1_wr16(dst + pos + 0, (uint16_t)MOTION_STEP(e));
        fs1_wr16(dst + pos + 2, e->param);
        fs1_wr16(dst + pos + 4, (uint16_t)e->value);
        pos += 6u;
    }
    crc = proj_hash(dst, pos);
    fs1_wr32(dst + pos, crc);
    return pos + 4u;
}

static int fs1_unpack_pattern(const uint8_t *src, uint32_t len, track_t *t)
{
    uint32_t i, used, mc, pos = 20u, f;
    if (len < 24u || fs1_rd32(src) != FPT_MAGIC || fs1_rd16(src + 4) != 1u)
        return 0;
    used = fs1_rd16(src + 6);
    mc = fs1_rd16(src + 18);
    if (20u + used * 11u + mc * 6u + 4u > len)
        return 0;
    if (fs1_rd32(src + 20u + used * 11u + mc * 6u) != proj_hash(src, 20u + used * 11u + mc * 6u))
        return 0;
    load_begin(t, UNDO_PAT);
    track_defaults_steps(t);
    t->p[P_SLEN] = (int16_t)clamp((int16_t)fs1_rd16(src + 8), 1, NSTEP);
    t->p[P_SDIV] = (int16_t)param_fit(&TP[P_SDIV], (int16_t)fs1_rd16(src + 10));
    t->p[P_SQNT] = (int16_t)param_fit(&TP[P_SQNT], (int16_t)fs1_rd16(src + 12));
    t->p[P_SSWING] = (int16_t)param_fit(&TP[P_SSWING], (int16_t)fs1_rd16(src + 14));
    for (i = 0; i < used; i++) {
        uint16_t si = fs1_rd16(src + pos);
        pos += 2u;
        if (si < NSTEP)
            (void)proj_step_unpack(&t->step[si], src + pos);
        pos += 9u;
    }
    f = motion_guard();
    motion_clear(t);
    for (i = 0; i < mc; i++) {
        uint16_t st = fs1_rd16(src + pos + 0);
        uint16_t prm = fs1_rd16(src + pos + 2);
        int16_t val = (int16_t)fs1_rd16(src + pos + 4);
        pos += 6u;
        if (st < NSTEP && motion.count < MOTION_MAX)
            (void)motion_put(t, st, prm & (uint16_t)~MOTION_LOCK, val, prm & MOTION_LOCK);
    }
    motion_unguard(f);
    load_end(t);
    cursor_fix();
    return 1;
}

static uint32_t fs1_pack_song(uint8_t *dst, uint32_t cap)
{
    uint32_t n = chain_config.count <= CHAIN_ROWS ? chain_config.count : CHAIN_ROWS;
    uint32_t bytes = 8u + n * (uint32_t)sizeof(chain_row_t), crc;
    if (bytes + 4u > cap)
        return 0;
    fs1_wr32(dst + 0, FSG_MAGIC);
    fs1_wr16(dst + 4, 1u);
    fs1_wr16(dst + 6, (uint16_t)n);
    if (n)
        memcpy(dst + 8, chain_config.row, n * sizeof(chain_row_t));
    crc = proj_hash(dst, bytes);
    fs1_wr32(dst + bytes, crc);
    return bytes + 4u;
}

static int fs1_unpack_song(const uint8_t *src, uint32_t len)
{
    uint32_t n;
    chain_config_t c;
    if (len < 12u || fs1_rd32(src) != FSG_MAGIC || fs1_rd16(src + 4) != 1u)
        return 0;
    n = fs1_rd16(src + 6);
    if (n > CHAIN_ROWS || 8u + n * (uint32_t)sizeof(chain_row_t) + 4u > len)
        return 0;
    if (fs1_rd32(src + 8u + n * (uint32_t)sizeof(chain_row_t)) != proj_hash(src, 8u + n * (uint32_t)sizeof(chain_row_t)))
        return 0;
    if (chain_busy())
        return 0;
    chain_defaults(&c);
    c.count = (uint8_t)n;
    if (n)
        memcpy(c.row, src + 8, n * sizeof(chain_row_t));
    if (!chain_valid(&c))
        return 0;
    chain_config = c;
    ui.song_row = 0;
    return 1;
}

/* ----------------------- High-level UI / SysEx ops ----------------------- */
static void fs1_on_write_done(int rc, uint32_t bytes)
{
    (void)bytes;
    if (rc == FS1_OK) {
        fs1.ui_ver++;
        ui_message("FILE SAVED");
        (void)fs1_start_list(fs1.job_kind);
    } else {
        ui_message(rc == FS1_ENOFOLDER ? "NO /data FOLDER" : "DISK SAVE ERROR");
    }
    ui.force = 1;
}

static void fs1_on_delete_done(int rc, uint32_t bytes)
{
    (void)bytes;
    if (rc == FS1_OK) {
        fs1.ui_ver++;
        ui_message("FILE DELETED");
        (void)fs1_start_list(fs1.job_kind);
    } else {
        ui_message("DELETE ERROR");
    }
    ui.force = 1;
}

static void fs1_on_read_done(int rc, uint32_t bytes)
{
    int ok = 0;
    if (rc == FS1_OK && bytes > 0u) {
        if (fs1.job_kind == FS1_KIND_PROJ) {
            if (proj_import(&proj_scratch, fs1.buf, (int)bytes) && !project_restore_runtime(&proj_scratch)) {
                ok = 1;
                proj_kept_now();
                ui_message("PROJECT LOADED");
            }
        } else if (fs1.job_kind == FS1_KIND_PAT) {
            if (fs1_unpack_pattern(fs1.buf, bytes, TSEL)) {
                ok = 1;
                ui_message("PATTERN LOADED");
            }
        } else if (fs1.job_kind == FS1_KIND_SONG) {
            if (fs1_unpack_song(fs1.buf, bytes)) {
                ok = 1;
                ui_message("SONG LOADED");
            }
        } else if (fs1.job_kind == FS1_KIND_P600 && fs1_p600_load_fn) {
            if (fs1_p600_load_fn(fs1.buf, bytes)) {
                ok = 1;
                ui_message("P600 SYX LOADED");
            }
        } else if (fs1.job_kind == FS1_KIND_WTAB) {
            uint32_t slot = (TSEL->eng_req % NENGINES == ENGI_DWAVE && (uint32_t)TSEL->p[P_E0] >= DWV_NTF)
                          ? ((uint32_t)TSEL->p[P_E0] - DWV_NTF) % DWV_NU : 0u;
            const char *base = fs1.job_path, *q = fs1.job_path;
            while (*q) { if (*q == '/') base = q + 1; q++; }
            if (dwv_import_surge_wt(slot, fs1.buf, bytes, base) || dwv_set_user_wt(slot, fs1.buf, bytes) || dwv_import_wav(slot, fs1.buf, bytes, base)) {
                if (TSEL->eng_req % NENGINES != ENGI_DWAVE)
                    set_engine(ENGI_DWAVE);
                TSEL->p[P_E0] = (int16_t)(DWV_NTF + slot);
                ok = 1;
                ui_message("WAVETABLE LOADED");
            }
        } else if (fs1.job_kind == FS1_KIND_SMP) {
            uint32_t slot = (TSEL->eng_req % NENGINES == ENGI_GRNSM &&
                             TSEL->p[P_E1] >= 8 && TSEL->p[P_E1] < 8 + (int32_t)UL_USR_SMP_SLOTS)
                          ? ((uint32_t)TSEL->p[P_E1] - 8u) % UL_USR_SMP_SLOTS : 0u;
            const char *base = fs1.job_path, *q = fs1.job_path;
            while (*q) { if (*q == '/') base = q + 1; q++; }
            if (ul_usr_import_wav(slot, fs1.buf, bytes, base)) {
                if (TSEL->eng_req % NENGINES != ENGI_GRNSM) {
                    set_engine(ENGI_GRNSM);
                    TSEL->p[P_E0] = 0; /* SAMPLE mode */
                }
                TSEL->p[P_E1] = (int16_t)(8u + slot);
                ok = 1;
                ui_message("SAMPLE LOADED");
            }
        }
    }
    if (!ok)
        ui_message(rc == FS1_ENOENT ? "FILE NOT FOUND" : "FILE LOAD ERROR");
    fs1.ui_ver++;
    ui.force = 1;
}

static void fs1_auto_name(uint32_t kind, char *out, uint32_t cap)
{
    static const char *const PFX[FS1_KIND_N] = {"PROJ_", "PAT_", "SONG_", "P600_", "WTAB_", "SAMP_"};
    uint32_t n = fs1.count[kind % FS1_KIND_N] + 1u, i = 0;
    const char *p = PFX[kind % FS1_KIND_N];
    if (kind == FS1_KIND_PROJ && proj_name[0]) {
        str_cpy(out, proj_name, cap);
        return;
    }
    while (p[i] && i + 3u < cap) { out[i] = p[i]; i++; }
    if (n > 99u) n = 99u;
    out[i++] = (char)('0' + n / 10u);
    out[i++] = (char)('0' + n % 10u);
    out[i] = 0;
}

static int fs1_ui_avail(void) { return fs1.available != 0; }
static uint32_t fs1_ui_kind(void) { return fs1.kind; }
static uint32_t fs1_ui_count(void) { return fs1.count[fs1.kind % FS1_KIND_N]; }
static uint32_t fs1_ui_cur(void) { return fs1.cursor[fs1.kind % FS1_KIND_N]; }
static const char *fs1_ui_name(uint32_t i)
{
    uint32_t k = fs1.kind % FS1_KIND_N;
    return i < fs1.count[k] ? fs1.names[k][i] : "+ NEW";
}
static void fs1_ui_ensure_scan(void)
{
    uint32_t k = fs1.kind % FS1_KIND_N;
    if (fs1.available && !fs1.scanned[k] && !fs1_busy())
        (void)fs1_start_list(k);
}
static void fs1_ui_set_kind(uint32_t k)
{
    fs1.kind = (uint8_t)(k % FS1_KIND_N);
    fs1.ui_ver++;
    fs1_ui_ensure_scan();
}
static void fs1_ui_move(int32_t d)
{
    uint32_t k = fs1.kind % FS1_KIND_N;
    int32_t mx = (int32_t)fs1.count[k];
    fs1.cursor[k] = (uint8_t)clamp((int32_t)fs1.cursor[k] + d, 0, mx);
    fs1.ui_ver++;
}
static uint32_t fs1_ui_sig(void)
{
    uint32_t k = fs1.kind % FS1_KIND_N;
    return (fs1.ui_ver + 1u) * 2654435761u ^ ((uint32_t)fs1.available << 24) ^ ((uint32_t)fs1.ready << 23) ^
           ((uint32_t)fs1.job << 16) ^ ((uint32_t)k << 12) ^ ((uint32_t)fs1.cursor[k] << 6) ^ fs1.count[k];
}

static int fs1_save_named(uint32_t kind, const char *name)
{
    uint32_t bytes = 0;
    char nm[FS1_NAME_LEN];
    kind %= FS1_KIND_N;
    if (!fs1.available) { ui_message("NO /data FOLDER"); return FS1_ENOFOLDER; }
    if (fs1.job == FS1_JOB_MKDIR) {
        fs1_queue_boot_op(1u, kind, name);
        return 1;
    }
    if (fs1_busy()) { ui_message("DISK BUSY"); return FS1_EBUSY; }
    if (transport_busy()) { ui_message("STOP TO SAVE"); return 1; }
    if (name && name[0])
        str_cpy(nm, name, sizeof nm);
    else
        fs1_auto_name(kind, nm, sizeof nm);
    if (kind == FS1_KIND_PROJ) {
        project_capture(&proj_scratch);
        str_cpy(proj_scratch.name, nm, PROJ_NAME_LEN);
        if (!proj_pack(&proj_wire, &proj_scratch))
            return 2;
        bytes = proj_store_bytes(&proj_wire);
        if (bytes > FS1_BUF_CAP) return 2;
        memcpy(fs1.buf, &proj_wire, bytes);
    } else if (kind == FS1_KIND_PAT) {
        bytes = fs1_pack_pattern(fs1.buf, FS1_BUF_CAP, TSEL);
    } else if (kind == FS1_KIND_SONG) {
        bytes = fs1_pack_song(fs1.buf, FS1_BUF_CAP);
    } else if (kind == FS1_KIND_P600 && fs1_p600_export_fn) {
        bytes = fs1_p600_export_fn(fs1.buf, FS1_BUF_CAP);
    } else if (kind == FS1_KIND_WTAB) {
        uint32_t slot = (TSEL->eng_req % NENGINES == ENGI_DWAVE && (uint32_t)TSEL->p[P_E0] >= DWV_NTF)
                      ? ((uint32_t)TSEL->p[P_E0] - DWV_NTF) % DWV_NU : 0u;
        if (dwv_used & (1u << slot)) {
            bytes = (uint32_t)sizeof(dwv_wt_obj_t);
            if (bytes <= FS1_BUF_CAP)
                memcpy(fs1.buf, &dwv_utab[slot], bytes);
            else
                bytes = 0u;
        }
    } else if (kind == FS1_KIND_SMP) {
        uint32_t slot = (TSEL->eng_req % NENGINES == ENGI_GRNSM &&
                         TSEL->p[P_E1] >= 8 && TSEL->p[P_E1] < 8 + (int32_t)UL_USR_SMP_SLOTS)
                      ? ((uint32_t)TSEL->p[P_E1] - 8u) % UL_USR_SMP_SLOTS : 0u;
        if (!ul_usr_meta[slot].loaded && TSEL->eng_req % NENGINES == ENGI_GRNSM &&
            (TSEL->p[P_E0] == GRM_LIVEIN || TSEL->p[P_E1] == 7)) {
            (void)ul_usr_capture_livein(slot, trk_index(TSEL), nm);
        } else if (!ul_usr_meta[slot].loaded) {
            uint32_t k;
            for (k = 0u; k < UL_USR_SMP_SLOTS; k++)
                if (ul_usr_meta[k].loaded) { slot = k; break; }
        }
        bytes = ul_usr_export_wav(slot, fs1.buf, FS1_BUF_CAP);
    }
    if (!bytes) {
        ui_message(kind == FS1_KIND_P600 ? "P600 NOT LOADED" : "NOTHING TO SAVE");
        return 2;
    }
    return fs1_start_write(kind, nm, fs1.buf, bytes, fs1_on_write_done);
}

static int fs1_ui_load_cur(void)
{
    uint32_t k = fs1.kind % FS1_KIND_N, c = fs1.cursor[k];
    if (!fs1.available) { ui_message("NO /data FOLDER"); return FS1_ENOFOLDER; }
    if (fs1_busy()) { ui_message("DISK BUSY"); return FS1_EBUSY; }
    if (c >= fs1.count[k]) { ui_message("PICK A FILE"); return 1; }
    if (chain_busy()) { ui_message("STOP TO LOAD"); return 1; }
    return fs1_start_read(k, fs1.names[k][c], fs1_on_read_done);
}

static int fs1_ui_delete_cur(void)
{
    uint32_t k = fs1.kind % FS1_KIND_N, c = fs1.cursor[k];
    if (!fs1.available) { ui_message("NO /data FOLDER"); return FS1_ENOFOLDER; }
    if (fs1_busy()) { ui_message("DISK BUSY"); return FS1_EBUSY; }
    if (c >= fs1.count[k]) { ui_message("PICK A FILE"); return 1; }
    return fs1_start_delete(k, fs1.names[k][c], fs1_on_delete_done);
}
#endif
