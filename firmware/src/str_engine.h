/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * Strings-37 - the sound: a 1970s divide-down string ensemble. Integers only; runs in the audio interrupt.
 *
 *   masters      twelve phases, one per pitch class; every octave is the master shifted left, so the octaves of a note
 *                are phase-locked, as behind a top-octave divider. Every key sounds: there is no voice count
 *   buses        the keys' sawtooths are summed per octave, at 8' and at 4', and go through the stops' fixed filters:
 *                VIOLA (8'), VIOLIN (4'), TRUMPET (8'), HORN (8')
 *   bass         one note, the lowest key held below the split: CONTRABASS (16') and CELLO (8'), their own volume
 *   envelope     CRESCENDO (attack) and SUSTAIN (release), per key, or one for the whole keyboard (SHARED)
 *   ensemble     one delay line, three taps, each swept by a slow and a fast sine, the taps 120 degrees apart
 *                VINTAGE: six taps, two sets of three against each other, deeper, darker, wide apart
 *   phaser       four all-pass stages; COLOR adds feedback and a wider sweep
 *   then         a room reverb, VOLUME, a soft clip
 *
 * Work per sample goes with the pitch classes and octaves that sound (at most 12 x 10), not with the keys. */
#pragma once

#define CTL 32u                                 /* frames a control block: 0.73 ms */
enum { ST_CBASS, ST_CELLO, ST_VIOLA, ST_VIOLIN, ST_TRUMPET, ST_HORN, ST_MOD, ST_PHASER };   /* bits of eng.stops */

/* what the panel sets (one writer, the main loop; 0..127 unless said) */
static volatile struct {
    uint8_t stops, color, shared, vintage;
    uint8_t vol_bass, cresc, sustain, vol;
    uint8_t rate, tone, depth, speed, reverb;
    uint8_t split;                              /* the bass plays below this note */
    uint8_t wheel;                              /* the mod wheel: vibrato */
    int32_t pitch;                              /* tune and the panel's bend, 1/4096 semitone */
} eng;
static volatile uint8_t gate[128];              /* 1: the key (or the pedal) holds the note */
static volatile uint8_t eng_quiet = 1;          /* no key sounds, not even a release */

static const uint32_t INC_C9[12] = {            /* MIDI 120..131: f * 2^32 / 44100 */
    815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
    1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};

static inline int32_t mulq(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 15); }
static inline int32_t mulr(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b + 16384) >> 15); }   /* rounded: loops that
                                                 * feed themselves do not drift to a small constant */
static inline int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int32_t sine(uint32_t ph)                /* +-32767, ~0.1 % */
{
    int32_t x = (int32_t)ph >> 16, ax = x < 0 ? -x : x, y, ay;
    y = (x * (32768 - ax)) >> 13;
    if (y > 32767) y = 32767;                   /* (its square has to fit) */
    if (y < -32767) y = -32767;
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;
    return clampi(y, -32767, 32767);
}

/* ---- the keys */
#define ENV_ONE (1 << 24)
#define NOCT 12u                                /* octave index: 0 = MIDI -12..-1 (16' of the lowest octave) */
static struct { int32_t lvl; uint8_t att; } ekey[128];
static struct { int32_t lvl; uint8_t att, held; } eall;   /* SHARED: the one envelope */
static uint32_t master[12];
static int32_t wcur[2][12][NOCT], wtgt[2][12][NOCT];   /* [0] 8', [1] 4': the weights, Q12 (one key = 4096) << 8 */
static struct { uint32_t ph, inc; int32_t lvl; uint8_t note, on, att; } bass = {0, 0, 0, 255, 0, 0};

static void env_step(int32_t *lvl, uint8_t *att, uint32_t on, int32_t ka, int32_t kr)
{
    if (on) {
        if (*att) {
            *lvl += (int32_t)(((int64_t)(ENV_ONE + (ENV_ONE >> 2) - *lvl) * ka) >> 24) + 1;
            if (*lvl >= ENV_ONE) { *lvl = ENV_ONE; *att = 0; }
        } else if (*lvl < ENV_ONE) *att = 1;
    } else if (*lvl) {
        *att = 0;
        *lvl -= (int32_t)(((int64_t)*lvl * kr) >> 24) + 256;
        if (*lvl < ENV_ONE >> 13) *lvl = 0;     /* -78 dB */
    }
}

static int32_t key_sum, chord_sm = 4096;         /* the keys' levels added up, one key = 4096; the same, followed */
static uint32_t isqrt(uint32_t v)
{
    uint32_t r = 0, bit = 1u << 30;
    while (bit > v) bit >>= 2;
    for (; bit; bit >>= 2) {
        if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; }
        else r >>= 1;
    }
    return r;
}
static int32_t chord_gain(void)                 /* many keys: the sum down by their fourth root (3 keys -2.4 dB, 10 -5), so two
                                                 * hands stay clear of the clip and a chord still is louder than a note */
{
    int32_t t = key_sum < 4096 ? 4096 : key_sum;
    chord_sm += t > chord_sm ? ((t - chord_sm) >> 5) + 1 : -((chord_sm - t) >> 10);
    return (int32_t)((8u * 21000u) / isqrt(isqrt((uint32_t)chord_sm)));   /* 4th root of 4096 = 8; Q15, one key 0.64 */
}

static void keys_step(void)                     /* once a control block: envelopes -> the weights to reach, the bass note */
{
    int32_t ka = (int32_t)((3000000ull * pitch_q16(-(int32_t)eng.cresc * 3000)) >> 16);     /* tau 4 ms .. 0.85 s */
    int32_t kr = (int32_t)((487000ull * pitch_q16(-(int32_t)eng.sustain * 2600)) >> 16);    /* tau 25 ms .. 2.4 s */
    uint32_t n, pc = 0, o = 0, any = 0, low = 255, sh = eng.shared, split = eng.split;
    for (n = 0; n < 12u; n++)
        for (o = 0; o < NOCT; o++) wtgt[0][n][o] = wtgt[1][n][o] = 0;
    for (n = 0; n < 128u; n++) any |= gate[n];
    key_sum = 0;
    if (sh) {
        if (any && !eall.held) {                /* the first key after all were up: the envelope starts again */
            eall.att = 1;
            for (n = 0; n < 128u; n++) if (!gate[n]) ekey[n].lvl = ekey[n].lvl >> 1;
        }
        eall.held = (uint8_t)any;
        env_step(&eall.lvl, &eall.att, any, ka, kr);
    }
    for (n = 0, o = 1; n < 128u; n++) {         /* o: the 8' octave index */
        uint32_t g = gate[n];
        int32_t a;
        if (g && n < low && n < split) low = n;
        if (g || ekey[n].lvl) {
            if (!sh) {
                env_step(&ekey[n].lvl, &ekey[n].att, g, ka, kr);
                a = ekey[n].lvl >> 12;
            } else {                            /* the keys only switch; let go last, they ring on under the envelope */
                if (g || any) env_step(&ekey[n].lvl, &ekey[n].att, g, 3000000, 2400000);
                else if (!eall.lvl) ekey[n].lvl = 0;
                a = (int32_t)(((int64_t)ekey[n].lvl * (eall.lvl >> 12)) >> 24);
            }
            key_sum += a;
            wtgt[0][pc][o] += a << 8;
            wtgt[1][pc][o + 1u < NOCT ? o + 1u : NOCT - 1u] += a << 8;
        }
        if (++pc == 12u) { pc = 0; o++; }
    }
    if (low != 255u) {                          /* the lowest note wins; its phase runs on, so a change does not click */
        if (!bass.on) bass.att = 1;
        bass.note = (uint8_t)low;
    }
    bass.on = low != 255u;
    env_step(&bass.lvl, &bass.att, bass.on, ka, kr);
    {
        uint32_t q = bass.lvl == 0;
        if (sh && eall.lvl) q = 0;
        for (n = 0; n < 128u && q; n++) if (ekey[n].lvl || gate[n]) q = 0;
        eng_quiet = (uint8_t)q;
    }
}

/* ---- the sawtooth: a ramp, its jump smoothed over the two samples around it (polyBLEP) */
static inline int32_t saw(uint32_t ph, uint32_t inc, uint32_t rinv)   /* rinv: 2^32 / (inc >> 15); Q15 */
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    if (ph < inc) {
        int32_t d = 32768 - (int32_t)(((uint64_t)ph * rinv) >> 32);
        if (d > 0) s += (d * (d >> 1)) >> 14;
    } else if (ph > 0u - inc) {
        int32_t d = 32768 - (int32_t)(((uint64_t)(0u - ph) * rinv) >> 32);
        if (d > 0) s -= (d * (d >> 1)) >> 14;
    }
    return s;
}
static inline uint32_t rinv_of(uint32_t inc) { uint32_t q = inc >> 15; return 0xFFFFFFFFu / (q ? q : 1u); }

static void saws(uint32_t scale, int32_t *b8, int32_t *b4)   /* one control block of both buses; a key: +-4096 */
{
    uint32_t k, o, i;
    for (k = 0; k < 12u; k++) {
        uint32_t inc0 = (uint32_t)(((uint64_t)(INC_C9[k] >> 11) * scale) >> 16), ph0 = master[k];
        for (o = 0; o < NOCT; o++) {
            int32_t w8 = wcur[0][k][o], w4 = wcur[1][k][o], d8 = wtgt[0][k][o] - w8, d4 = wtgt[1][k][o] - w4;
            uint32_t oo = o, inc, ph, rv;
            if (!(w8 | w4 | d8 | d4)) continue;
            while (oo && (inc0 << oo) > 0x2E000000u) oo--;   /* above ~8 kHz: an octave down, as an organ folds back */
            inc = inc0 << oo; ph = ph0 << oo; rv = rinv_of(inc);
            d8 /= (int32_t)CTL; d4 /= (int32_t)CTL;
            for (i = 0; i < CTL; i++) {
                int32_t s;
                ph += inc;
                s = saw(ph, inc, rv) >> 3;
                w8 += d8; w4 += d4;
                b8[i] += (s * (w8 >> 8)) >> 12;
                b4[i] += (s * (w4 >> 8)) >> 12;
            }
            wcur[0][k][o] = wtgt[0][k][o]; wcur[1][k][o] = wtgt[1][k][o];
        }
        master[k] = ph0 + CTL * inc0;
    }
}

/* ---- the stops: what each makes of its bus */
typedef struct { int32_t lo, bd; } svf_t;
static inline int32_t svf(svf_t *f, int32_t x, int32_t k, int32_t q)   /* a 12 dB state-variable filter; the band is in bd */
{
    f->lo += mulq(f->bd, k);
    f->bd += mulq(x - f->lo - mulq(f->bd, q), k);
    return f->lo;
}
static struct {
    int32_t vla_h, vla_l, vln_h, vln_l, g[6], t1, t2;
    svf_t trp, hrn, cel, cb;
} flt;

/* 2^x steps of a first-order all-pass's coefficient: 150 Hz .. 4.8 kHz in 16 steps, Q15 (tan(pi f / fs) - 1) / (.. + 1) */
static const int16_t AP[17] = {-32075, -31910, -31705, -31454, -31143, -30762, -30295, -29724, -29028, -28184, -27165,
                               -25941, -24480, -22749, -20712, -18331, -15565};

/* ---- the ensemble */
#define ELEN 1024u
static int32_t eline[ELEN] __attribute__((section(".pool")));
static struct { uint32_t w, slow, fast, slow2; int32_t d[9], lp, mix, ready, vin, vl, vr; } ens;   /* d: 0..2 the ensemble, 3..8 VINTAGE */
static struct { uint32_t lfo; int32_t z[2][4], fb[2], mix, a, fbk; } phs;

static inline int32_t tap(int32_t dq12)         /* the line dq12 / 4096 samples ago: a cubic through four samples */
{
    uint32_t pos = (ens.w << 12) - (uint32_t)dq12, i = pos >> 12;
    int32_t f = (int32_t)(pos & 4095u) << 3;
    int32_t a = eline[(i - 1u) & (ELEN - 1u)], b = eline[i & (ELEN - 1u)], c = eline[(i + 1u) & (ELEN - 1u)], d = eline[(i + 2u) & (ELEN - 1u)];
    int32_t c1 = (c - a) >> 1, c3 = ((d - a) >> 1) + ((3 * (b - c)) >> 1), c2 = c - b - c1 - c3;
    return b + mulq(c1 + mulq(c2 + mulq(c3, f), f), f);
}

/* ---- the room: four delay lines into each other through a Hadamard matrix, damped */
static const uint16_t RLEN[4] = {1687, 2251, 2903, 3533};
static int32_t rline[4][4096] __attribute__((section(".pool")));
static int32_t rdif[2][1024] __attribute__((section(".pool")));
static struct { uint32_t w; int32_t lp[4], wet; } rev;

static int32_t soft(int32_t x)                  /* straight to -6 dB, then bending towards full scale */
{
    int32_t a = x < 0 ? -x : x;
    if (a <= 16384) return x;
    a = 32768 - (int32_t)(268435456u / (uint32_t)a);   /* (16384^2 / a: continuous in value and slope) */
    return x < 0 ? -a : a;
}

static int32_t out_gain;                        /* Q23 */
static int32_t dc[2];                           /* what stands still at the output (rounding), Q8 */

static void eng_block(int32_t *out, int32_t bend)   /* CTL frames, L R L R, added */
{
    int32_t b8[CTL], b4[CTL], st_tgt[6], tone, mod_on, phs_on, gain, wet, a_to, fb_to, dd[9], da;
    uint32_t i, k, scale, binc, brv, brv2, stops = eng.stops;
    static uint32_t vib;
    for (i = 0; i < CTL; i++) b8[i] = b4[i] = 0;
    vib += 17141000u;                           /* 5.5 Hz */
    scale = pitch_q16(bend + eng.pitch + ((sine(vib) * (int32_t)eng.wheel) >> 11));
    keys_step();
    saws(scale, b8, b4);
    k = bass.note < 128u ? bass.note : 60u;
    binc = (uint32_t)(((uint64_t)(INC_C9[k % 12u] >> (11u - k / 12u)) * scale) >> 16);   /* 16': an octave under the key */
    if (bass.lvl && binc < 0x20000000u) bass.inc = binc;
    brv = rinv_of(bass.inc); brv2 = rinv_of(bass.inc << 1);
    for (k = 0; k < 6u; k++) st_tgt[k] = stops >> k & 1u ? 32767 : 0;
    {
        static const uint16_t LVL[6] = {42000, 30000, 26000, 30000, 30000, 36000};   /* the stops against each other */
        for (k = 0; k < 6u; k++) st_tgt[k] = (st_tgt[k] * (LVL[k] >> 1)) >> 14;
    }
    for (k = 0; k < 2u; k++) st_tgt[k] = (st_tgt[k] * (int32_t)(eng.vol_bass * eng.vol_bass)) / (127 * 127);
    tone = 2200 + (int32_t)eng.tone * (int32_t)eng.tone * 30000 / (127 * 127);   /* ~500 Hz .. ~20 kHz */
    if (tone > 32000) tone = 32000;
    mod_on = stops >> ST_MOD & 1u ? 32767 : 0;
    phs_on = stops >> ST_PHASER & 1u ? 32767 : 0;

    /* the ensemble's taps: 5 ms, +-1.4 ms slow, +-0.1 ms fast at the middle of DEPTH */
    {
        uint32_t sp = pitch_q16(((int32_t)eng.speed - 64) * 1536);    /* x 1/4 .. 4 */
        int32_t dep = (int32_t)eng.depth * 512;                       /* 64: 32768 */
        ens.slow += (uint32_t)((1870000ull * sp) >> 16);              /* 0.6 Hz */
        ens.fast += (uint32_t)((18700000ull * sp) >> 16);             /* 6 Hz */
        ens.slow2 += (uint32_t)((1290000ull * sp) >> 16);             /* 0.41 Hz */
        for (k = 0; k < 9u; k++) {
            uint32_t off = k * 0x55555555u;                           /* (three of them: a whole turn) */
            int32_t t, mid = 220;
            if (k < 3u) t = sine(ens.slow + off) * 8 + ((sine(ens.fast + off) * 9) >> 4);   /* samples x 4096: 64, 4.5 */
            else if (k < 6u) { t = sine(ens.slow + off) * 12 + sine(ens.fast + off); mid = 330; }                /* 96, 8 */
            else { t = sine(0u - ens.slow2 - off) * 10 + sine(0u - ens.fast + off); mid = 520; }                 /* 80, 8 */
            t = (mid << 12) + (int32_t)(((int64_t)t * dep) >> 15);
            if (!ens.ready) ens.d[k] = t;
            dd[k] = (t - ens.d[k]) / (int32_t)CTL;
        }
        ens.ready = 1;
    }
    /* the phaser's sweep: a triangle over 2.5 octaves, over 4 with COLOR */
    {
        uint32_t tri, pos;
        phs.lfo += (uint32_t)((156000ull * pitch_q16((int32_t)eng.rate * 2830)) >> 16);   /* 0.05 .. 8 Hz */
        tri = phs.lfo >> 31 ? ~phs.lfo : phs.lfo;                     /* 0 .. 2^31 */
        tri >>= 15;                                                   /* 0 .. 65535 */
        pos = eng.color ? 4096u + ((tri * 13u) >> 4) : 16384u + (tri >> 1);   /* /4096 = the table's index */
        k = pos >> 12; if (k > 15u) k = 15u;
        a_to = AP[k] + (((AP[k + 1u] - AP[k]) * (int32_t)(pos & 4095u)) >> 12);
        fb_to = eng.color ? 19000 : 0;
        if (!phs.a) phs.a = a_to;
        da = (a_to - phs.a) / (int32_t)CTL;
    }
    wet = (int32_t)eng.reverb * 150;
    gain = (int32_t)((eng.vol * eng.vol * 32767u) / (127u * 127u));
    gain = mulq(mulq(gain, midi_vol_q15()), chord_gain());

    for (i = 0; i < CTL; i++) {
        int32_t up, lowv, x, l, r, s16, s8, q, t[6];
        for (k = 0; k < 6u; k++) flt.g[k] += (st_tgt[k] - flt.g[k]) >> 7;
        /* VIOLA: the 8' saw, thinned below, rounded above */
        q = b8[i];
        flt.vla_h += mulq(q - flt.vla_h, 739);
        flt.vla_l += mulq(q - flt.vla_h - flt.vla_l, 15509);
        up = mulq(flt.vla_l, flt.g[ST_VIOLA]);
        /* VIOLIN: the 4' saw, thinner and brighter */
        q = b4[i];
        flt.vln_h += mulq(q - flt.vln_h, 2035);
        flt.vln_l += mulq(q - flt.vln_h - flt.vln_l, 21512);
        up += mulq(flt.vln_l, flt.g[ST_VIOLIN]);
        /* TRUMPET: the 8' saw through a nasal peak at 1.35 kHz; HORN: through a soft one at 560 Hz */
        svf(&flt.trp, b8[i], 6293, 19000);
        up += mulq(flt.trp.bd + (flt.trp.lo >> 2), flt.g[ST_TRUMPET]);
        up += mulq(svf(&flt.hrn, b8[i], 2614, 24000), flt.g[ST_HORN]);
        /* the bass: one divider chain, 16' and 8' */
        bass.ph += bass.inc;
        s16 = saw(bass.ph, bass.inc, brv) >> 3;
        s8 = saw(bass.ph << 1, bass.inc << 1, brv2) >> 3;
        q = bass.lvl >> 9;
        lowv = mulq(svf(&flt.cb, mulq(s16, q), 1961, 22000), flt.g[ST_CBASS]);
        lowv += mulq(svf(&flt.cel, mulq(s8, q), 5130, 24000), flt.g[ST_CELLO]);
        /* TONE, on both */
        flt.t1 += mulq(up - flt.t1, tone);
        flt.t2 += mulq(lowv - flt.t2, tone);
        x = flt.t1 * 2;
        /* MODULATION: the strings through the three taps; the bass stays in the middle, dry */
        ens.lp += mulq(x - ens.lp, 24885);
        eline[ens.w & (ELEN - 1u)] = ens.lp;
        for (k = 0; k < 9u; k++) ens.d[k] += dd[k];
        ens.vin = clampi(ens.vin + (eng.vintage ? 32 : -32), 0, 32768);   /* from one to the other in 23 ms */
        l = r = 0;
        if (ens.vin < 32768) {
            for (k = 0; k < 3u; k++) t[k] = tap(ens.d[k]);
            l = mulq(t[0], 16400) + mulq(t[1], 11500) + mulq(t[2], 4900);
            r = mulq(t[2], 16400) + mulq(t[1], 11500) + mulq(t[0], 4900);
        }
        if (ens.vin) {
            int32_t vl, vr;
            for (k = 0; k < 6u; k++) t[k] = tap(ens.d[3u + k]);
            vl = mulq(t[0], 15500) + mulq(t[1], 7500) + mulq(t[3], 13000) + mulq(t[4], 5500);
            vr = mulq(t[2], 15500) + mulq(t[1], 7500) + mulq(t[5], 13000) + mulq(t[4], 5500);
            ens.vl += mulq(vl - ens.vl, 19000); ens.vr += mulq(vr - ens.vr, 19000);   /* ~6 kHz, as through old delay chips */
            l += mulq(ens.vl - l, ens.vin); r += mulq(ens.vr - r, ens.vin);
        }
        ens.w++;
        ens.mix += (mod_on - ens.mix) >> 8;
        q = mulq(x, 20000);
        l = q + mulq(l - q, ens.mix) + flt.t2 * 2;
        r = q + mulq(r - q, ens.mix) + flt.t2 * 2;
        /* PHASER */
        phs.mix += (phs_on - phs.mix) >> 8;
        phs.a += da;
        phs.fbk += (fb_to - phs.fbk) >> 8;
        if (phs.mix > 255 || phs_on) {
            int32_t c, io[2]; uint32_t ch;
            io[0] = l; io[1] = r;
            for (ch = 0; ch < 2u; ch++) {
                int32_t v = io[ch] + mulr(phs.fb[ch], phs.fbk);
                for (k = 0; k < 4u; k++) {
                    int32_t y = mulr(v, phs.a) + phs.z[ch][k];
                    phs.z[ch][k] = v - mulr(y, phs.a);
                    v = y;
                }
                phs.fb[ch] = v;
                c = ((io[ch] + v) * 5) >> 3;
                io[ch] += mulq(c - io[ch], phs.mix);
            }
            l = io[0]; r = io[1];
        }
        /* the room */
        rev.wet += (wet - rev.wet) >> 9;
        {
            int32_t in = (l + r) >> 2, v0, v1, a, b, c, d, h;
            uint32_t w = rev.w++;
            h = rdif[0][(w - 347u) & 1023u]; v0 = in - (h >> 1) - (h >> 3); rdif[0][w & 1023u] = v0; v0 = h + (v0 >> 1) + (v0 >> 3);
            h = rdif[1][(w - 829u) & 1023u]; v1 = v0 - (h >> 1) - (h >> 3); rdif[1][w & 1023u] = v1; v1 = h + (v1 >> 1) + (v1 >> 3);
            for (k = 0; k < 4u; k++) rev.lp[k] += mulr(rline[k][(w - RLEN[k]) & 4095u] - rev.lp[k], 13000);
            a = rev.lp[0]; b = rev.lp[1]; c = rev.lp[2]; d = rev.lp[3];
            rline[0][w & 4095u] = v1 + mulr(a + b + c + d, 14300);
            rline[1][w & 4095u] = v1 + mulr(a - b + c - d, 14300);
            rline[2][w & 4095u] = mulr(a + b - c - d, 14300) - v1;
            rline[3][w & 4095u] = mulr(a - b - c + d, 14300) - v1;
            l += mulq(a + c, rev.wet);
            r += mulq(b + d, rev.wet);
        }
        dc[0] += (l * 256 - dc[0]) >> 10; l -= dc[0] >> 8;   /* 7 Hz */
        dc[1] += (r * 256 - dc[1]) >> 10; r -= dc[1] >> 8;
        out_gain += ((gain << 8) - out_gain) >> 8;
        out[2u * i] += soft(mulq(l, out_gain >> 8));
        out[2u * i + 1u] += soft(mulq(r, out_gain >> 8));
    }
}
