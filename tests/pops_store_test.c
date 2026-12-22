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
    ok(rig.slot[0] == I_STR && rig.slot[1] == I_PNO && rig.keys == KM_FOLLOW, "the rack at first: strings, piano; the keys follow");
    page_to(PG_I1); note_gate(1, 60, 100); ok(gate[60] && !pv[0].on, "FOLLOW on 1: the strings");
    page_to(PG_I2); note_gate(1, 62, 100); ok(!gate[62] && pno_busy(), "... on 2: the piano");
    note_gate(0, 60, 0); note_gate(0, 62, 0); ok(!gate[60] && !pv[0].on && !pv[1].on, "each note let go where it went");
    inst_pick(I_LEAD); ok(rig.slot[1] == I_LEAD && page == PG_I2 && mode == I_LEAD, "SCALE on 2: the lead in the piano's place");
    inst_pick(I_STR); ok(rig.slot[0] == I_NONE && !rig_has(I_STR), "ARP again: the strings go, slot 1 is empty");
    page_to(PG_I1); note_gate(1, 61, 100); ok(!gate[61] && !l_gate, "... its keys play nothing"); note_gate(0, 61, 0);
    page_to(PG_MIX); inst_pick(I_STR); ok(rig.slot[0] == I_STR && page == PG_I1, "ARP from the mixer: into the empty slot");
    inst_pick(I_ORG); ok(rig.slot[0] == I_STR && rig.slot[1] == I_LEAD, "CHORD: the organ is not here yet, nothing changes");
    rig.keys = KM_SPLIT; rig.split = 60;
    note_gate(1, 48, 100); note_gate(1, 72, 100); ok(gate[48] && !gate[72] && l_gate && l_note == 72, "SPLIT: below the strings, above the lead");
    rig.keys = KM_FOLLOW; note_gate(0, 72, 0); note_gate(0, 48, 0); ok(!gate[48] && !l_gate, "the mode changed meanwhile: let go all the same");
    rig.keys = KM_LAYER; note_gate(1, 72, 100); note_gate(1, 60, 100);
    ok(gate[72] && gate[60] && l_note == 72, "LAYER: both, the lead the highest"); all_off();
    note_gate(1, 50, 100); page_to(PG_I1); inst_pick(I_BRD); ok(!gate[50] && rig.slot[0] == I_BRD, "PATCH on 1: the strings out, their notes let go");
    note_gate(0, 50, 0); lead_on(76); lead_off(76); ok(!l_gate && !lk_n, "the lead: let go");
    lead.now.p[L_CUT] = 11; lead.oct = 1; lead_save(); lead.now.p[L_CUT] = 0; lead.oct = 0; lead_load();
    ok(lead.now.p[L_CUT] == 11 && lead.oct == 1, "the lead comes back as it was");
    rig.pno.kind = 2; rig.split = 55; rig_save(); rig.pno.kind = 0; rig.split = 0; rig_load();
    ok(rig.pno.kind == 2 && rig.split == 55 && rig.slot[0] == I_BRD && rig.slot[1] == I_LEAD && rig.keys == KM_LAYER, "the rack comes back as it was");
    return bad ? 1 : 0;
}
