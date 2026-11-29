/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic (Caravel)
 * Ported to Felucca Unleashed (FX > AFTER + ED_CRV cmd 99).
 *
 * AFTERBURNER: optional post-REV ambience processor (NOT a synth voice).
 *   Post-REV stereo wet -> 2-pole anti-alias filter -> 11.025 kHz 4-line orthogonal FDN
 *   (32-bit Q12 delay samples for clean 10..60 s RT60 decay without int16 limit cycles)
 *   -> linear 44.1 kHz reconstruction -> added back to REV stereo return.
 *   Starts OFF: zero DSP work and bit-identical output when OFF. */
#ifndef UNLEASHED_CARAVEL_AFTERBURNER_H
#define UNLEASHED_CARAVEL_AFTERBURNER_H

#define AFB_N0 419u
#define AFB_N1 577u
#define AFB_N2 733u
#define AFB_N3 929u
#define AFB_N (AFB_N0 + AFB_N1 + AFB_N2 + AFB_N3)
#define AFB_Q 4096

static struct {
    uint8_t on;     /* 0=OFF, 1=ON */
    uint8_t time;   /* 10..60 s RT60 */
    uint8_t amt;    /* 0..127 */
    uint8_t damp;   /* 0..127 */
    uint8_t inited;
} afb_cfg;

static void afb_ensure_defaults(void)
{
    if (!afb_cfg.inited) {
        afb_cfg.on = 0;
        afb_cfg.time = 30;
        afb_cfg.amt = 80;
        afb_cfg.damp = 48;
        afb_cfg.inited = 1;
    }
}

static int32_t afb_line[AFB_N];
static int32_t afb_pre[CTL];

static const uint16_t AFB_GAIN[51][4] = {
    {31919, 31605, 31297, 30915}, {31995, 31709, 31428, 31079},
    {32059, 31796, 31538, 31216}, {32113, 31869, 31631, 31333},
    {32159, 31933, 31711, 31434}, {32199, 31988, 31780, 31521},
    {32235, 32036, 31841, 31597}, {32266, 32079, 31895, 31665},
    {32294, 32116, 31943, 31725}, {32318, 32150, 31985, 31779},
    {32341, 32181, 32024, 31828}, {32361, 32209, 32059, 31872},
    {32379, 32234, 32091, 31912}, {32396, 32257, 32120, 31949},
    {32412, 32278, 32147, 31983}, {32426, 32298, 32172, 32014},
    {32439, 32316, 32194, 32043}, {32451, 32332, 32215, 32069},
    {32462, 32348, 32235, 32094}, {32473, 32362, 32253, 32117},
    {32483, 32375, 32270, 32138}, {32492, 32388, 32286, 32158},
    {32500, 32400, 32301, 32177}, {32508, 32411, 32315, 32195},
    {32516, 32421, 32328, 32212}, {32523, 32431, 32341, 32228},
    {32530, 32441, 32353, 32242}, {32536, 32449, 32364, 32257},
    {32542, 32458, 32374, 32270}, {32548, 32466, 32384, 32283},
    {32554, 32473, 32394, 32295}, {32559, 32480, 32403, 32306},
    {32564, 32487, 32412, 32317}, {32569, 32494, 32420, 32327},
    {32573, 32500, 32428, 32337}, {32577, 32506, 32435, 32347},
    {32582, 32511, 32442, 32356}, {32585, 32517, 32449, 32365},
    {32589, 32522, 32456, 32373}, {32593, 32527, 32462, 32381},
    {32596, 32532, 32468, 32389}, {32600, 32537, 32474, 32396},
    {32603, 32541, 32480, 32403}, {32606, 32545, 32485, 32410},
    {32609, 32549, 32490, 32417}, {32612, 32553, 32496, 32423},
    {32615, 32557, 32500, 32429}, {32617, 32561, 32505, 32435},
    {32620, 32564, 32510, 32441}, {32623, 32568, 32514, 32446},
    {32625, 32571, 32518, 32452},
};

static struct {
    uint16_t w[4], clear_at;
    int32_t lp[4];
    int32_t al1, al2, ar1, ar2;
    int32_t out_m, out_s, next_m, next_s;
    int32_t wet_gain;
    uint8_t phase, active, clearing;
} afb;

static inline int32_t afb_input_step(int32_t delta)
{
    return delta >= 0 ? (delta + 3) / 4 : -((-delta + 3) / 4);
}

static inline int32_t afb_lp_step(int32_t delta, int32_t alpha)
{
    return (delta >> 16) * (alpha * 2)
         + (int32_t)((((uint32_t)delta & 65535u) * (uint32_t)alpha) >> 15);
}

static __attribute__((noinline))
void afb_tick(int32_t left, int32_t right, int32_t rt60, int32_t damp)
{
    const int32_t *b = afb_line;
    const int32_t d0 = b[afb.w[0]];
    const int32_t d1 = b[AFB_N0 + afb.w[1]];
    const int32_t d2 = b[AFB_N0 + AFB_N1 + afb.w[2]];
    const int32_t d3 = b[AFB_N0 + AFB_N1 + AFB_N2 + afb.w[3]];
    const int32_t h[4] = {
        (d0 + d1 + d2 + d3) >> 1,
        (d0 - d1 + d2 - d3) >> 1,
        (d0 + d1 - d2 - d3) >> 1,
        (d0 - d1 - d2 + d3) >> 1
    };
    const uint32_t starts[4] = {0u, AFB_N0, AFB_N0 + AFB_N1, AFB_N0 + AFB_N1 + AFB_N2};
    const uint16_t lens[4] = {AFB_N0, AFB_N1, AFB_N2, AFB_N3};
    const int32_t alpha = 30000 - clamp(damp, 0, 127) * 160;
    const uint16_t *g = AFB_GAIN[clamp(rt60, 10, 60) - 10];
    uint32_t k;

    for (k = 0; k < 4u; k++) {
        int32_t delta = h[k] - afb.lp[k], step = afb_lp_step(delta, alpha);
        int32_t abs_lp, loss, x;
        if (!step && delta)
            step = delta > 0 ? 1 : -1;
        afb.lp[k] += step;
        abs_lp = afb.lp[k] < 0 ? -afb.lp[k] : afb.lp[k];
        loss = ((abs_lp >> 8) * (32768 - (int32_t)g[k])) >> 7;
        if (!loss && abs_lp)
            loss = 1;
        x = afb.lp[k] - (afb.lp[k] < 0 ? -loss : loss);
        x += (k == 0u || k == 2u ? left : right) * AFB_Q;
        afb_line[starts[k] + afb.w[k]] = clamp(x, -32768 * AFB_Q, 32767 * AFB_Q);
        afb.w[k]++;
        if (afb.w[k] == lens[k])
            afb.w[k] = 0;
    }
    afb.next_m = (d0 + d1 + d2 + d3) >> 14;
    afb.next_s = (d0 - d1 + d2 - d3) >> 15;
}

static __attribute__((noinline)) void afb_clear_step(void)
{
    uint32_t i, n = AFB_N - afb.clear_at;
    if (n > 64u)
        n = 64u;
    for (i = 0; i < n; i++)
        afb_line[afb.clear_at + i] = 0;
    afb.clear_at = (uint16_t)(afb.clear_at + n);
    if (afb.clear_at == AFB_N)
        memset(&afb, 0, sizeof afb);
}

static __attribute__((noinline))
void afb_process(int32_t *wet, int32_t *side, const int32_t *pre,
                 uint32_t n, uint8_t rev_has_side)
{
    uint32_t i;
    int32_t target;
    uint8_t enabled;

    afb_ensure_defaults();
    enabled = (uint8_t)(afb_cfg.on && afb_cfg.amt);
    if (afb.clearing) {
        afb_clear_step();
        return;
    }
    if (!enabled && !afb.active)
        return;
    afb.active = 1;
    target = enabled ? clamp((int32_t)afb_cfg.amt, 0, 127) * 24 : 0;

    for (i = 0; i < n; i++) {
        int32_t l = 0, r = 0, delta, mid, s, om, os;
        if (enabled) {
            mid = clamp(wet[i] - pre[i], -131072, 131071);
            s = rev_has_side ? clamp(side[i], -131072, 131071) : 0;
            l = clamp(mid + s, -131072, 131071) >> 2;
            r = clamp(mid - s, -131072, 131071) >> 2;
        }
        afb.al1 += afb_input_step(l - afb.al1);
        afb.al2 += afb_input_step(afb.al1 - afb.al2);
        afb.ar1 += afb_input_step(r - afb.ar1);
        afb.ar2 += afb_input_step(afb.ar1 - afb.ar2);
        afb.phase++;
        if (afb.phase == 4u) {
            afb.phase = 0;
            afb.out_m = afb.next_m;
            afb.out_s = afb.next_s;
            afb_tick(afb.al2, afb.ar2, afb_cfg.time, afb_cfg.damp);
        }
        om = afb.out_m + (((afb.next_m - afb.out_m) * (int32_t)afb.phase) >> 2);
        os = afb.out_s + (((afb.next_s - afb.out_s) * (int32_t)afb.phase) >> 2);
        delta = target - afb.wet_gain;
        if (delta)
            afb.wet_gain += delta > 0 ? (delta >> 6 ? delta >> 6 : 1)
                                      : (delta < -64 ? -((-delta) >> 6) : -1);
        wet[i] += (om * afb.wet_gain) >> 12;
        side[i] += (os * afb.wet_gain) >> 12;
    }
    if (!enabled && afb.wet_gain == 0) {
        afb.clearing = 1;
        afb.clear_at = 0;
    }
}

#endif /* UNLEASHED_CARAVEL_AFTERBURNER_H */
