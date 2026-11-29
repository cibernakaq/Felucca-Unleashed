/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Kerem Kilic (Ellic Studio)
 * Felucca Unleashed panel integration: 4-page deep editor for all 56 native P5 REV4 parameters. */
/* P5 REV4 deep-edit pages (FAM_EDIT, visible only when TSEL->eng_req == ENGI_P5):
 *   P5 OSC (GR_P5OSC): KNOB 1 section (OSC A / OSC B / MIX / WAV A / WAV B / B OPT), KNOB 2..4 values
 *   P5 FLT (GR_P5FLT): KNOB 1 section (MAIN / CHAR / OPT), KNOB 2..4 values
 *   P5 ENV (GR_P5ENV): KNOB 1 section (FLT AD / FLT SR / AMP AD / AMP SR), KNOB 2..4 values
 *   P5 MOD (GR_P5MOD): KNOB 1 section (PM SRC / PM DST / LFO / LFO WV / WHL 1 / WHL 2 / UNISON / PERF)
 * Follows ui_fm6op.c conventions (edit_undo_take, draw_column, accel). */

static const char *const P5U_FLT_N[] = {"SSI", "CURTIS"};
static const char *const P5U_KEY_N[] = {"OFF", "HALF", "FULL"};
static const char *const P5U_PRIO_N[] = {"LOW", "LOW R", "LAST", "LST R"};

typedef struct {
    uint8_t off;                 /* P5S_* byte offset in p5s_patch_t.raw[] */
    const char *label;           /* <= 6 chars for LCD card header */
    uint8_t kind;                /* 0: 0..127 int, 1: OFF/ON, 2: SSI/CURTIS, 3: KEY, 4: PRIO, 5: 1..5, 6: 0..7, 7: bend 1..12, 8: semi */
} p5u_field_t;

enum { P5K_INT, P5K_BOOL, P5K_FLT, P5K_KEY, P5K_PRIO, P5K_UCNT, P5K_UDTN, P5K_BEND, P5K_SEMI };

typedef struct {
    const char *sec;
    p5u_field_t f[3];
} p5u_row_t;

static const p5u_row_t P5U_OSC[] = {
    {"OSC A", {{P5S_FREQ_A, "FRQ A", P5K_SEMI}, {P5S_PW_A, "PW A", P5K_INT},  {P5S_SYNC, "SYNC", P5K_BOOL}}},
    {"OSC B", {{P5S_FREQ_B, "FRQ B", P5K_SEMI}, {P5S_FINE_B, "FINE B", P5K_INT}, {P5S_PW_B, "PW B", P5K_INT}}},
    {"MIX",   {{P5S_LEVEL_A, "OSC A", P5K_INT}, {P5S_LEVEL_B, "OSC B", P5K_INT}, {P5S_NOISE, "NOISE", P5K_INT}}},
    {"WAV A", {{P5S_SAW_A, "SAW A", P5K_BOOL},  {P5S_PULSE_A, "PUL A", P5K_BOOL}, {P5S_GLIDE, "GLIDE", P5K_INT}}},
    {"WAV B", {{P5S_SAW_B, "SAW B", P5K_BOOL},  {P5S_TRI_B, "TRI B", P5K_BOOL},   {P5S_PULSE_B, "PUL B", P5K_BOOL}}},
    {"B OPT", {{P5S_LOW_B, "LOW B", P5K_BOOL},  {P5S_KEY_B, "KEY B", P5K_BOOL},   {P5S_GLIDE, "GLIDE", P5K_INT}}},
};

static const p5u_row_t P5U_FLT[] = {
    {"MAIN", {{P5S_FILTER_REV, "MODEL", P5K_FLT}, {P5S_CUTOFF, "CUTOF", P5K_INT},    {P5S_RESONANCE, "RES", P5K_INT}}},
    {"CHAR", {{P5S_ENV_FILTER, "ENV A", P5K_INT}, {P5S_KEY_FILTER, "KEY", P5K_KEY},  {P5S_VINTAGE, "VINTG", P5K_INT}}},
    {"OPT",  {{P5S_VEL_FILTER, "VEL F", P5K_BOOL}, {P5S_PRESS_FILTER, "AT F", P5K_BOOL}, {P5S_RELEASE_ON, "REL", P5K_BOOL}}},
};

static const p5u_row_t P5U_ENV[] = {
    {"FLT AD", {{P5S_ATTACK_FILTER, "F ATK", P5K_INT}, {P5S_DECAY_FILTER, "F DEC", P5K_INT},   {P5S_ENV_FILTER, "F AMT", P5K_INT}}},
    {"FLT SR", {{P5S_SUSTAIN_FILTER, "F SUS", P5K_INT}, {P5S_RELEASE_FILTER, "F REL", P5K_INT}, {P5S_VEL_FILTER, "VEL F", P5K_BOOL}}},
    {"AMP AD", {{P5S_ATTACK_AMP, "A ATK", P5K_INT},    {P5S_DECAY_AMP, "A DEC", P5K_INT},      {P5S_VEL_AMP, "VEL A", P5K_BOOL}}},
    {"AMP SR", {{P5S_SUSTAIN_AMP, "A SUS", P5K_INT},   {P5S_RELEASE_AMP, "A REL", P5K_INT},    {P5S_RELEASE_ON, "REL", P5K_BOOL}}},
};

static const p5u_row_t P5U_MOD[] = {
    {"PM SRC", {{P5S_POLY_ENV, "PM ENV", P5K_INT},     {P5S_POLY_B, "PM B", P5K_INT},          {P5S_VINTAGE, "VINTG", P5K_INT}}},
    {"PM DST", {{P5S_POLY_FREQ, "P FRQ", P5K_BOOL},    {P5S_POLY_PW, "P PW", P5K_BOOL},        {P5S_POLY_FILTER, "P FLT", P5K_BOOL}}},
    {"LFO",    {{P5S_LFO_RATE, "RATE", P5K_INT},       {P5S_LFO_INITIAL, "INIT", P5K_INT},     {P5S_WHEEL_MIX, "N MIX", P5K_INT}}},
    {"LFO WV", {{P5S_LFO_SAW, "L SAW", P5K_BOOL},      {P5S_LFO_TRI, "L TRI", P5K_BOOL},       {P5S_LFO_PULSE, "L SQR", P5K_BOOL}}},
    {"WHL 1",  {{P5S_WHEEL_FREQ_A, "W FA", P5K_BOOL},  {P5S_WHEEL_FREQ_B, "W FB", P5K_BOOL},   {P5S_WHEEL_FILTER, "W FLT", P5K_BOOL}}},
    {"WHL 2",  {{P5S_WHEEL_PW_A, "W PWA", P5K_BOOL},   {P5S_WHEEL_PW_B, "W PWB", P5K_BOOL},    {P5S_PRESS_LFO, "AT LF", P5K_BOOL}}},
    {"UNISON", {{P5S_UNISON, "UNISN", P5K_BOOL},       {P5S_UNISON_COUNT, "VOICS", P5K_UCNT},  {P5S_UNISON_DETUNE, "DETUN", P5K_UDTN}}},
    {"PERF",   {{P5S_BEND, "BEND", P5K_BEND},          {P5S_RETRIGGER, "PRIO", P5K_PRIO},      {P5S_GLIDE, "GLIDE", P5K_INT}}},
};

static uint8_t p5u_sec[4];       /* per P5 deep-edit page: currently selected sub-section */

static int p5u_page(uint32_t g) { return g >= GR_P5OSC && g <= GR_P5MOD; }
static int p5u_ok(void) { return TSEL->eng_req % NENGINES == ENGI_P5; }

static const p5u_row_t *p5u_rows(uint32_t g, uint32_t *nrow)
{
    switch (g) {
    case GR_P5OSC: *nrow = NELEM(P5U_OSC); return P5U_OSC;
    case GR_P5FLT: *nrow = NELEM(P5U_FLT); return P5U_FLT;
    case GR_P5ENV: *nrow = NELEM(P5U_ENV); return P5U_ENV;
    default:       *nrow = NELEM(P5U_MOD); return P5U_MOD;
    }
}

static int32_t p5u_max(uint32_t kind)
{
    switch (kind) {
    case P5K_BOOL: case P5K_FLT: return 1;
    case P5K_KEY:  return 2;
    case P5K_PRIO: return 3;
    case P5K_UCNT: return 5;
    case P5K_UDTN: return 7;
    case P5K_BEND: return 11;
    case P5K_SEMI: return 48;    /* -12..+36 semitones (raw 0..96 in steps of 2) */
    default:       return 127;
    }
}

static int32_t p5u_min(uint32_t kind) { return kind == P5K_UCNT ? 1 : 0; }

static void p5u_write_byte(uint32_t tr, uint32_t off, uint8_t val)
{
    track_t *t = &trk[tr % NTRK];
    p5s_patch_t *p = p5s_patch_of(t);
    if (off >= P5S_RAW_MAX || p->raw[off] == val)
        return;
    edit_undo_take(t, 0x2000u | off, UNDO_SOUND);
    fm1_irq_off();
    p->raw[off] = val;
    p5s_invalidate(tr);
    if (off == P5S_UNISON || off == P5S_UNISON_DETUNE || off == P5S_RETRIGGER)
        p5s_track_accept(t);
    fm1_irq_on();
    motion_undo_done(t);
}

static void p5u_knob(uint32_t slot, int32_t steps)
{
    uint32_t g = cur_page()->graph, pi = g - GR_P5OSC, nrow, tr = song.sel % NTRK;
    const p5u_row_t *rows = p5u_rows(g, &nrow);
    const p5u_field_t *f;
    p5s_patch_t *p;
    int32_t mn, mx, v;
    if (!p5u_ok() || !steps)
        return;
    if (slot == 0u) {
        p5u_sec[pi] = (uint8_t)clamp((int32_t)p5u_sec[pi] + (steps > 0 ? 1 : -1), 0, (int32_t)nrow - 1);
        return;
    }
    f = &rows[p5u_sec[pi] % nrow].f[(slot - 1u) % 3u];
    p = p5s_patch_of(TSEL);
    mn = p5u_min(f->kind);
    mx = p5u_max(f->kind);
    if (f->kind == P5K_SEMI && (f->off == P5S_FREQ_A || p->raw[P5S_KEY_B])) {
        v = clamp((int32_t)(p->raw[f->off] / 2u) + accel(EN_K1 + slot, steps, mx), mn, mx);
        p5u_write_byte(tr, f->off, (uint8_t)(v * 2));
        return;
    }
    if (f->kind == P5K_SEMI)
        mx = 127;
    v = clamp((int32_t)p->raw[f->off] + accel(EN_K1 + slot, steps, mx > 7 ? mx - mn : 0), mn, mx);
    p5u_write_byte(tr, f->off, (uint8_t)v);
}

static int p5u_card(uint32_t slot, const char **label, char *val, const char **unit, int32_t *ratio, uint32_t *icon)
{
    uint32_t g = cur_page()->graph, pi = g - GR_P5OSC, nrow;
    const p5u_row_t *rows = p5u_rows(g, &nrow);
    uint32_t sec = p5u_sec[pi] % nrow;
    const p5u_field_t *f;
    const p5s_patch_t *p = p5s_patch_of(TSEL);
    int32_t v, mn, mx;
    *unit = "";
    *icon = ICON_NONE;
    if (slot == 0u) {
        *label = "SEC";
        str_cpy(val, rows[sec].sec, 7);
        *ratio = nrow > 1u ? (int32_t)sec * 1000 / (int32_t)(nrow - 1u) : 0;
        fmt_named = 1;
        return 1;
    }
    f = &rows[sec].f[(slot - 1u) % 3u];
    *label = f->label;
    v = (int32_t)p->raw[f->off];
    mn = p5u_min(f->kind);
    mx = p5u_max(f->kind);
    fmt_named = 0;
    switch (f->kind) {
    case P5K_BOOL:
        str_cpy(val, N_ONOFF[v ? 1 : 0], 7);
        *ratio = -1;
        fmt_named = 1;
        return v != 0;
    case P5K_FLT:
        str_cpy(val, P5U_FLT_N[v ? 1 : 0], 7);
        *ratio = -1;
        fmt_named = 1;
        return 1;
    case P5K_KEY:
        str_cpy(val, P5U_KEY_N[clamp(v, 0, 2)], 7);
        *ratio = -1;
        fmt_named = 1;
        return v != 0;
    case P5K_PRIO:
        str_cpy(val, P5U_PRIO_N[clamp(v, 0, 3)], 7);
        *ratio = -1;
        fmt_named = 1;
        return 1;
    case P5K_BEND:
        fmt_int(val, clamp(v, 0, 11) + 1);
        *unit = "st";
        *ratio = clamp(v, 0, 11) * 1000 / 11;
        return 1;
    case P5K_SEMI:
        if (f->off == P5S_FREQ_A || p->raw[P5S_KEY_B]) {
            int32_t st = clamp(v, 0, 96) / 2 - 12;
            fmt_int(val, st);
            if (st > 0) {
                char t[8];
                fmt_int(t, st);
                val[0] = '+';
                str_cpy(val + 1, t, 6);
            }
            *unit = "st";
            *ratio = (st + 12) * 1000 / 48;
            return 1;
        }
        fmt_int(val, clamp(v, 0, 127));
        *ratio = clamp(v, 0, 127) * 1000 / 127;
        return 1;
    default:
        v = clamp(v, mn, mx);
        fmt_int(val, v);
        *ratio = mx > mn ? (v - mn) * 1000 / (mx - mn) : 0;
        return v > 0 || f->kind == P5K_UCNT;
    }
}
