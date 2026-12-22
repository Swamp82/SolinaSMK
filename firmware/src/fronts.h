/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The fronts: FADER BANK steps through MINI POPS > INSTRUMENT 1 > INSTRUMENT 2 > MIXER; SEQ goes to the rhythm machine and
 * back; pads 13-16 (rig.h) on every front. Each front has its own use for the four faders; the instruments' and the rhythm
 * machine's for pads 1-12 and the knobs too (the mixer's knobs stay with the front before it).
 * The keys: each note goes to the instruments the mode gives, and is let go there, whatever changed in between. */
#pragma once
enum { PG_POP, PG_I1, PG_I2, PG_MIX, NPAGE };
#define FR_POP (NINST + 1u)                     /* a front: an instrument, I_NONE, or these */
#define FR_MIX (NINST + 2u)
static uint32_t page = PG_I1;                   /* the front that is shown: what the faders do */
static uint32_t mode = I_STR;                   /* what the pads and knobs do: an instrument, or FR_POP */
static uint32_t front_of(uint32_t pg) { return pg == PG_POP ? FR_POP : pg == PG_MIX ? FR_MIX : rig.slot[pg - PG_I1]; }

/* ---- the instruments, each the same way */
static void inst_on(uint32_t i, uint32_t note, uint32_t vel)
{
    if (i == I_STR) gate[note] = 1;
    else if (i == I_LEAD) lead_on(note);
    else if (i == I_PNO) pno_on(note, vel);
    else if (i == I_ORG) org_on(note);
    else if (i == I_BRD) brd_key_on(note, vel);
}
static void inst_off(uint32_t i, uint32_t note)
{
    if (i == I_STR) gate[note] = 0;
    else if (i == I_LEAD) lead_off(note);
    else if (i == I_PNO) pno_off(note);
    else if (i == I_ORG) org_off(note);
    else if (i == I_BRD) brd_key_off(note);
}
static uint8_t kdst[128];                       /* a note: the instruments it went to, bit i */
static void inst_silent(uint32_t i)
{
    uint32_t n;
    for (n = 0; n < 128u; n++) kdst[n] &= (uint8_t)~(1u << i);
    if (i == I_STR) for (n = 0; n < 128u; n++) gate[n] = 0;
    else if (i == I_LEAD) lead_silent();
    else if (i == I_PNO) pno_silent();
    else if (i == I_ORG) org_silent();
    else if (i == I_BRD) brd_silent();
}
static void note_gate(uint32_t on, uint32_t note, uint32_t vel)
{
    uint32_t i, to;
    note &= 127u;
    if (!on) {
        for (i = 0; i < NINST; i++) if (kdst[note] >> i & 1u) inst_off(i, note);
        kdst[note] = 0;
        return;
    }
    if (rig.slot[0] == rig.slot[1] || rig.slot[1] == I_NONE) to = 1u;   /* the whole keyboard */
    else if (rig.slot[0] == I_NONE) to = 2u;
    else to = note < rig.split ? 1u : 2u;
    for (i = 0; i < 2u; i++)
        if (to >> i & 1u && rig.slot[i] < NINST) { inst_on(rig.slot[i], note, vel); kdst[note] |= (uint8_t)(1u << rig.slot[i]); }
}
static void all_off(void) { uint32_t i; for (i = 0; i < NINST; i++) inst_silent(i); }
static uint32_t inst_level(uint32_t i)
{
    return i == I_STR ? set.now.p[P_VOL] : i == I_LEAD ? lead.volume : i == I_PNO ? rig.pno.volume : i == I_ORG ? rig.org.volume : i == I_BRD ? rig.brd.volume : 0;
}

/* ---- the faders: what each is on the front that is shown */
static const char *const STR_FAD[4] = {"BASS", "CRESCENDO", "SUSTAIN", "VOLUME"};
static const char *const POP_FAD[4] = {"QUIJADA", "GUIRO", "TAMBOURINE", "BALANCE"};
static const char *fad_name(uint32_t pg, uint32_t k)
{
    uint32_t f = front_of(pg);
    if (f == FR_POP) return POP_FAD[k];
    if (f == FR_MIX) return k < 2u ? INST_NAME[rig.slot[k]] : k == 2u ? "MINI POPS" : "ROOM";
    return f == I_STR ? STR_FAD[k] : f == I_LEAD ? L_NAME[k] : f == I_PNO ? pno_fad(k) : f == I_ORG ? org_fad(k) : f == I_BRD ? BRD_FAD[k] : "";
}
static uint8_t fad_at[4], fad_on[4];            /* where it stands; 1: it has hold of its value. Another front: it waits until it
                                                 * meets the value there, so nothing jumps */
static uint32_t fad_get(uint32_t pg, uint32_t k)
{
    uint32_t f = front_of(pg);
    if (f == FR_POP) return k < 3u ? pop.now.lev[k] : pop.balance;
    if (f == FR_MIX) return k < 2u ? inst_level(rig.slot[k]) : k == 2u ? pop.volume : pop.room;
    return f == I_STR ? set.now.p[k] : f == I_LEAD ? lead.now.p[k] : f == I_PNO ? rig.pno.p[k] : f == I_ORG ? rig.org.p[k] : f == I_BRD ? rig.brd.p[k] : 64u;
}
static void level_set(uint32_t i, uint32_t v)
{
    if (i == I_STR) { param_set(P_VOL, (int32_t)v); change(); }
    else if (i == I_LEAD) { lead.volume = (uint8_t)v; lead_change(); }
    else if (i == I_PNO) { rig.pno.volume = (uint8_t)v; rig_change(); }
    else if (i == I_ORG) { rig.org.volume = (uint8_t)v; rig_change(); }
    else if (i == I_BRD) { rig.brd.volume = (uint8_t)v; rig_change(); }
}
static void fad_set(uint32_t k, uint32_t v)
{
    uint32_t f = front_of(page);
    if (f == I_STR) { param_set(k, (int32_t)v); return; }
    if (f == FR_POP) { if (k < 3u) pop.now.lev[k] = (uint8_t)v; else pop.balance = (uint8_t)v; pop_change(); }
    else if (f == FR_MIX) {
        if (k < 2u) { if (rig.slot[k] == I_NONE) return; level_set(rig.slot[k], v); }
        else { if (k == 2u) pop.volume = (uint8_t)v; else pop.room = (uint8_t)v; pop_change(); }
    } else if (f == I_LEAD) { lead.now.p[k] = (uint8_t)v; lead_change(); }
    else if (f == I_PNO) { rig.pno.p[k] = (uint8_t)v; rig_change(); }
    else if (f == I_ORG) { rig.org.p[k] = (uint8_t)v; org_change(); }
    else if (f == I_BRD) { rig.brd.p[k] = (uint8_t)v; rig_change(); }
    else return;
    pop_say(fad_name(page, k), v);
}
static void fad_move(uint32_t k, uint32_t v)    /* the fader went from fad_at to v */
{
    uint32_t c = fad_get(page, k), o = fad_at[k];
    fad_at[k] = (uint8_t)v;
    if (!fad_on[k] && (v + 2u < c || v > c + 2u) && (o < c) == (v < c)) return;   /* it has not met it yet */
    fad_on[k] = 1;
    fad_set(k, v);
}
static void page_to(uint32_t p)
{
    static char t[32];
    uint32_t k;
    page = p;
    if (p == PG_I1 || p == PG_I2) { rig.cur = (uint8_t)(p - PG_I1); mode = rig.slot[rig.cur]; }
    else if (p == PG_POP) mode = FR_POP;
    for (k = 0; k < 4u; k++) { uint32_t c = fad_get(p, k); fad_on[k] = fad_at[k] + 2u >= c && fad_at[k] <= c + 2u; }
    pop_held = 0;
    if (p == PG_I1 || p == PG_I2) { put(put(t, p == PG_I1 ? "1: " : "2: "), INST_NAME[rig.slot[rig.cur]]); say(t); }
    else say("");
}
static void inst_pick(uint32_t i)               /* its button: into the slot shown (elsewhere: an empty one, or the one shown
                                                 * last); in this slot already, it goes */
{
    static char t[32];
    uint32_t s;
    if (!INST_READY[i]) { put(put(t, INST_NAME[i]), ": COMING"); say(t); return; }
    if (page == PG_I1 || page == PG_I2) s = page - PG_I1;
    else s = rig.slot[rig.cur] == I_NONE ? rig.cur : rig.slot[rig.cur ^ 1u] == I_NONE ? rig.cur ^ 1u : rig.cur;
    if (rig.slot[s] == i) {
        if (rig.slot[s ^ 1u] != i) inst_silent(i);   /* (in the other slot too: it plays on there) */
        rig.slot[s] = I_NONE;
        rig_change();
        page_to(PG_I1 + s);
        put(put(t, INST_NAME[i]), " OFF"); say(t);
        return;
    }
    if (rig.slot[s] < NINST && rig.slot[s ^ 1u] != rig.slot[s]) inst_silent(rig.slot[s]);
    rig.slot[s] = (uint8_t)i;
    rig_change();
    page_to(PG_I1 + s);
}

/* ---- pads 13-16, on every front: instrument 1, 2 (held + a key: the split), the Mini Pops (there: A / B), TAP */
static uint32_t slot_hold;                      /* bit s: slot s's pad is held */
static uint32_t pad_global(uint32_t pad, uint32_t vel)   /* 1: it was one of them */
{
    if (pad < 12u) return 0;
    if (pad < 14u) {
        uint32_t s = pad - 12u;
        if (vel) { slot_hold |= 1u << s; if (page != PG_I1 + s) page_to(PG_I1 + s); }
        else slot_hold &= ~(1u << s);
    } else if (pad == 14u) { if (page == PG_POP) pop_pad(14, vel); else if (vel) page_to(PG_POP); }
    else if (vel) pop_tap();
    return 1;
}
static uint32_t split_grab(uint32_t note)       /* 1: the key set the split, it does not play */
{
    static char t[32];
    if (!slot_hold) return 0;
    rig.split = (uint8_t)note; rig_change();
    put_note(put(t, "SPLIT AT "), note); say(t);
    return 1;
}
static void pads_global_show(void)
{
    uint32_t s, on;
    for (s = 0; s < 2u; s++) {
        const uint8_t *c = INST_RGB[rig.slot[s]];
        on = page == PG_I1 + s;
        padled_set(12u + s, on ? c[0] : c[0] / 8u, on ? c[1] : c[1] / 8u, on ? c[2] : c[2] / 8u);
    }
    if (page == PG_POP) { if (pop.now.section) padled_set(14, 0, 60, 130); else padled_set(14, 0, 3, 8); }
    else padled_set(14, 30, 14, 0);
    if (pop_beat()) padled_set(15, 160, 6, 0); else padled_set(15, 8, 0, 0);
}

/* ---- kept */
static void rig_more(void)                      /* the parts 1.x did not keep */
{
    uint32_t k;
    for (k = 0; k < 4u; k++) rig.pnx.var[k] = 0;
    rig.pnx.var[0] = 1;                         /* (RHODES: SUITCASE, as it was at first) */
    rig.pnx.drive = 0; rig.pnx.bass = 64; rig.pnx.treble = 64;
    rig.org.kind = 0; rig.org.var = 0; rig.org.vars[0] = rig.org.vars[1] = rig.org.vars[2] = 0;
    rig.org.bass = 64; rig.org.treble = 64; rig.org.volume = 100;
    {
        const ovar_t *V = &OVAR[0][0];
        uint32_t i, used[4] = {0, 0, 0, 0};
        for (i = 0; i < 9u; i++) if (V->t[i].h0 && V->t[i].level) used[V->t[i].group & 3u] = 1;
        for (k = 0; k < 4u; k++) rig.org.p[k] = used[k] ? 100u : 0;
        rig.org.depth = V->depth; rig.org.fast = V->fast; rig.org.drive = V->drive;
    }
}
static void rig_load(void)
{
    uint32_t s;
    if (!blob_load(2, &rig, sizeof rig) && rig.ver == RIG_VER) {}
    else if (!blob_load(2, &rig, RIG_V1) && rig.ver == RIG_VER) rig_more();
    else {
        uint32_t k;
        rig.ver = RIG_VER; rig.slot[0] = I_STR; rig.slot[1] = I_NONE; rig.keys = 0; rig.split = 60; rig.cur = 0;
        for (k = 0; k < NEP; k++) rig.pno.p[k] = PKIND[0].p[k];
        rig.pno.rate = PKIND[0].rate; rig.pno.volume = 100; rig.pno.kind = 0;
        rig.brd.p[B_PITCH] = 64; rig.brd.p[B_DECAY] = 64; rig.brd.p[B_FILTER] = 64; rig.brd.p[B_LOFI] = 0;
        rig.brd.volume = 100; rig.brd.last = 0;
        rig_more();
    }
    {
        for (s = 0; s < 2u; s++) if (rig.slot[s] > I_NONE || (rig.slot[s] < NINST && !INST_READY[rig.slot[s]])) rig.slot[s] = I_NONE;
        if (rig.slot[1] == rig.slot[0] && rig.slot[1] != I_NONE) rig.slot[1] = I_NONE;
    }
    if (rig.cur > 1u) rig.cur = 0;
    if (rig.pno.kind > 3u) rig.pno.kind = 0;
    if (rig.brd.last >= NHIT) rig.brd.last = 0;
    for (s = 0; s < 4u; s++) rig.pnx.var[s] &= 3u;
    rig.org.kind %= NOK; rig.org.var &= 3u; for (s = 0; s < 3u; s++) rig.org.vars[s] &= 3u; rig.org.fast &= 1u;
    for (s = 0; s < 4u; s++) if (rig.org.p[s] > 127u) rig.org.p[s] = 100;
}
static void rig_save(void) { blob_save(2, &rig, sizeof rig); rig_dirty = 0; }
