/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The organ: three TYPES, four VARIATIONS each, as on a stage piano. Every key is the same wave, an octave below the 8'
 * pitch (the 16'), built in the main loop from the type's footages whenever they change: four copies of it, fewer
 * harmonics each, so that high keys do not fold over. Twelve keys at a time, their sound in the audio interrupt.
 *   HAMMOND    nine drawbars of sines, the key's click, PERCUSSION (the 2nd or 3rd harmonic, struck only when no key was
 *              held: legato does not strike it), and the rotary speaker: horn and drum turning, SLOW / FAST, speeding up
 *              and slowing down as they do
 *   VOX        footages 16' 8' 4' and the IV mixture, flute (soft) or reed (bright) tones; vibrato
 *   FARFISA    tabs of thin, buzzing pulses and squares; vibrato
 * Then the amp (amp.h): DRIVE, BASS, TREBLE, before the speaker.
 *
 *   pads          1-3 the TYPE   5-8 its VARIATION   9 SLOW / FAST (HAMMOND) or VIBRATO on / off
 *   faders        the footages: 16' (with 5 1/3')  8'  4' (with 2 2/3')  and above (HIGH, IV, 2')
 *   knobs         K2 TYPE  K3 VARIATION  K4 DRIVE  K5 BASS  K6 TREBLE  K7 ROTARY / VIBRATO depth  K8 VOLUME */
#pragma once
#define NOV 12u
#define OTN 512u                                /* a wave's samples */
enum { OK_HAM, OK_VOX, OK_FAR, NOK };
enum { WV_SINE, WV_TRI, WV_SQR, WV_SAW, WV_THIN };
typedef struct { uint8_t h0, wave, level, group; } otab_t;   /* h0: its pitch in harmonics of the 16'; level 0 .. 8 */
typedef struct {
    const char *name, *abbr;
    otab_t t[9];
    uint8_t perc, click, depth, fast, drive;    /* perc: the harmonic of the 16' it sounds (4: 2nd, 6: 3rd), 0 none */
} ovar_t;
#define HB(a, b, c, d, e, f, g, h, i) {{1, 0, a, 0}, {3, 0, b, 0}, {2, 0, c, 1}, {4, 0, d, 2}, {6, 0, e, 2}, {8, 0, f, 3}, \
                                       {10, 0, g, 3}, {12, 0, h, 3}, {16, 0, i, 3}}
static const ovar_t OVAR[NOK][4] = {
    {{"JAZZ", "JAZ", HB(8, 8, 8, 0, 0, 0, 0, 0, 0), 6, 70, 90, 0, 14},
     {"ROCK", "ROK", HB(8, 8, 8, 8, 0, 0, 0, 0, 0), 0, 60, 110, 0, 84},
     {"FULL", "FUL", HB(8, 8, 8, 8, 8, 8, 8, 8, 8), 0, 40, 110, 1, 40},
     {"BALLAD", "BAL", HB(8, 3, 8, 0, 0, 0, 0, 0, 0), 0, 20, 90, 0, 0}},
    {{"CLASSIC", "CLS", {{2, WV_SAW, 8, 1}, {4, WV_SAW, 6, 2}, {6, WV_TRI, 5, 3}, {8, WV_TRI, 5, 3}, {16, WV_TRI, 4, 3}}, 0, 0, 40, 1, 0},
     {"FLUTE", "FLT", {{1, WV_TRI, 6, 0}, {2, WV_TRI, 8, 1}, {4, WV_TRI, 5, 2}}, 0, 0, 50, 1, 0},
     {"FULL", "FUL", {{1, WV_SAW, 6, 0}, {2, WV_SAW, 8, 1}, {4, WV_SAW, 7, 2}, {6, WV_TRI, 6, 3}, {8, WV_TRI, 6, 3}, {16, WV_TRI, 5, 3}}, 0, 0, 40, 0, 10},
     {"GARAGE", "GAR", {{2, WV_SQR, 8, 1}, {4, WV_SAW, 6, 2}}, 0, 0, 60, 1, 70}},
    {{"COMPACT", "CMP", {{2, WV_THIN, 8, 1}, {4, WV_SQR, 5, 2}}, 0, 0, 60, 1, 0},
     {"FLUTE", "FLT", {{1, WV_TRI, 4, 0}, {2, WV_SQR, 7, 1}, {4, WV_TRI, 5, 2}}, 0, 0, 50, 1, 0},
     {"TRUMPET", "TRP", {{2, WV_SAW, 8, 1}, {1, WV_SAW, 5, 0}}, 0, 0, 40, 0, 30},
     {"ALL TABS", "ALL", {{1, WV_SQR, 6, 0}, {2, WV_THIN, 8, 1}, {2, WV_SAW, 6, 1}, {4, WV_THIN, 6, 2}, {8, WV_SQR, 5, 3}}, 0, 0, 70, 1, 0}},
};
static const char *const OK_NAME[NOK] = {"HAMMOND", "VOX", "FARFISA"};
static const char *const OK_ABBR[NOK] = {"HAM", "VOX", "FAR"};
static const char *const O_HIGH[NOK] = {"HIGH", "IV", "2'"};
static const uint8_t O_WAVE[NOK] = {WV_SINE, WV_SAW, WV_THIN};   /* a footage the variation leaves out, its fader up: this */
static const uint16_t O_LEV[9] = {0, 2896, 4096, 5793, 8192, 11585, 16384, 23170, 32767};   /* a drawbar's step: 3 dB */

static int16_t owave[2][4][OTN];                /* two sets: the audio reads one while the other is built */
static volatile uint32_t ocur, odirty = 1;
static uint32_t ob_t;
static struct ov {
    volatile uint32_t trig, on;
    volatile uint8_t note;
    uint32_t seen, ph, inc, seed;
    int32_t env, click;
    uint32_t live, was;
} ov[NOV];
static uint32_t org_age[NOV], org_clock, org_strike, org_struck;
static struct {
    int32_t perc;                               /* Q24 */
    uint32_t vph, hph, dph, hsp, dsp, w;        /* vibrato; horn, drum: their turn and speed */
    int32_t lo, nl, hb[64], dc, t1, t2;
    amp_t amp;
} os;

static const char *org_fad(uint32_t k)
{
    static const char *const F[3] = {"16'", "8'", "4'"};
    return k < 3u ? F[k] : O_HIGH[rig.org.kind % NOK];
}
static void org_change(void) { odirty = 1; rig_change(); }

static int32_t wave_h(uint32_t w, uint32_t m)   /* the m-th harmonic of a tone, Q15 */
{
    if (w == WV_SINE) return m == 1u ? 32767 : 0;
    if (w == WV_TRI) return m & 1u ? 32767 / (int32_t)(m * m) : 0;
    if (w == WV_SQR) return m & 1u ? 32767 / (int32_t)m : 0;
    if (w == WV_SAW) return 32767 / (int32_t)m;
    {   /* THIN: a pulse an eighth wide */
        int32_t s = sine(m * 0x10000000u);      /* sin(pi m / 8) */
        if (s < 0) s = -s;
        return (int32_t)((s * 2) / (int32_t)m) * 32767 / 25080;
    }
}
static void org_build(void)                     /* the main loop's: the wave, when it changed */
{
    static int32_t amp[65];
    const ovar_t *V = &OVAR[rig.org.kind % NOK][rig.org.var & 3u];
    uint32_t h, i, t, g, b = ocur ^ 1u, used[4] = {0, 0, 0, 0}, peak = 0, sc = 32768u;
    if (!odirty || fm1_ms - ob_t < 30u) return;
    odirty = 0; ob_t = fm1_ms;
    for (h = 0; h <= 64u; h++) amp[h] = 0;
    for (i = 0; i < 9u; i++) if (V->t[i].h0 && V->t[i].level) used[V->t[i].group & 3u] = 1;
    for (i = 0; i < 9u + 4u; i++) {
        uint32_t h0, w, lev;
        int32_t a;
        if (i < 9u) {
            if (!V->t[i].h0 || !V->t[i].level) continue;
            h0 = V->t[i].h0; w = V->t[i].wave; g = V->t[i].group & 3u; lev = O_LEV[V->t[i].level];
            a = (int32_t)(lev * rig.org.p[g] / 100u);
        } else {                                /* a footage left out, its fader up */
            static const uint8_t H[4] = {1, 2, 4, 8};
            g = i - 9u;
            if (used[g] || !rig.org.p[g]) continue;
            h0 = H[g]; w = O_WAVE[rig.org.kind % NOK];
            a = (int32_t)(O_LEV[clampi((int32_t)rig.org.p[g] * 8 / 127, 0, 8)]);
        }
        for (h = h0; h <= 64u; h += h0) amp[h] += mulq(a, wave_h(w, h / h0));
    }
    for (t = 0; t < 4u; t++) {
        uint32_t top = 64u >> t;
        for (i = 0; i < OTN; i++) {
            int32_t s = 0;
            for (h = 1; h <= top; h++) if (amp[h]) s += mulq(amp[h], sine(h * i * (0x100000000ull / OTN)));
            if (!t) { uint32_t a = (uint32_t)(s < 0 ? -s : s); if (a > peak) peak = a; }
            else owave[b][t][i] = (int16_t)clampi((int32_t)(((int64_t)s * (int32_t)sc) >> 15), -32767, 32767);
            if (!t) owave[b][0][i] = 0;         /* (the scale is known at the end of this pass) */
        }
        if (!t) {
            sc = (uint32_t)((28000u * 32768u) / (peak > 2u * 32767u ? peak : 2u * 32767u));   /* one drawbar: half; many: as loud */
            for (i = 0; i < OTN; i++) {
                int32_t s = 0;
                for (h = 1; h <= 64u; h++) if (amp[h]) s += mulq(amp[h], sine(h * i * (0x100000000ull / OTN)));
                owave[b][0][i] = (int16_t)clampi((int32_t)(((int64_t)s * (int32_t)sc) >> 15), -32767, 32767);
            }
        }
    }
    ocur = b;
}

static void org_on(uint32_t note)
{
    uint32_t i, best = 0, b = ~0u, held = 0;
    for (i = 0; i < NOV; i++) held |= ov[i].on;
    if (!held) org_strike++;                    /* the percussion: only from no key held */
    for (i = 0; i < NOV; i++) if (ov[i].note == note && (ov[i].on || ov[i].live)) { best = i; b = 0; break; }
    if (b) for (i = 0; i < NOV; i++) if (!ov[i].live && !ov[i].on && org_age[i] < b) { best = i; b = org_age[i]; }
    if (b == ~0u) for (i = 0, b = ~0u; i < NOV; i++) if (org_age[i] < b) { best = i; b = org_age[i]; }
    ov[best].note = (uint8_t)note;
    org_age[best] = ++org_clock;
    ov[best].on = 1; ov[best].trig++;
}
static void org_off(uint32_t note) { uint32_t i; for (i = 0; i < NOV; i++) if (ov[i].note == note) ov[i].on = 0; }
static void org_silent(void) { uint32_t i; for (i = 0; i < NOV; i++) ov[i].on = 0; }
static uint32_t org_busy(void) { uint32_t i, b = 0; for (i = 0; i < NOV; i++) b |= ov[i].live | ov[i].on; return b; }

static void org_audio(int32_t *out, uint32_t n, int32_t bend)
{
    const uint32_t kind = rig.org.kind % NOK;
    const ovar_t *V = &OVAR[kind][rig.org.var & 3u];
    const int16_t (*W)[OTN] = owave[ocur];
    static const uint32_t TOP[3] = {28913156u, 57826312u, 115652625u};   /* the 16' below these: 64, 32, 16 harmonics */
    uint32_t j, i, any = 0, rot = kind == OK_HAM && rig.org.depth, vib = kind != OK_HAM && rig.org.fast && rig.org.depth;
    int32_t vol, vq = 0, pk, pa;
    amp_set_t G;
    for (i = 0; i < NOV; i++) any |= ov[i].live | (ov[i].trig != ov[i].seen);
    if (!any && os.nl == 0) return;
    vol = (int32_t)(rig.org.volume * rig.org.volume) * 2 / 3;
    amp_prep(&G, rig.org.drive, rig.org.bass, rig.org.treble);
    pk = tau_k(V->perc == 6u ? 260 : 340, 0);
    pa = V->perc ? 9000 : 0;
    for (j = 0; j + CTL <= n; j += CTL) {
        int32_t sum[CTL];
        uint32_t live = 0;
        for (i = 0; i < CTL; i++) sum[i] = 0;
        if (org_struck != org_strike) { org_struck = org_strike; os.perc = 1 << 24; }
        os.perc = fall(os.perc, pk);
        if (vib) {                              /* ~6.3 Hz, up to a quarter tone */
            os.vph += 19635000u;
            vq = (sine(os.vph) * (int32_t)rig.org.depth) >> 12;   /* Q15 of the pitch: up to ~1000 */
        }
        for (i = 0; i < NOV; i++) {
            struct ov *v = &ov[i];
            uint32_t k, inc, t, on = v->on;
            int32_t to, de, p = mulq(os.perc >> 9, pa), c;
            const int16_t *T;
            if (v->trig != v->seen) {
                v->seen = v->trig;
                if (!v->live) { v->ph = 0; v->env = 0; v->seed = 991u + i * 57u; }
                v->click = (int32_t)V->click * 180;
                v->live = 1;
            }
            if (!v->live) continue;
            live = 1;
            v->inc = note_inc((int32_t)v->note * 4096 - 12 * 4096 + bend + l_bend);
            inc = v->inc + (uint32_t)(((int64_t)v->inc * vq) >> 15);
            for (t = 0; t < 3u && inc >= TOP[t]; t++) {}
            T = W[t];
            to = on ? 32767 : 0;
            de = on ? 12000 : (kind == OK_HAM ? 2600 : 1500);   /* a step a block: ~2 ms on, 9 or 16 ms off */
            if (!on && v->env == 0) { v->live = 0; continue; }
            if (!on && v->was && kind == OK_HAM) v->click = (int32_t)V->click * 60;   /* (it clicks letting go too) */
            v->was = on;
            de = to > v->env ? clampi(to - v->env, 0, de) : -clampi(v->env - to, 0, de);
            de /= (int32_t)CTL;
            c = v->click;
            for (k = 0; k < CTL; k++) {
                uint32_t x = v->ph >> 23, f = (v->ph >> 7) & 0xFFFFu;
                int32_t a = T[x], b = T[(x + 1u) & (OTN - 1u)], s;
                v->ph += inc;
                v->env += de;
                s = a + (int32_t)(((b - a) * (int32_t)f) >> 16);
                if (p) s += mulq(sine(v->ph * V->perc), p);
                s = mulq(s, v->env);
                if (c) { s += mulq(lnoise(&v->seed), c); c -= (c >> 5) + 1; if (c < 0) c = 0; }
                sum[k] += s;
            }
            v->click = c;
            if (!on && v->env < 64) v->env = 0;
        }
        os.nl = live ? 200 : os.nl > 0 ? os.nl - 1 : 0;   /* (the speaker's delay empties after) */
        {   /* the rotary speaker: its horn and drum to their speeds (the horn ~0.7 s, the drum ~3 s) */
            uint32_t hs = rig.org.fast ? 662300u : 80840u, ds = rig.org.fast ? 574600u : 65250u;
            os.hsp += (uint32_t)(((int32_t)(hs - os.hsp)) >> 10);
            os.dsp += (uint32_t)(((int32_t)(ds - os.dsp)) >> 12);
        }
        for (i = 0; i < CTL; i++) {
            int32_t x = (sum[i] * 5) >> 3, l, r;
            os.dc += (x * 64 - os.dc) >> 11; x -= os.dc >> 6;
            if (kind != OK_HAM) { os.t1 += mulq(x - os.t1, 18850); os.t2 += mulq(os.t1 - os.t2, 18850); x = os.t2; }   /* (their top: ~6 kHz) */
            x = amp_run(&os.amp, &G, x);
            if (rot) {
                int32_t d = (int32_t)rig.org.depth, hi, hs, hc, ds, dc, dl, dr, hl, hr, al, ar;
                uint32_t q;
                os.lo += mulq(x - os.lo, 3500);     /* ~800 Hz: the drum below, the horn above */
                hi = x - os.lo;
                os.hb[os.w & 63u] = hi;
                os.hph += os.hsp; os.dph += os.dsp;
                hs = sine(os.hph); hc = sine(os.hph + 0x40000000u);
                ds = sine(os.dph); dc = sine(os.dph + 0x40000000u);
                dl = 24 * 256 + ((hs * d) >> 10);   /* the horn's way to the left and the right microphone, 1/256 sample */
                dr = 24 * 256 + ((hc * d) >> 10);
                q = os.w - (uint32_t)(dl >> 8);
                hl = os.hb[q & 63u] + (((os.hb[(q - 1u) & 63u] - os.hb[q & 63u]) * (dl & 255)) >> 8);
                q = os.w - (uint32_t)(dr >> 8);
                hr = os.hb[q & 63u] + (((os.hb[(q - 1u) & 63u] - os.hb[q & 63u]) * (dr & 255)) >> 8);
                os.w++;
                al = d * 170; ar = d * 90;          /* how much the horn and the drum come and go */
                l = mulq(hl, 32767 - mulq(al, 16384 + (hs >> 1))) + mulq(os.lo, 32767 - mulq(ar, 16384 + (ds >> 1)));
                r = mulq(hr, 32767 - mulq(al, 16384 + (hc >> 1))) + mulq(os.lo, 32767 - mulq(ar, 16384 + (dc >> 1)));
            } else l = r = x;
            l = mulq(l, vol); r = mulq(r, vol);
            out[2u * (j + i)] = pop_mix(out[2u * (j + i)], l);
            out[2u * (j + i) + 1u] = pop_mix(out[2u * (j + i) + 1u], r);
            rsend[j + i] += (l + r) >> 2;
        }
    }
}

static void org_var(uint32_t v)
{
    static char t[32];
    const ovar_t *V = &OVAR[rig.org.kind % NOK][v & 3u];
    uint32_t g, i, used[4] = {0, 0, 0, 0};
    for (i = 0; i < 9u; i++) if (V->t[i].h0 && V->t[i].level) used[V->t[i].group & 3u] = 1;
    for (g = 0; g < 4u; g++) rig.org.p[g] = used[g] ? 100u : 0;
    rig.org.var = (uint8_t)(v & 3u); rig.org.depth = V->depth; rig.org.fast = V->fast; rig.org.drive = V->drive;
    rig.org.vars[rig.org.kind % NOK] = rig.org.var;
    put(put(put(t, OK_NAME[rig.org.kind % NOK]), " "), V->name);
    say(t);
    org_change();
}
static void org_kind(uint32_t i) { rig.org.kind = (uint8_t)(i % NOK); org_var(rig.org.vars[rig.org.kind]); }
static void org_pad(uint32_t pad)
{
    if (pad < NOK) org_kind(pad);
    else if (pad >= 4u && pad < 8u) org_var(pad - 4u);
    else if (pad == 8u) {
        rig.org.fast ^= 1u;
        say(rig.org.kind == OK_HAM ? (rig.org.fast ? "ROTARY FAST" : "ROTARY SLOW") : (rig.org.fast ? "VIBRATO ON" : "VIBRATO OFF"));
        rig_change();
    }
}
static void org_knob(uint32_t k, int32_t e)
{
    static int32_t acc[2];
    int32_t d;
    if (k < 2u) {
        if (!(d = knob_step(&acc[k], e))) return;
        if (k == 0) { d += (int32_t)rig.org.kind; if (d >= 0 && d < (int32_t)NOK) org_kind((uint32_t)d); }
        else { d += (int32_t)rig.org.var; if (d >= 0 && d < 4) org_var((uint32_t)d); }
        return;
    }
    if (k == 2u) { rig.org.drive = (uint8_t)clampi(rig.org.drive + 3 * e, 0, 127); pop_say("DRIVE", rig.org.drive); }
    else if (k == 3u) { rig.org.bass = (uint8_t)clampi(rig.org.bass + 3 * e, 0, 127); pop_say("BASS", rig.org.bass); }
    else if (k == 4u) { rig.org.treble = (uint8_t)clampi(rig.org.treble + 3 * e, 0, 127); pop_say("TREBLE", rig.org.treble); }
    else if (k == 5u) { rig.org.depth = (uint8_t)clampi(rig.org.depth + 3 * e, 0, 127); pop_say(rig.org.kind == OK_HAM ? "ROTARY" : "VIBRATO", rig.org.depth); }
    else { rig.org.volume = (uint8_t)clampi(rig.org.volume + 3 * e, 0, 127); pop_say("ORGAN", rig.org.volume); }
    rig_change();
}
static void org_pads_show(void)
{
    uint32_t k;
    for (k = 0; k < 16u; k++) {
        if (k < NOK) { if (k == rig.org.kind) padled_set(k, 110, 0, 140); else padled_set(k, 8, 0, 10); }
        else if (k >= 4u && k < 8u) { if (k - 4u == rig.org.var) padled_set(k, 150, 130, 90); else padled_set(k, 12, 10, 7); }
        else if (k == 8u) { if (rig.org.fast) padled_set(k, 200, 60, 0); else padled_set(k, 20, 6, 0); }
        else padled_set(k, 0, 0, 0);
    }
}
