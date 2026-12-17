/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The fronts: FADER BANK steps through them, SEQ goes straight to the rhythm machine and back. Each has its own use for the four
 * faders; the first three for the pads and knobs too (the mixer leaves those as they were). */
#pragma once
enum { PG_STR, PG_POP, PG_LEAD, PG_MIX, NPAGE };
static uint32_t page;                           /* the front that is shown: what the faders do */
static uint32_t mode;                           /* what the pads and knobs do: PG_STR, PG_POP or PG_LEAD */

/* ---- the faders: what each is on the front that is shown */
static const char *const FAD_NAME[NPAGE][4] = {{"BASS", "CRESCENDO", "SUSTAIN", "VOLUME"}, {"QUIJADA", "GUIRO", "TAMBOURINE", "BALANCE"},
                                              {"CUTOFF", "RESONANCE", "GLIDE", "ECHO"}, {"STRINGS", "MINI POPS", "REVERB", "LEAD"}};
static uint8_t fad_at[4], fad_on[4];              /* where it stands; 1: it has hold of its value. Another front: it waits until it
                                                 * meets the value there, so nothing jumps */
static uint32_t fad_get(uint32_t pg, uint32_t k)
{
    if (pg == PG_STR) return set.now.p[k];      /* P_BASS .. P_VOL are faders 1 .. 4 */
    if (pg == PG_POP) return k < 3u ? pop.now.lev[k] : pop.balance;
    if (pg == PG_LEAD) return lead.now.p[k];    /* L_CUT .. L_ECHO */
    return k == 0 ? set.now.p[P_VOL] : k == 1u ? pop.volume : k == 2u ? set.now.p[P_REV] : lead.volume;
}
static void fad_set(uint32_t k, uint32_t v)
{
    if (page == PG_STR) { param_set(k, (int32_t)v); return; }
    if (page == PG_POP) { if (k < 3u) pop.now.lev[k] = (uint8_t)v; else pop.balance = (uint8_t)v; }
    else if (page == PG_LEAD) lead.now.p[k] = (uint8_t)v;
    else if (k == 0) param_set(P_VOL, (int32_t)v);
    else if (k == 2u) { param_set(P_REV, (int32_t)v); change(); }
    else if (k == 1u) pop.volume = (uint8_t)v;
    else lead.volume = (uint8_t)v;
    pop_say(FAD_NAME[page][k], v);
    if (page == PG_POP || (page == PG_MIX && k == 1u)) pop_change();
    if (page == PG_LEAD || (page == PG_MIX && k == 3u)) lead_change();
}
static void fad_move(uint32_t k, uint32_t v)     /* the fader went from fad_at to v */
{
    uint32_t c = fad_get(page, k), o = fad_at[k];
    fad_at[k] = (uint8_t)v;
    if (!fad_on[k] && (v + 2u < c || v > c + 2u) && (o < c) == (v < c)) return;   /* it has not met it yet */
    fad_on[k] = 1;
    fad_set(k, v);
}
static void page_to(uint32_t p)
{
    uint32_t k;
    page = p;
    if (p != PG_MIX) mode = p;
    for (k = 0; k < 4u; k++) { uint32_t c = fad_get(p, k); fad_on[k] = fad_at[k] + 2u >= c && fad_at[k] <= c + 2u; }
    pop_held = 0;
    say("");
}
