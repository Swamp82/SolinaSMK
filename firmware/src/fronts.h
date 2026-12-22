/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * The fronts: FADER BANK steps through MINI POPS > INSTRUMENT 1 > INSTRUMENT 2 > MIXER; SEQ goes to the rhythm machine and
 * back. Each has its own use for the four faders; the instruments' and the rhythm machine's for the pads and knobs too. The
 * mixer's pads say where the keys go: 1 FOLLOW (the instrument shown last), 2 SPLIT (hold it and press a key: the split
 * there), 3 LAYER; its knobs stay with the front before it.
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
    else if (i == I_BRD) brd_key_on(note, vel);
}
static void inst_off(uint32_t i, uint32_t note)
{
    if (i == I_STR) gate[note] = 0;
    else if (i == I_LEAD) lead_off(note);
    else if (i == I_PNO) pno_off(note);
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
    to = rig.keys == KM_LAYER ? 3u : rig.keys == KM_SPLIT ? (note < rig.split ? 1u : 2u) : 1u << rig.cur;
    for (i = 0; i < 2u; i++)
        if (to >> i & 1u && rig.slot[i] < NINST) { inst_on(rig.slot[i], note, vel); kdst[note] |= (uint8_t)(1u << rig.slot[i]); }
}
static void all_off(void) { uint32_t i; for (i = 0; i < NINST; i++) inst_silent(i); }
static uint32_t inst_level(uint32_t i)
{
    return i == I_STR ? set.now.p[P_VOL] : i == I_LEAD ? lead.volume : i == I_PNO ? rig.pno.volume : i == I_BRD ? rig.brd.volume : 0;
}

/* ---- the faders: what each is on the front that is shown */
static const char *const STR_FAD[4] = {"BASS", "CRESCENDO", "SUSTAIN", "VOLUME"};
static const char *const POP_FAD[4] = {"QUIJADA", "GUIRO", "TAMBOURINE", "BALANCE"};
static const char *fad_name(uint32_t pg, uint32_t k)
{
    uint32_t f = front_of(pg);
    if (f == FR_POP) return POP_FAD[k];
    if (f == FR_MIX) return k < 2u ? INST_NAME[rig.slot[k]] : k == 2u ? "MINI POPS" : "ROOM";
    return f == I_STR ? STR_FAD[k] : f == I_LEAD ? L_NAME[k] : f == I_PNO ? PNO_FAD[k] : f == I_BRD ? BRD_FAD[k] : "";
}
static uint8_t fad_at[4], fad_on[4];            /* where it stands; 1: it has hold of its value. Another front: it waits until it
                                                 * meets the value there, so nothing jumps */
static uint32_t fad_get(uint32_t pg, uint32_t k)
{
    uint32_t f = front_of(pg);
    if (f == FR_POP) return k < 3u ? pop.now.lev[k] : pop.balance;
    if (f == FR_MIX) return k < 2u ? inst_level(rig.slot[k]) : k == 2u ? pop.volume : pop.room;
    return f == I_STR ? set.now.p[k] : f == I_LEAD ? lead.now.p[k] : f == I_PNO ? rig.pno.p[k] : f == I_BRD ? rig.brd.p[k] : 64u;
}
static void level_set(uint32_t i, uint32_t v)
{
    if (i == I_STR) { param_set(P_VOL, (int32_t)v); change(); }
    else if (i == I_LEAD) { lead.volume = (uint8_t)v; lead_change(); }
    else if (i == I_PNO) { rig.pno.volume = (uint8_t)v; rig_change(); }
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
static void inst_pick(uint32_t i)               /* its button: in, it goes; else into the slot shown (elsewhere: an empty one, or the one
                                                 * shown last) */
{
    static char t[32];
    uint32_t s;
    if (!INST_READY[i]) { put(put(t, INST_NAME[i]), ": COMING"); say(t); return; }
    for (s = 0; s < 2u; s++)
        if (rig.slot[s] == i) {
            inst_silent(i);
            rig.slot[s] = I_NONE;
            rig_change();
            page_to(page);                      /* (its faders: nothing there now) */
            put(put(t, INST_NAME[i]), " OFF"); say(t);
            return;
        }
    if (page == PG_I1 || page == PG_I2) s = page - PG_I1;
    else s = rig.slot[rig.cur] == I_NONE ? rig.cur : rig.slot[rig.cur ^ 1u] == I_NONE ? rig.cur ^ 1u : rig.cur;
    if (rig.slot[s] < NINST) inst_silent(rig.slot[s]);
    rig.slot[s] = (uint8_t)i;
    rig_change();
    page_to(PG_I1 + s);
}

/* ---- the mixer's pads: where the keys go */
static uint32_t mix_hold;                       /* SPLIT is held: the next key is the split */
static void mix_pad(uint32_t pad, uint32_t vel)
{
    static char t[32];
    if (pad == 1u) mix_hold = vel != 0;
    if (!vel || pad > 2u) return;
    rig.keys = (uint8_t)pad;
    rig_change();
    if (pad == KM_SPLIT) { put_note(put(t, "SPLIT AT "), rig.split); say(t); } else say(KM_NAME[pad]);
}
static uint32_t split_grab(uint32_t note)       /* 1: the key set the split, it does not play */
{
    static char t[32];
    if (page != PG_MIX || !mix_hold) return 0;
    rig.split = (uint8_t)note; rig.keys = KM_SPLIT; rig_change();
    put_note(put(t, "SPLIT AT "), note); say(t);
    return 1;
}
static void mix_pads_show(void)
{
    uint32_t k;
    for (k = 0; k < 16u; k++) {
        if (k >= NKM) padled_set(k, 0, 0, 0);
        else if (k == rig.keys) padled_set(k, 0, 120, 160); else padled_set(k, 0, 8, 12);
    }
}

/* ---- kept */
static void rig_load(void)
{
    if (blob_load(2, &rig, sizeof rig) || rig.ver != RIG_VER) {
        uint32_t k;
        rig.ver = RIG_VER; rig.slot[0] = I_STR; rig.slot[1] = I_PNO; rig.keys = KM_FOLLOW; rig.split = 60; rig.cur = 0;
        for (k = 0; k < NEP; k++) rig.pno.p[k] = PKIND[0].p[k];
        rig.pno.rate = PKIND[0].rate; rig.pno.volume = 100; rig.pno.kind = 0;
        rig.brd.p[B_PITCH] = 64; rig.brd.p[B_DECAY] = 64; rig.brd.p[B_FILTER] = 64; rig.brd.p[B_LOFI] = 0;
        rig.brd.volume = 100; rig.brd.last = 0;
    }
    {
        uint32_t s;
        for (s = 0; s < 2u; s++) if (rig.slot[s] > I_NONE || (rig.slot[s] < NINST && !INST_READY[rig.slot[s]])) rig.slot[s] = I_NONE;
        if (rig.slot[1] == rig.slot[0] && rig.slot[1] != I_NONE) rig.slot[1] = I_NONE;
    }
    if (rig.keys >= NKM) rig.keys = KM_FOLLOW;
    if (rig.cur > 1u) rig.cur = 0;
    if (rig.pno.kind > 3u) rig.pno.kind = 0;
    rig.brd.last &= 15u;
}
static void rig_save(void) { blob_save(2, &rig, sizeof rig); rig_dirty = 0; }
