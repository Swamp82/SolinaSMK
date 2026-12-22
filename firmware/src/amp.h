/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The keys' amp, as on a stage piano: BASS and TREBLE (shelves at ~200 Hz and ~3 kHz, -inf .. +12 dB), then DRIVE (a valve's
 * kind of bend, louder in, rounder out). Flat and DRIVE 0: as without it. One for the piano, one for the organ. */
#pragma once
typedef struct { int32_t lb, lt; } amp_t;
typedef struct { int32_t gb, gt, gd, mk; uint32_t eq; } amp_set_t;
static void amp_prep(amp_set_t *g, uint32_t drive, uint32_t bass, uint32_t treble)   /* once a block */
{
    int32_t b = (int32_t)bass - 64, t = (int32_t)treble - 64;
    g->gb = b >= 0 ? b * 1560 : b * 512;        /* Q15: +3 (12 dB) .. -1 (none) */
    g->gt = t >= 0 ? t * 1560 : t * 512;
    g->eq = b || t;
    g->gd = 32768 + (int32_t)drive * 770;       /* x 1 .. x 4 */
    g->mk = 32768 - (int32_t)drive * 120;       /* and back down, about as loud */
}
static inline int32_t amp_run(amp_t *a, const amp_set_t *g, int32_t x)
{
    if (g->eq) {
        a->lb += mulq(x - a->lb, 933);          /* ~200 Hz */
        a->lt += mulq(x - a->lt, 11400);        /* ~3 kHz */
        x += mulq(a->lb, g->gb) + mulq(x - a->lt, g->gt);
    }
    if (g->gd == 32768) return soft(x);
    return mulq(soft(mulq(x, g->gd)), g->mk);
}
static int32_t knob_step(int32_t *acc, int32_t e)   /* a stepping knob: two clicks a step */
{
    *acc += e;
    if (*acc >= 2) { *acc = 0; return 1; }
    if (*acc <= -2) { *acc = 0; return -1; }
    return 0;
}
