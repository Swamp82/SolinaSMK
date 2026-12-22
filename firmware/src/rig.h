/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The rack: two instruments are in it at a time, INSTRUMENT 1 and INSTRUMENT 2; the keys go to the one shown (FOLLOW), are split
 * between them (SPLIT), or play both (LAYER). The buttons that pick one, lit while it is in:
 *   ARP STRINGS   NOTE REPEAT PIANO   SCALE LEAD   CHORD ORGAN   PATCH SOUNDBOARD   PARA MELLOTRON
 * Pressed again: it goes, its slot is empty. (The organ and the mellotron are still to come.) What is kept here: blob 2, with the piano's and the soundboard's panels. */
#pragma once
enum { I_STR, I_PNO, I_LEAD, I_ORG, I_BRD, I_MEL, NINST };
#define I_NONE NINST                            /* a slot with nothing in it */
enum { KM_FOLLOW, KM_SPLIT, KM_LAYER, NKM };
static const char *const INST_NAME[NINST + 1u] = {"STRINGS", "PIANO", "LEAD", "ORGAN", "SOUNDBOARD", "MELLOTRON", "EMPTY"};
static const uint8_t INST_BTN[NINST] = {BTN_ARP, BTN_LFO, BTN_SEL, BTN_ENV, BTN_HOME, BTN_EDIT};
static const uint8_t INST_READY[NINST] = {1, 1, 1, 0, 1, 0};
static const char *const KM_NAME[NKM] = {"FOLLOW", "SPLIT", "LAYER"};
enum { E_TONE, E_BELL, E_DECAY, E_TREM, NEP };  /* the piano's faders */
enum { B_PITCH, B_DECAY, B_FILTER, B_LOFI, NBP };   /* the soundboard's */
#define RIG_VER 1u
static struct {
    uint8_t ver, slot[2], keys, split, cur, pad[2];   /* cur: the slot shown last (FOLLOW plays it); split: its first key */
    struct { uint8_t p[NEP], rate, volume, kind, pad; } pno;
    struct { uint8_t p[NBP], volume, last, pad[2]; } brd;
} rig;
static uint32_t rig_dirty, rig_t;
static void rig_change(void) { rig_dirty = 1; rig_t = fm1_ms; }
static uint32_t rig_has(uint32_t i) { return i < NINST && (rig.slot[0] == i || rig.slot[1] == i); }
