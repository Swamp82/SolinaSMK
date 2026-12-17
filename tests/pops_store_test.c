/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82 - the rhythm machine's kept settings: version 1's presets in version 2; nothing kept: the factory's;
 * the faders wait for their value on another front; the lead's keys */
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
    fad_at[1] = 100; set.now.p[P_CRESC] = 100; pop.volume = 50; page = PG_STR; page_to(PG_MIX);
    fad_move(1, 80); ok(pop.volume == 50 && !fad_on[1], "a fader above its value waits");
    fad_move(1, 40); ok(pop.volume == 40, "... it crosses it: it has hold");
    fad_move(1, 90); ok(pop.volume == 90 && set.now.p[P_CRESC] == 100, "... and keeps it; the other front's value stays");
    page_to(PG_STR); fad_move(1, 97); ok(set.now.p[P_CRESC] == 100 || set.now.p[P_CRESC] == 97, "back on the strings");
    fad_at[0] = 127; pop.now.lev[0] = 0; page_to(PG_POP); fad_move(0, 1); fad_move(0, 0); fad_move(0, 64);
    ok(pop.now.lev[0] == 64, "down to 0 and up: quijada");
    lead_load();
    ok(lead.keys == K_OFF && lead.volume == 96 && lead_on(60) && !lk_n, "the lead: off until a sound is picked");
    lead_pad(0);
    ok(lead.keys == K_SPLIT && lead_on(60) && !lead_on(72) && l_gate && l_note == 72, "SPLIT: the key goes to one of them");
    lead_on(76); lead_off(76); ok(l_note == 72 && l_gate, "let go: back to the key still held");
    lead_off(72); ok(!l_gate, "... none held");
    lead_keys(K_LAYER); lead_on(72); ok(lead_on(60) == 1 && l_note == 72, "LAYER: the highest leads, the strings have all"); lead_silent();
    lead.now.p[L_CUT] = 11; lead.split = 70; lead_save(); lead.now.p[L_CUT] = 0; lead.split = 1; lead_load();
    ok(lead.now.p[L_CUT] == 11 && lead.split == 70 && lead.keys == K_LAYER, "the lead comes back as it was");
    return bad ? 1 : 0;
}
