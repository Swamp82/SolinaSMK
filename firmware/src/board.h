/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The soundboard: sixteen sounds on the pads, as on a sampler of the SP-404 kind, but made, not recorded: oscillators that
 * fall or rise in pitch, noise through a filter that sweeps, claps in bursts, a siren, a horn, a stab, a record's crackle.
 * The keys play the last pad's sound, C4 as it is. Over all: a DJ filter and a lo-fi.
 *
 *   pads          the sixteen (VINYL: on until pressed again)
 *   faders        PITCH (+-12)  DECAY  FILTER (low-pass down, high-pass up, none in the middle)  LO-FI
 *   knobs         K3 VOLUME */
#pragma once
enum { O_NONE, O_SINE, O_SQUARE, O_SAW };
enum { FT_OFF, FT_LP, FT_BP, FT_HP };
typedef struct {
    const char *name, *abbr;
    uint8_t wave, nosc; int16_t det[4];         /* oscillators: how many, each one's offset in 1/256 semitone */
    int8_t p0, p1; uint16_t ptau;               /* pitch (MIDI) from p0 towards p1, ms */
    uint8_t tone, noise, ftype, q;              /* levels 0..127; the filter */
    int8_t f0, f1; uint16_t ftau;               /* its cutoff: semitones above 40 Hz, from f0 towards f1, ms */
    uint16_t att, dec;                          /* ms: rise, fall (0: held until let go) */
    uint8_t claps, lrate, ldep, crackle, lvl;   /* bursts; a wobble of the pitch: 1/10 Hz, semitones; level */
} hit_t;
static const hit_t HIT[16] = {
    /* name       abbr   wave      n  detune            p0  p1  ptau  ton noi filter q    f0  f1 ftau  att  dec cl lr  ld cr lvl */
    {"KICK", "KCK",       O_SINE,   1, {0},             52, 31, 30,   127, 6, FT_LP, 10,  90, 60, 20,  0,   330, 0, 0, 0, 0, 127},
    {"SNARE", "SNR",      O_SINE,   2, {0, 2048},       55, 53, 40,   70, 110, FT_BP, 20, 72, 68, 80,  0,   170, 0, 0, 0, 0, 104},
    {"CLAP", "CLP",       O_NONE,   0, {0},             0, 0, 1,      0, 127, FT_BP, 70,  66, 66, 1,   0,   180, 3, 0, 0, 0, 120},
    {"HAT", "HAT",        O_NONE,   0, {0},             0, 0, 1,      0, 110, FT_HP, 30,  92, 92, 1,   0,   45, 0, 0, 0, 0, 92},
    {"OPEN HAT", "OHT",   O_NONE,   0, {0},             0, 0, 1,      0, 110, FT_HP, 30,  90, 92, 200, 0,   380, 0, 0, 0, 0, 84},
    {"TOM", "TOM",        O_SINE,   1, {0},             50, 43, 120,  127, 10, FT_LP, 10, 80, 60, 50,  0,   360, 0, 0, 0, 0, 120},
    {"RIM", "RIM",        O_SQUARE, 1, {0},             93, 92, 10,   110, 40, FT_BP, 60, 82, 80, 10,  0,   28, 0, 0, 0, 0, 104},
    {"COWBELL", "COW",    O_SQUARE, 2, {0, 1792},       73, 73, 1,    127, 0, FT_BP, 70,  78, 74, 120, 0,   220, 0, 0, 0, 0, 84},
    {"808 BOOM", "808",   O_SINE,   1, {0},             38, 28, 60,   127, 0, FT_LP, 0,   70, 50, 400, 0,   1000, 0, 0, 0, 0, 127},
    {"ZAP", "ZAP",        O_SINE,   1, {0},             108, 40, 70,  127, 0, FT_OFF, 0,  0, 0, 1,     0,   260, 0, 0, 0, 0, 100},
    {"RISER", "RIS",      O_SAW,    2, {0, 20},         48, 84, 1400, 50, 100, FT_BP, 80, 50, 96, 1200, 1800, 500, 0, 0, 0, 0, 92},
    {"SIREN", "SIR",      O_SQUARE, 1, {0},             79, 82, 600,  100, 0, FT_LP, 40,  90, 90, 1,   10,  2600, 0, 30, 7, 0, 84},
    {"HORN", "HRN",       O_SAW,    3, {0, 34, -30},    66, 63, 60,   127, 6, FT_LP, 30,  86, 74, 500, 12,  900, 0, 0, 0, 0, 96},
    {"STAB", "STB",       O_SAW,    4, {0, 768, 1792, 2560}, 60, 60, 1, 127, 0, FT_LP, 50, 92, 62, 160, 1, 420, 0, 0, 0, 0, 92},
    {"WHOOSH", "WSH",     O_NONE,   0, {0},             0, 0, 1,      0, 127, FT_BP, 90,  92, 30, 900, 250, 900, 0, 0, 0, 0, 104},
    {"VINYL", "VNL",      O_NONE,   0, {0},             0, 0, 1,      0, 16, FT_LP, 0,    88, 88, 1,   150, 0, 0, 0, 0, 1, 104},
};
#define NBV 8u
static struct bv {
    volatile uint32_t trig, on;                 /* the main loop's: a new hit; held (a key, or VINYL) */
    volatile uint8_t hit, vel; volatile int8_t shift;
    uint32_t seen, live, stage, t, seed, ph[4];
    int32_t pe, fe, amp, a;                     /* the pitch's and the filter's way (Q15, 1 -> 0); the loudness (Q24), as it runs (Q15) */
    svf_t f;
} bv[NBV];
static uint32_t brd_age[NBV], brd_clock, brd_vinyl;
static struct { svf_t f; int32_t hold, cnt; uint32_t rest; } bb;
static const char *const BRD_FAD[NBP] = {"PITCH", "DECAY", "FILTER", "LO-FI"};

static uint32_t brd_start(uint32_t h, uint32_t vel, int32_t shift, uint32_t held)
{
    uint32_t i, best = 0, b = ~0u;
    for (i = 0; i < NBV; i++) if (bv[i].hit == h && bv[i].shift == shift && (bv[i].live || bv[i].on)) { best = i; b = 0; break; }   /* (again: it starts over) */
    if (b) for (i = 0; i < NBV; i++) if (!bv[i].live && !bv[i].on && brd_age[i] < b) { best = i; b = brd_age[i]; }
    if (b == ~0u) for (i = 0, b = ~0u; i < NBV; i++) if (brd_age[i] < b) { best = i; b = brd_age[i]; }
    bv[best].hit = (uint8_t)h; bv[best].vel = (uint8_t)(vel ? vel : 100u); bv[best].shift = (int8_t)shift;
    brd_age[best] = ++brd_clock;
    bv[best].on = held; bv[best].trig++;
    return best;
}
static uint8_t brd_key_v[128];                   /* a key's voice + 1 */
static void brd_key_on(uint32_t note, uint32_t vel) { brd_key_v[note] = (uint8_t)(brd_start(rig.brd.last, vel, (int32_t)note - 60, 1) + 1u); }
static void brd_key_off(uint32_t note) { if (brd_key_v[note]) { bv[brd_key_v[note] - 1u].on = 0; brd_key_v[note] = 0; } }
static void brd_silent(void)
{
    uint32_t i;
    for (i = 0; i < 128u; i++) brd_key_off(i);
    for (i = 0; i < NBV; i++) bv[i].on = 0;
    brd_vinyl = 0;
}
static uint32_t brd_busy(void) { uint32_t i, b = 0; for (i = 0; i < NBV; i++) b |= bv[i].live | bv[i].on; return b; }
static void brd_pad(uint32_t pad, uint32_t vel)
{
    uint32_t i;
    rig.brd.last = (uint8_t)pad; rig_change();
    if (HIT[pad].crackle) {                     /* VINYL: on, off */
        if (brd_vinyl) { brd_vinyl = 0; for (i = 0; i < NBV; i++) if (bv[i].hit == pad) bv[i].on = 0; say("VINYL OFF"); return; }
        brd_vinyl = 1; brd_start(pad, vel, 0, 1); say("VINYL ON"); return;
    }
    brd_start(pad, vel, 0, 0);
    say(HIT[pad].name);
}
static void brd_knob(uint32_t k, int32_t e)
{
    if (k != 1u) return;
    rig.brd.volume = (uint8_t)clampi(rig.brd.volume + 3 * e, 0, 127); pop_say("SOUNDBOARD", rig.brd.volume); rig_change();
}
static void brd_pads_show(void)
{
    uint32_t k, i, lit;
    for (k = 0; k < 16u; k++) {
        for (i = 0, lit = 0; i < NBV; i++) if (bv[i].live && bv[i].hit == k && bv[i].t < 4410u) lit = 1;
        if (HIT[k].crackle && brd_vinyl) lit = 1;
        if (k < 8u) padled_set(k, lit ? 200 : k == rig.brd.last ? 40 : 12, lit ? 90 : k == rig.brd.last ? 18 : 5, 0);
        else padled_set(k, 0, lit ? 70 : k == rig.brd.last ? 14 : 4, lit ? 200 : k == rig.brd.last ? 40 : 12);
    }
}

static void brd_audio(int32_t *out, uint32_t n, int32_t bend)
{
    const uint8_t *p = rig.brd.p;
    uint32_t j, i, any = 0;
    int32_t vol, dj = (int32_t)p[B_FILTER] - 64, crush = p[B_LOFI];
    for (i = 0; i < NBV; i++) any |= bv[i].live | (bv[i].trig != bv[i].seen);
    bb.rest = any ? 0 : bb.rest + 1u;
    if (bb.rest > 200u) return;                 /* (a second after the last: the filter has nothing left) */
    vol = (int32_t)(rig.brd.volume * rig.brd.volume) * 2;   /* 127: 32258 */
    for (j = 0; j + CTL <= n; j += CTL) {
        int32_t sum[CTL], kf = 0;
        for (i = 0; i < CTL; i++) sum[i] = 0;
        for (i = 0; i < NBV; i++) {
            struct bv *v = &bv[i];
            const hit_t *h;
            uint32_t inc[4], rv[4], k, o;
            int32_t pit, cut, fk, fq, a_to, da, gain;
            h = &HIT[v->hit & 15u];
            if (v->trig != v->seen) {
                v->seen = v->trig; v->live = 1; v->t = 0; v->pe = v->fe = 32767; v->stage = 0;
                v->amp = h->att ? 0 : ENV_ONE; v->a = 0;
                v->f.lo = v->f.bd = 0; v->ph[0] = v->ph[1] = v->ph[2] = v->ph[3] = 0; v->seed = 12345u + i * 977u;
            }
            if (!v->live) continue;
            /* pitch and filter: on their way */
            v->pe = fall(v->pe, tau_k(h->ptau, 0)); v->fe = fall(v->fe, tau_k(h->ftau, 0));
            pit = ((int32_t)h->p1 * 4096 + (((int32_t)(h->p0 - h->p1) * 4096 * (v->pe >> 3)) >> 12)) + (int32_t)v->shift * 4096
                  + ((int32_t)p[B_PITCH] - 64) * 768 + bend + l_bend;
            if (h->ldep) pit += (sine(v->t * (uint32_t)h->lrate * 9739u) * (int32_t)h->ldep) >> 3;   /* lrate / 10 Hz */
            for (o = 0; o < h->nosc; o++) { inc[o] = note_inc(pit + h->det[o] * 16); rv[o] = rinv_of(inc[o]); }
            cut = (int32_t)h->f1 * 4096 + (((int32_t)(h->f0 - h->f1) * 4096 * (v->fe >> 3)) >> 12);
            fk = h->ftype ? cut_k(cut) : 0;
            fq = 32000 - (int32_t)h->q * 230;
            /* loudness: up, then down (DECAY: x 0.25 .. 4); held ones until let go */
            if (!v->stage) {
                if (h->att) v->amp += (int32_t)((uint32_t)ENV_ONE / ((uint32_t)h->att * 44u / CTL + 1u));
                if (v->amp >= ENV_ONE) { v->amp = ENV_ONE; v->stage = 1; }
            } else if (h->dec) v->amp = fall(v->amp, tau_k(h->dec, ((int32_t)p[B_DECAY] - 64) * 1536));
            if (!h->dec && !v->on) { v->stage = 1; v->amp = fall(v->amp, tau_k(100, 0)); }
            a_to = v->amp >> 9;
            if (v->stage && a_to < 16) { v->live = 0; v->a = 0; continue; }
            da = (a_to - v->a) / (int32_t)CTL;
            gain = (int32_t)(v->vel * v->vel) * 2 * h->lvl / 127;   /* 127, 127: 32258 */
            for (k = 0; k < CTL; k++) {
                int32_t x = 0, nz = 0, g;
                for (o = 0; o < h->nosc; o++) { v->ph[o] += inc[o]; x += wave(h->wave == O_SINE ? W_SINE : h->wave == O_SQUARE ? W_SQUARE : W_SAW, v->ph[o], inc[o], rv[o]); }
                if (h->nosc > 1u) x = x / (int32_t)h->nosc;
                x = mulq(x, (int32_t)h->tone * 258);
                if (h->noise) {
                    nz = lnoise(&v->seed);
                    if (h->crackle && (v->seed >> 22) == 0) x += nz;   /* a record: a tick now and then, under the hiss */
                    x += mulq(nz, (int32_t)h->noise * 258);
                }
                if (h->ftype) {
                    int32_t y;
                    svf(&v->f, x, fk, fq); y = svf(&v->f, x, fk, fq);
                    x = h->ftype == FT_LP ? y : h->ftype == FT_BP ? v->f.bd : x - y - mulq(v->f.bd, fq);
                }
                v->a += da;
                g = v->a;
                if (h->claps && v->t < (uint32_t)h->claps * 441u) g = mulq(g, 32767 - (int32_t)(v->t % 441u) * 74);   /* 10 ms bursts */
                v->t++;
                sum[k] += mulq(mulq(soft(x), g), gain);
            }
            v->a = a_to;
        }
        /* over all: the DJ filter, the lo-fi */
        if (dj < -2) kf = cut_k((99 * 4096) + (dj + 2) * 4096 * 78 / 62);
        else if (dj > 2) kf = cut_k((dj - 2) * 4096 * 70 / 61);
        for (i = 0; i < CTL; i++) {
            int32_t x = sum[i], y;
            if (kf) {
                int32_t fq = 23000;
                svf(&bb.f, x, kf, fq); y = svf(&bb.f, x, kf, fq);
                x = dj < 0 ? y : x - y - mulq(bb.f.bd, fq);
            } else bb.f.lo = bb.f.bd = 0;
            if (crush > 3) {
                uint32_t sh = (uint32_t)crush / 16u, every = 1u + (uint32_t)crush / 20u;
                if (++bb.cnt >= (int32_t)every) { bb.cnt = 0; bb.hold = (int32_t)((uint32_t)x & ~((1u << sh) - 1u)); }
                x = bb.hold;
            }
            x = mulq(soft(x), vol);
            out[2u * (j + i)] = pop_mix(out[2u * (j + i)], x);
            out[2u * (j + i) + 1u] = pop_mix(out[2u * (j + i) + 1u], x);
            rsend[j + i] += x >> 2;
        }
    }
}
