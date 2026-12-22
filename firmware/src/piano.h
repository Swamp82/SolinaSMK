/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The piano: an electric piano of the tine kind. Each of eight voices is a sine bent by another at the same pitch (the
 * strike: brighter the harder, dulling as it rings), a tine an octave and a fifth above it... fourteen times up, gone quickly,
 * a thump that dies in the first fifth of a second, and a long ring, shorter up the keys. Let go: the damper. Stereo tremolo
 * as in the suitcase. Integers only; its sound in the audio interrupt.
 *
 *   pads          1-4 RHODES  SUITCASE  DX PIANO  DARK
 *   faders        TONE  BELL  DECAY  TREMOLO
 *   knobs         K2 TREMOLO RATE  K3 VOLUME */
#pragma once
#define NPV 8u
typedef struct { const char *name, *abbr; uint8_t p[NEP], rate; } pkind_t;
static const pkind_t PKIND[4] = {
    {"RHODES", "RHO", {58, 40, 64, 0}, 60},
    {"SUITCASE", "SUI", {62, 46, 64, 84}, 72},
    {"DX PIANO", "DX", {92, 100, 54, 0}, 60},
    {"DARK", "DRK", {26, 18, 76, 34}, 46},
};
static struct pv {
    volatile uint32_t trig, on;                 /* the main loop's: a new strike; the key (or the pedal) holds it */
    volatile uint8_t note, vel;
    uint32_t seen, ph, phb, inc, incb;
    int32_t ring, thump, bell, idx;             /* Q24 */
    int32_t a, ab, ix;                          /* as they run, Q15 */
    uint32_t live;
} pv[NPV];
static uint32_t pno_age[NPV], pno_clock;
static struct { uint32_t lfo; int32_t pl, pr; } pt;
static const char *const PNO_FAD[NEP] = {"TONE", "BELL", "DECAY", "TREMOLO"};

static void pno_on(uint32_t note, uint32_t vel)
{
    uint32_t i, best = 0, b = ~0u;
    for (i = 0; i < NPV; i++) if (pv[i].note == note && (pv[i].on || pv[i].live)) { best = i; b = 0; break; }
    if (b) for (i = 0; i < NPV; i++) if (!pv[i].live && !pv[i].on && pno_age[i] < b) { best = i; b = pno_age[i]; }
    if (b == ~0u) for (i = 0, b = ~0u; i < NPV; i++) if (pno_age[i] < b) { best = i; b = pno_age[i]; }   /* the oldest goes */
    pv[best].note = (uint8_t)note; pv[best].vel = (uint8_t)(vel ? vel : 100u);
    pno_age[best] = ++pno_clock;
    pv[best].on = 1; pv[best].trig++;
}
static void pno_off(uint32_t note) { uint32_t i; for (i = 0; i < NPV; i++) if (pv[i].note == note) pv[i].on = 0; }
static void pno_silent(void) { uint32_t i; for (i = 0; i < NPV; i++) pv[i].on = 0; }
static uint32_t pno_busy(void) { uint32_t i, b = 0; for (i = 0; i < NPV; i++) b |= pv[i].live | pv[i].on; return b; }

static int32_t tau_k(int32_t ms, int32_t s4096)   /* the share a block takes of what is left: ms (x 2^(s / 12)), Q24 */
{
    uint32_t t = (uint32_t)((44u * (uint32_t)ms * (uint64_t)pitch_q16(s4096)) >> 16);
    if (t < CTL) t = CTL;
    return (int32_t)((CTL << 24) / t);
}
static inline int32_t fall(int32_t v, int32_t k) { return v - (int32_t)(((int64_t)v * k) >> 24); }

static void pno_audio(int32_t *out, uint32_t n, int32_t bend)
{
    const uint8_t *p = rig.pno.p;
    uint32_t j, i, any = 0;
    int32_t vol, dl, dr, gl, gr, depth;
    for (i = 0; i < NPV; i++) any |= pv[i].live | (pv[i].trig != pv[i].seen);
    if (!any) return;
    vol = (int32_t)(rig.pno.volume * rig.pno.volume) * 2 / 3;   /* 127: ~10750 */
    for (j = 0; j + CTL <= n; j += CTL) {
        int32_t sum[CTL];
        for (i = 0; i < CTL; i++) sum[i] = 0;
        for (i = 0; i < NPV; i++) {
            struct pv *v = &pv[i];
            int32_t vel, kr, kt, kb, ki, a_to, ab_to, ix_to, da, dab, dix, s;
            uint32_t k, on = v->on;
            if (v->trig != v->seen) {           /* a strike */
                v->seen = v->trig;
                vel = v->vel;
                v->ring = (int32_t)((uint32_t)(vel * vel) * 1040u);   /* 127: 2^24 */
                v->thump = v->ring >> 1;
                v->bell = (int32_t)(((int64_t)v->ring * p[E_BELL]) >> 7);
                v->idx = (40 + vel) * (20 + (int32_t)p[E_TONE]) * 683;   /* both at the top: ~2^24 */
                if (!v->live) { v->ph = 0; v->phb = 0; v->a = v->ab = v->ix = 0; }
                v->live = 1;
            }
            if (!v->live) continue;
            s = (int32_t)v->note * 4096 + bend + l_bend;
            v->inc = note_inc(s);
            v->incb = v->inc < 0x0BA00000u ? v->inc * 14u : 0;   /* (the tine above 15 kHz: none) */
            /* rings: up the keys shorter; DECAY: x 0.25 .. 4 */
            kr = tau_k(3800, -((int32_t)v->note - 48) * 2048 + ((int32_t)p[E_DECAY] - 64) * 1536);
            kt = tau_k(160, 0);
            kb = tau_k(90, -((int32_t)v->note - 60) * 1024);
            ki = tau_k(420, -((int32_t)v->note - 60) * 1024);
            if (!on) { int32_t kd = tau_k(70, 0); kr = kr > kd ? kr : kd; kt = kt > kd ? kt : kd; kb = kb > kd ? kb : kd; }
            v->ring = fall(v->ring, kr); v->thump = fall(v->thump, kt); v->bell = fall(v->bell, kb); v->idx = fall(v->idx, ki);
            a_to = (v->ring + v->thump) >> 10;  /* Q14: room for both */
            ab_to = v->bell >> 10;
            ix_to = v->idx >> 9;                /* up to ~32000: a bend of ~1.5 radians */
            if (!on && a_to < 3 && v->a < 3) { v->live = 0; v->a = 0; continue; }
            da = (a_to - v->a) / (int32_t)CTL; dab = (ab_to - v->ab) / (int32_t)CTL; dix = (ix_to - v->ix) / (int32_t)CTL;
            for (k = 0; k < CTL; k++) {
                int32_t m, c;
                v->ph += v->inc; v->phb += v->incb;
                v->a += da; v->ab += dab; v->ix += dix;
                m = sine(v->ph);
                c = sine(v->ph + (uint32_t)(m * v->ix));
                sum[k] += mulq(c, v->a) + (v->incb ? mulq(sine(v->phb), v->ab) : 0);
            }
            v->a = a_to; v->ab = ab_to; v->ix = ix_to;
        }
        /* the suitcase: a sine moves it from side to side */
        pt.lfo += (uint32_t)((40000ull * 32u * pitch_q16(((int32_t)rig.pno.rate - 64) * 1200)) >> 16) * 7u;   /* 64: ~4.6 Hz */
        depth = (int32_t)p[E_TREM] * 200;
        gl = 32767 - mulq(depth, 16384 + (sine(pt.lfo) >> 1));
        gr = 32767 - mulq(depth, 16384 - (sine(pt.lfo) >> 1));
        if (!pt.pl) { pt.pl = gl; pt.pr = gr; }
        dl = (gl - pt.pl) / (int32_t)CTL; dr = (gr - pt.pr) / (int32_t)CTL;
        for (i = 0; i < CTL; i++) {
            int32_t x = mulq(soft(mulq(sum[i], 42000)), vol), l, r;
            pt.pl += dl; pt.pr += dr;
            l = mulq(x, pt.pl); r = mulq(x, pt.pr);
            out[2u * (j + i)] = pop_mix(out[2u * (j + i)], l);
            out[2u * (j + i) + 1u] = pop_mix(out[2u * (j + i) + 1u], r);
            rsend[j + i] += (l + r) >> 2;
        }
        pt.pl = gl; pt.pr = gr;
    }
}

static void pno_kind(uint32_t i)
{
    uint32_t k;
    for (k = 0; k < NEP; k++) rig.pno.p[k] = PKIND[i].p[k];
    rig.pno.rate = PKIND[i].rate; rig.pno.kind = (uint8_t)i;
    say(PKIND[i].name);
    rig_change();
}
static void pno_pad(uint32_t pad) { if (pad < 4u) pno_kind(pad); }
static void pno_knob(uint32_t k, int32_t e)
{
    if (k == 0) { rig.pno.rate = (uint8_t)clampi(rig.pno.rate + 3 * e, 0, 127); pop_say("TREMOLO RATE", rig.pno.rate); }
    else if (k == 1u) { rig.pno.volume = (uint8_t)clampi(rig.pno.volume + 3 * e, 0, 127); pop_say("PIANO", rig.pno.volume); }
    else return;
    rig_change();
}
static void pno_pads_show(void)
{
    uint32_t k;
    for (k = 0; k < 16u; k++) {
        if (k >= 4u) padled_set(k, 0, 0, 0);
        else if (k == rig.pno.kind) padled_set(k, 150, 70, 10); else padled_set(k, 10, 5, 1);
    }
}
