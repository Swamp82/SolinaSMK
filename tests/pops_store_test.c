/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82 - the rhythm machine's kept settings: version 1's presets in version 2; nothing kept: the factory's;
 * the faders wait for their value on another front; the rack: where the keys go */
#define main host_main
#include "../firmware/src/popstrings.c"
#undef main
static int bad;
static void ok(int c, const char *t) { printf("  %s %s\n", c ? "ok   " : "FAIL ", t); bad += !c; }
int main(void)
{
    uint8_t v1[48] = {1, 70, 50, 60, 2};        /* ver, volume, balance, level (%), preset */
    uint32_t i;
    for (i = 0; i < 5u; i++) { uint8_t *r = v1 + 8 + 8 * i; r[0] = (uint8_t)(1u << i); r[2] = i & 1u; r[3] = (uint8_t)(i < 3u ? 1u << i : 0); r[4] = (uint8_t)(90 + i); }
    ok(sizeof pop == sizeof v1, "the size stayed");
    pop_load();
    ok(pop.ver == POP_VER && pop.now.keys == POP_FACTORY[0].keys && pop.volume == 89, "nothing kept: the factory's rhythms");
    blob_save(0, v1, sizeof v1);
    pop_load();
    ok(pop.ver == 2 && pop.volume == 88 && pop.balance == 63 && pop.preset == 2, "version 1: volume, balance, preset");
    ok(pop.now.keys == 1 && pop.now.lev[2] == 76 && !pop.now.lev[0] && !pop.now.lev[1], "... its tambourine");
    ok(pop.user[0].keys == 2 && pop.user[0].section == 1 && pop.user[0].tempo == 91 && pop.user[0].lev[1] == 76 && !pop.user[0].lev[2], "... its guiro, rhythm and tempo");
    ok(pop.user[1].lev[0] == 76 && !pop.user[2].lev[0] && !pop.user[2].lev[1] && !pop.user[2].lev[2], "... its quijada; none");
    pop_save(); pop.now.keys = 0; pop_load();
    ok(pop.now.keys == 1 && pop.now.lev[2] == 76, "version 2 comes back as it was");
    rig_load();
    fad_at[2] = 100; set.now.p[P_SUST] = 100; pop.volume = 50; page = PG_I1; page_to(PG_MIX);
    fad_move(2, 80); ok(pop.volume == 50 && !fad_on[2], "a fader above its value waits");
    fad_move(2, 40); ok(pop.volume == 40, "... it crosses it: it has hold");
    fad_move(2, 90); ok(pop.volume == 90 && set.now.p[P_SUST] == 100, "... and keeps it; the other front's value stays");
    page_to(PG_I1); fad_move(2, 97); ok(set.now.p[P_SUST] == 100 || set.now.p[P_SUST] == 97, "back on the strings");
    fad_at[0] = 127; pop.now.lev[0] = 0; page_to(PG_POP); fad_move(0, 1); fad_move(0, 0); fad_move(0, 64);
    ok(pop.now.lev[0] == 64, "down to 0 and up: quijada");
    lead_load(); rig_load();
    ok(rig.slot[0] == I_STR && rig.slot[1] == I_NONE && rig.split == 60, "the rack at first: the strings alone; split at C4");
    note_gate(1, 70, 100); ok(gate[70], "... all keys theirs"); note_gate(0, 70, 0);
    page_to(PG_I2); inst_pick(I_PNO); ok(rig.slot[1] == I_PNO, "NOTE REPEAT on 2: the piano");
    note_gate(1, 59, 100); note_gate(1, 60, 100); ok(gate[59] && !gate[60] && pno_busy(), "below C4 the strings, from it the piano");
    note_gate(0, 59, 0); note_gate(0, 60, 0); ok(!gate[59] && !pv[0].on && !pv[1].on, "each note let go where it went");
    page_to(PG_I2); inst_pick(I_LEAD); ok(rig.slot[1] == I_LEAD && page == PG_I2 && mode == I_LEAD, "SCALE on 2: the lead in the piano's place");
    inst_pick(I_LEAD); ok(rig.slot[1] == I_NONE, "SCALE again: slot 2 empty");
    note_gate(1, 72, 100); ok(gate[72], "... the strings have the whole keyboard"); note_gate(0, 72, 0);
    inst_pick(I_STR); ok(rig.slot[0] == I_STR && rig.slot[1] == I_STR, "ARP on 2: the strings in both");
    note_gate(1, 80, 100); note_gate(1, 40, 100); ok(gate[80] && gate[40], "... the whole keyboard theirs"); note_gate(0, 80, 0); note_gate(0, 40, 0);
    inst_pick(I_STR); ok(rig.slot[1] == I_NONE && rig.slot[0] == I_STR, "ARP again on 2: out of slot 2, still in 1");
    inst_pick(I_LEAD); inst_pick(I_ORG); ok(rig.slot[0] == I_STR && rig.slot[1] == I_ORG && rig_has(I_ORG), "CHORD: the organ in its place");
    inst_pick(I_LEAD); ok(rig.slot[1] == I_LEAD && !rig_has(I_ORG), "... SCALE: the lead back");
    note_gate(1, 48, 100); note_gate(1, 72, 100); ok(gate[48] && !gate[72] && l_gate && l_note == 72, "split: below the strings, above the lead");
    rig.split = 30; note_gate(0, 72, 0); note_gate(0, 48, 0); ok(!gate[48] && !l_gate, "the split moved meanwhile: let go all the same");
    rig.split = 60;
    pad_global(12, 100); ok(page == PG_I1, "pad 13: instrument 1's front");
    ok(split_grab(55) && rig.split == 55, "... held, a key: the split there"); pad_global(12, 0); ok(!split_grab(57), "... let go: keys play again");
    pad_global(14, 100); pad_global(14, 0); ok(page == PG_POP, "pad 15: the Mini Pops");
    pad_global(14, 100); pad_global(14, 0); ok(pop.now.section == 1, "... there: A / B"); pop.now.section = 0;
    note_gate(1, 50, 100); page_to(PG_I1); inst_pick(I_BRD); ok(!gate[50] && rig.slot[0] == I_BRD, "PATCH on 1: the strings out, their notes let go");
    note_gate(0, 50, 0); lead_on(76); lead_off(76); ok(!l_gate && !lk_n, "the lead: let go");
    lead.now.p[L_CUT] = 11; lead.oct = 1; lead_save(); lead.now.p[L_CUT] = 0; lead.oct = 0; lead_load();
    ok(lead.now.p[L_CUT] == 11 && lead.oct == 1, "the lead comes back as it was");
    rig.pno.kind = 2; rig.split = 55; rig_save(); rig.pno.kind = 0; rig.split = 0; rig_load();
    ok(rig.pno.kind == 2 && rig.split == 55 && rig.slot[0] == I_BRD && rig.slot[1] == I_LEAD, "the rack comes back as it was");
    /* 1.x kept 24 bytes: they load, the rest is the factory's */
    rig.slot[0] = I_PNO; rig.slot[1] = I_STR; rig.pno.kind = 3; rig.pno.p[0] = 33; blob_save(2, &rig, RIG_V1);
    rig.org.volume = 5; rig.pnx.var[3] = 3; rig_load();
    ok(rig.slot[0] == I_PNO && rig.slot[1] == I_STR && rig.pno.kind == 3 && rig.pno.p[0] == 33, "1.x's rack comes into this one");
    ok(rig.org.volume == 100 && rig.pnx.var[3] == 0 && rig.pnx.var[0] == 1 && rig.pnx.bass == 64 && rig.org.p[0] == 100 && rig.org.p[2] == 0, "... the new parts as at first");
    /* the piano's TYPE and VARIATION knobs, its pads */
    rig.pno.kind = 0; rig.pnx.var[0] = 1; rig.pnx.var[2] = 2;
    pno_knob(0, 1); ok(rig.pno.kind == 0, "one click: not yet a step");
    pno_knob(0, 1); ok(rig.pno.kind == 1, "two: the next TYPE");
    pno_knob(0, 2); ok(rig.pno.kind == 2 && rig.pnx.var[2] == 2 && rig.pno.p[3] == PVAR[2][2].p[3], "... its VARIATION as it was last, with its faders");
    pno_knob(1, -2); ok(rig.pnx.var[2] == 1 && rig.pno.p[0] == PVAR[2][1].p[0] && rig.pnx.drive == PVAR[2][1].drive, "K3: the VARIATION");
    pno_knob(0, 2); pno_knob(0, 2); ok(rig.pno.kind == 3, "the last TYPE: no further");
    pno_pad(0); pno_pad(6); ok(rig.pno.kind == 0 && rig.pnx.var[0] == 2, "pads 1-4 the TYPE, 5-8 the VARIATION");
    pno_knob(3, 10); ok(rig.pnx.bass == 94, "K5: BASS");
    /* the organ */
    org_pad(1); ok(rig.org.kind == OK_VOX && rig.org.var == 0 && rig.org.p[1] == 100 && rig.org.p[0] == 0, "the organ: VOX CLASSIC, its footages");
    org_pad(5); ok(rig.org.var == 1 && rig.org.p[0] == 100 && rig.org.fast == 1, "... FLUTE");
    org_pad(0); ok(rig.org.kind == OK_HAM && rig.org.var == 0 && rig.org.depth == 90, "HAMMOND: its VARIATION as last");
    org_pad(8); ok(rig.org.fast == 1, "pad 9: FAST");
    odirty = 1; ob_t = fm1_ms - 100u; org_build(); ok(!odirty && owave[ocur][0][0] == 0 && owave[ocur][0][OTN / 4u] != 0, "its wave is built");
    return bad ? 1 : 0;
}
