/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The rack: two instruments are in it at a time (at first the strings alone), INSTRUMENT 1 and INSTRUMENT 2. The keys are split between them: 1 below
 * the split, 2 from it up; the same instrument in both, or one slot empty: the whole keyboard is the one. Pads 13 and 14 go to
 * their screens on every front (held, with a key: the split there), 15 to the Mini Pops, 16 TAP. On a slot's screen the
 * buttons put an instrument in it, lit while it is in the rack:
 *   ARP STRINGS   NOTE REPEAT PIANO   SCALE LEAD   CHORD ORGAN   PATCH SOUNDBOARD   PARA MELLOTRON
 * The one in this slot pressed again: it goes, the slot is empty. (The mellotron is still to come.)
 * What is kept here: blob 2, with the piano's, the soundboard's and the organ's panels (the first 24 bytes as 1.x had them:
 * those load into the rest's defaults). */
#pragma once
enum { I_STR, I_PNO, I_LEAD, I_ORG, I_BRD, I_MEL, NINST };
#define I_NONE NINST                            /* a slot with nothing in it */
static const char *const INST_NAME[NINST + 1u] = {"STRINGS", "PIANO", "LEAD", "ORGAN", "SOUNDBOARD", "MELLOTRON", "EMPTY"};
static const uint8_t INST_BTN[NINST] = {BTN_ARP, BTN_LFO, BTN_SEL, BTN_ENV, BTN_HOME, BTN_EDIT};
static const uint8_t INST_READY[NINST] = {1, 1, 1, 1, 1, 0};
static const uint8_t INST_RGB[NINST + 1u][3] = {{170, 8, 16}, {170, 80, 6}, {0, 140, 120}, {120, 0, 150}, {0, 50, 190}, {150, 150, 40}, {0, 0, 0}};   /* pads 13, 14 */
static const char *const INST_ABBR[NINST + 1u] = {"STR", "PNO", "LED", "ORG", "SND", "MEL", "---"};
enum { E_TONE, E_BELL, E_DECAY, E_TREM, NEP };  /* the piano's faders */
enum { B_PITCH, B_DECAY, B_FILTER, B_LOFI, NBP };   /* the soundboard's */
#define RIG_VER 1u
static struct {
    uint8_t ver, slot[2], keys, split, cur, pad[2];   /* cur: the slot shown last; split: slot 2's first key (keys: no longer used) */
    struct { uint8_t p[NEP], rate, volume, kind, pad; } pno;
    struct { uint8_t p[NBP], volume, last, pad[2]; } brd;
    struct { uint8_t var[4], drive, bass, treble, pad; } pnx;   /* (the piano's, after 1.x) */
    struct { uint8_t p[4], kind, var, vars[3], drive, bass, treble, depth, fast, volume, pad[3]; } org;
} rig;
#define RIG_V1 24u                              /* the bytes before pnx */
static uint32_t rig_dirty, rig_t;
static void rig_change(void) { rig_dirty = 1; rig_t = fm1_ms; }
static uint32_t rig_has(uint32_t i) { return i < NINST && (rig.slot[0] == i || rig.slot[1] == i); }
