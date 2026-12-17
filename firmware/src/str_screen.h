/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * Popstrings - the screen: the instrument's front. Black, wooden ends, eight red switches with a light above each, four
 * sliders, what was touched last in big letters, the octave / split / channel below. FADER BANK slides the next front
 * in from the side: the rhythm machine, the lead, the mixer. Redraws only what changed. */
#pragma once
#include "str_logo.h"
#define C_RED RGB(206, 24, 44)
#define C_REDD RGB(110, 14, 24)
#define C_LED RGB(255, 80, 30)
#define C_LEDD RGB(60, 40, 36)
#define C_CREAM RGB(236, 226, 180)
#define C_LABEL RGB(150, 146, 130)
#define C_SLOT RGB(52, 52, 52)
#define WOOD 8

static const char *const STOP_SHORT[8] = {"CB", "VC", "VA", "VN", "TR", "HN", "MO", "PH"};
static uint32_t scr_stops = ~0u, scr_touch = ~0u, scr_status = ~0u;
static uint32_t scr_sl[4];                      /* a fader as it was drawn: its value, and where it stands if it waits */
#define C_WAIT RGB(90, 170, 255)
static uint32_t pop_keys = ~0u, pop_lamp = ~0u, pop_info = ~0u;

static void draw_logo(const logo_t *g, uint32_t y)   /* cream, its edges towards black */
{
    uint32_t i;
    cv_begin(g->w, g->h, C_BLACK);
    for (i = 0; i < (uint32_t)g->w * g->h; i++) {
        uint32_t a = i & 1u ? g->px[i >> 1] & 15u : g->px[i >> 1] >> 4;
        if (a) cv_pset((int32_t)(i % g->w), (int32_t)(i / g->w), RGB(236u * a / 15u, 226u * a / 15u, 180u * a / 15u));
    }
    cv_blit((240u - g->w) / 2u, y);
}
static void draw_wood(uint32_t x)               /* an end: WOOD wide, with its grain */
{
    uint32_t i;
    for (i = 0; i < WOOD; i++)
        lcd_fill(x + i, 0, 1, 240, i % 3u == 1u ? RGB(128, 70, 34) : i % 3u == 2u ? RGB(158, 92, 46) : RGB(144, 80, 40));
}
static uint32_t scr_page, scr_part, scr_slide, scr_fwd;  /* the front that is shown; its fixed parts still to draw; the slide: pixels gone + 1 */
static void lead_fresh(void);
static void screen_fresh(void)                  /* nothing is on the screen: draw every part again */
{
    scr_stops = scr_touch = scr_status = pop_keys = pop_lamp = pop_info = ~0u;
    scr_sl[0] = scr_sl[1] = scr_sl[2] = scr_sl[3] = ~0u;
    lead_fresh();
    scr_part = 0;
}
static void screen_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_wood(0); draw_wood(240 - WOOD);
    screen_fresh();
}
/* the next front comes in behind a wooden end that crosses the screen, SLIDE pixels a pass (the keys go on playing) */
#define SLIDE 16u
static void slide_step(void)
{
    uint32_t x = scr_slide - 1u;                /* the end's way so far, 0 .. 240 - WOOD */
    uint32_t to = x + SLIDE > 240u - WOOD ? 240u - WOOD : x + SLIDE, w = to - x;
    if (scr_fwd) { lcd_fill(240 - WOOD - x, 0, WOOD, 240, C_BLACK); if (w > WOOD) lcd_fill(240 - WOOD - to + WOOD, 0, w - WOOD, 240, C_BLACK); draw_wood(240 - WOOD - to); }
    else { lcd_fill(x, 0, WOOD, 240, C_BLACK); if (w > WOOD) lcd_fill(x + WOOD, 0, w - WOOD, 240, C_BLACK); draw_wood(to); }
    if (!x) draw_wood(scr_fwd ? 240 - WOOD : 0);   /* (the end it leaves from stays) */
    scr_slide = to == 240u - WOOD ? 0 : to + 1u;
    if (!scr_slide) screen_fresh();
}

static void draw_stops(uint32_t s)
{
    uint32_t k;
    cv_begin(224, 54, C_BLACK);
    for (k = 0; k < 8u; k++) {
        int32_t x = 2 + (int32_t)k * 28;
        uint32_t on = s >> k & 1u;
        cv_rect(x + 9, 0, 6, 6, on ? C_LED : C_LEDD);
        cv_rect(x + 2, 10, 20, 22, C_REDD);
        cv_rect(x + 3, 11, 18, 19, on ? RGB(236, 44, 60) : C_RED);
        cv_text(x + (24 - text_w(&FONT_S, STOP_SHORT[k])) / 2, 36, &FONT_S, STOP_SHORT[k], on ? C_CREAM : C_LABEL);
    }
    cv_blit(WOOD, 60);
}

static uint32_t fad_state(uint32_t k) { return fad_get(scr_page, k) | (fad_on[k] ? 255u : fad_at[k]) << 8; }
static void draw_slider(uint32_t i, uint32_t st, uint32_t y)   /* two rows of two, from y; a blue line: where a waiting fader stands */
{
    const char *n = FAD_NAME[scr_page][i];
    int32_t x = (int32_t)(st & 255u) * 82 / 127, g = (int32_t)(st >> 8);
    cv_begin(104, 34, C_BLACK);
    cv_rect(4, 7, 96, 4, C_SLOT);
    cv_rect(4 + x, 0, 14, 18, C_REDD);
    cv_rect(5 + x, 1, 12, 15, C_RED);
    cv_rect(10 + x, 1, 2, 15, C_CREAM);
    if (g <= 127) cv_rect(10 + g * 82 / 127, 0, 2, 18, C_WAIT);
    cv_text((104 - text_w(&FONT_S, n)) / 2, 18, &FONT_S, n, C_LABEL);
    cv_blit(i & 1u ? 124 : 12, y + (i >> 1) * 34u);
}
static void draw_mixer(uint32_t i, uint32_t st)   /* four upright ones, as on a desk */
{
    static const char *const N[4][2] = {{"STRINGS", ""}, {"MINI", "POPS"}, {"STRINGS", "REVERB"}, {"LEAD", ""}};
    int32_t v = (int32_t)(st & 255u), y = 106 - v * 102 / 127, g = (int32_t)(st >> 8), k;
    static const uint16_t C[4][2] = {{C_REDD, C_RED}, {RGB(96, 62, 14), RGB(230, 150, 30)}, {C_REDD, C_RED}, {RGB(8, 70, 66), RGB(20, 176, 160)}};
    char s[8];
    cv_begin(56, 166, C_BLACK);
    for (k = 0; k <= 10; k++) cv_rect(8, 13 + k * 102 / 10, k % 5 ? 6 : 10, 1, C_SLOT);
    cv_rect(26, 6, 4, 116, C_SLOT);
    cv_rect(16, y, 24, 18, C[i][0]);
    cv_rect(17, y + 1, 22, 15, C[i][1]);
    cv_rect(17, y + 8, 22, 2, C_CREAM);
    if (g <= 127) cv_rect(12, 114 - g * 102 / 127, 32, 2, C_WAIT);
    put_i(s, (v * 100 + 63) / 127);
    cv_text((56 - text_w(&FONT_S, s)) / 2, 126, &FONT_S, s, C_CREAM);
    for (k = 0; k < 2; k++) cv_text((56 - text_w(&FONT_S, N[i][k])) / 2, 142 + 12 * k, &FONT_S, N[i][k], C_LABEL);
    cv_blit(WOOD + 56 * i, 46);
}

static void touch_str(char *s)                  /* what was touched last, at most 31 letters */
{
    char *p;
    if (touched < NPARAM) {
        uint32_t v = set.now.p[touched];
        p = put(s, P_NAME[touched]);
        p = put(p, " ");
        if (touched == P_TUNE) {                /* cents: 64 steps a semitone */
            int32_t c = ((int32_t)v - 64) * 100 / 64;
            if (c > 0) *p++ = '+';
            put_i(p, c);
        } else if (touched == P_SPLIT) put_note(p, v);
        else put_i(p, (int32_t)(v * 100u + 63u) / 127);
    } else {
        p = put(s, touch_text);
        if (touch_text[0] && touched == 100u) {
            uint32_t k;
            for (k = 0; k < 8u; k++)
                if (touch_text == STOP_NAME[k]) put(p, set.now.stops >> k & 1u ? " ON" : " OFF");
        }
    }
}
static void draw_big(const char *s, uint32_t y)
{
    cv_begin(224, 32, C_BLACK);
    {
        const felucca_font_t *f = text_w(&FONT_L, s) <= 224 ? &FONT_L : &FONT_S;   /* (a long name: the small one) */
        cv_text((224 - text_w(f, s)) / 2, f == &FONT_L ? 0 : 8, f, s, C_CREAM);
    }
    cv_blit(WOOD, y);
}

/* ---- the rhythm machine's front: its pads as they lie under the fingers */
static const char *const POP_SHORT[20] = {"WLZ", "SMB", "MMB", "RMB", "TNG", "BOS", "RK1", "RK3", "MR2", "SWG",
                                          "JWZ", "MRG", "CHA", "BEG", "HAB", "SLR", "RK2", "RK4", "MR6", "LSW"};
static void draw_cell(uint32_t i, uint32_t on, const char *t, uint16_t c, uint16_t d, uint32_t bright)   /* a pad and its name */
{
    int32_t x = (int32_t)i * 28;
    cv_rect(x + 2, 0, 24, 16, C_SLOT);
    cv_rect(x + 3, 1, 22, 14, on ? c : d);
    cv_text(x + (28 - text_w(&FONT_S, t)) / 2, 17, &FONT_S, t, on || bright ? C_CREAM : C_LABEL);
}
static const char *const P_ABBR[4] = {"P1", "P2", "P3", "P4"};
static void draw_pop_row(uint32_t row)
{
    uint32_t i;
    cv_begin(224, 33, C_BLACK);
    for (i = 0; i < 8u; i++) {
        uint32_t k = 8u * row + i, on;
        const char *t;
        uint16_t c, d;
        if (k < MP_KEYS) { on = pop.now.keys >> k & 1u; t = POP_SHORT[k + (pop.now.section ? 10u : 0u)]; c = RGB(255, 170, 40); d = RGB(96, 62, 14); }
        else if (k < MP_KEYS + NPOP) { on = pop.preset == k - MP_KEYS; t = P_ABBR[k - MP_KEYS]; c = C_CREAM; d = RGB(84, 80, 64); }
        else if (k == 14u) { on = pop.now.section; t = on ? "B" : "A"; c = RGB(70, 150, 255); d = RGB(24, 50, 96); }
        else { on = 0; t = "TAP"; c = RGB(236, 44, 60); d = C_REDD; }
        draw_cell(i, on, t, c, d, k >= 14u);
    }
    cv_blit(WOOD, 44 + 34 * row);
}
static void draw_pop_lamps(uint32_t s)          /* a lamp a step, the beats brighter; s: the step that sounds + 1 */
{
    uint32_t i, len = box.len ? box.len : 16u, div = box.div ? box.div : 2u;
    cv_begin(224, 10, C_BLACK);
    for (i = 0; i < len; i++) {
        int32_t x = 4 + (int32_t)(i * 216u / len);
        cv_rect(x, i % div ? 3 : 1, 8, i % div ? 4 : 8, i + 1u == s ? C_LED : i % div ? C_SLOT : C_LEDD);
    }
    cv_blit(WOOD, 113);
}
static void draw_run(void)                      /* the bottom line of the rhythm machine and the mixer */
{
    char s[40];
    put(put(put_i(s, pop.now.tempo), " BPM   PLAY: "), pop_on ? "STOP" : "START");
    draw_text_box(WOOD, 224, 224, &FONT_S, s, C_LABEL, 1);
}
static void pop_name(char *s)                   /* the rhythm, "A + B", or how many */
{
    uint32_t k, n = 0;
    char *p = s;
    for (k = 0; k < MP_KEYS; k++) n += pop.now.keys >> k & 1u;
    if (n > 2u) { put(put_i(s, (int32_t)n), " RHYTHMS"); return; }
    for (k = 0; k < MP_KEYS; k++)
        if (pop.now.keys >> k & 1u) {
            if (p != s) p = put(p, " + ");
            p = put(p, mp_rhythm(pop.now.section, k)->name);
        }
}
static void pop_screen(void)
{
    static uint32_t t_touch, shown;
    static rhythm_t last;
    uint32_t k = pop.now.keys | (uint32_t)pop.now.section << 10 | (uint32_t)pop.preset << 11;
    uint32_t lamp = pop_on && box.steps ? (box.steps - 1u) % (box.len ? box.len : 16u) + 1u : 0;
    char s[40];
    if (lamp != pop_lamp || (pop_lamp != ~0u && (box.len != last.tempo || box.div != last.section))) {
        pop_lamp = lamp; last.tempo = box.len; last.section = box.div;
        draw_pop_lamps(lamp);
        return;
    }
    if (k != pop_keys) {
        if (scr_part < 2u) { draw_pop_row(0); scr_part = 2; return; }   /* one row a pass */
        draw_pop_row(1); scr_part = 1; pop_keys = k; shown = 0; return;
    }
    if (touch_n != scr_touch) {                 /* a word about what was touched, then the rhythm's name again */
        scr_touch = touch_n; t_touch = fm1_ms;
        touch_str(s);
        shown = s[0] != 0;
        if (!shown) pop_name(s);
        draw_big(s, 124);
        return;
    }
    if (shown && fm1_ms - t_touch > 1200u) { shown = 0; pop_name(s); draw_big(s, 124); return; }
    for (k = 0; k < 4u; k++)
        if (fad_state(k) != scr_sl[k]) { scr_sl[k] = fad_state(k); draw_slider(k, scr_sl[k], 157); return; }
    k = pop.now.tempo | pop_on << 8;
    if (k != pop_info) { pop_info = k; draw_run(); }
}

static void draw_status(void)
{
    char s[40], *p = put(s, "OCT ");
    if (set.oct > 0) *p++ = '+';
    p = put_i(p, set.oct);
    p = put(p, "  BASS<");
    p = put_note(p, set.now.p[P_SPLIT]);
    p = put(p, "  CH ");
    if (set.ch) put_i(p, set.ch); else put(p, "ALL");
    draw_text_box(WOOD, 222, 224, &FONT_S, s, C_LABEL, 1);
}

/* ---- the lead's front */
static uint32_t lead_row[2] = {~0u, ~0u}, lead_line = ~0u;
static void lead_fresh(void) { lead_row[0] = lead_row[1] = lead_line = ~0u; }
static void draw_lead_row(uint32_t row)
{
    static const char *const T[4] = {"8TH", "8.", "QTR", "TRI"}, *const KY[NKEYS] = {"OFF", "SPL", "LAY", "LEA"};
    uint32_t i;
    cv_begin(224, 33, C_BLACK);
    for (i = 0; i < 8u; i++) {
        if (!row) draw_cell(i, lead.now.sound == i && lead.keys != K_OFF, SOUND[i].abbr, RGB(40, 220, 200), RGB(10, 72, 68), 0);
        else if (i == 0) draw_cell(i, lead_wind, "WND", RGB(170, 200, 255), RGB(40, 50, 84), 0);
        else if (i == 1u) draw_cell(i, 0, T[lead.time & 3u], C_LED, RGB(50, 84, 50), 1);
        else if (i < 6u) draw_cell(i, lead.call == i - 2u, P_ABBR[i - 2u], C_CREAM, RGB(84, 80, 64), 0);
        else if (i == 6u) draw_cell(i, lead.keys != K_OFF, KY[lead.keys], RGB(70, 150, 255), RGB(24, 50, 96), 1);
        else draw_cell(i, 0, "TAP", C_RED, C_REDD, 1);
    }
    cv_blit(WOOD, 44 + 34 * row);
}
static void lead_screen(void)
{
    static uint32_t t_touch, shown;
    uint32_t k = lead.now.sound | (uint32_t)(lead.keys != K_OFF) << 4;
    char s[40], *p;
    if (k != lead_row[0]) { lead_row[0] = k; draw_lead_row(0); return; }
    k = lead_wind | (uint32_t)lead.time << 1 | (uint32_t)lead.call << 4 | (uint32_t)lead.keys << 8;
    if (k != lead_row[1]) { lead_row[1] = k; draw_lead_row(1); return; }
    if (touch_n != scr_touch) {
        scr_touch = touch_n; t_touch = fm1_ms;
        touch_str(s);
        shown = s[0] != 0;
        draw_big(shown ? s : SOUND[lead.now.sound].name, 120);
        return;
    }
    if (shown && fm1_ms - t_touch > 1200u) { shown = 0; draw_big(SOUND[lead.now.sound].name, 120); return; }
    for (k = 0; k < 4u; k++)
        if (fad_state(k) != scr_sl[k]) { scr_sl[k] = fad_state(k); draw_slider(k, scr_sl[k], 157); return; }
    k = pop.now.tempo | (uint32_t)lead.keys << 8 | (uint32_t)lead.split << 12;
    if (k == lead_line) return;
    lead_line = k;
    p = put(put_i(s, pop.now.tempo), " BPM   ");
    if (lead.keys == K_SPLIT) { p = put(p, "LEAD>"); put_note(p, lead.split); }
    else put(p, lead.keys == K_OFF ? "PICK A SOUND" : lead.keys == K_LAYER ? "STRINGS + LEAD" : "LEAD ALONE");
    draw_text_box(WOOD, 224, 224, &FONT_S, s, C_LABEL, 1);
}
static void mix_screen(void)
{
    uint32_t k;
    for (k = 0; k < 4u; k++)
        if (fad_state(k) != scr_sl[k]) { scr_sl[k] = fad_state(k); draw_mixer(k, scr_sl[k]); return; }
    k = pop.now.tempo | pop_on << 8;
    if (k != pop_info) { pop_info = k; draw_run(); }
}
static void screen_draw(void)                   /* at most one part a pass: the main loop stays quick */
{
    uint32_t k, st = (uint32_t)(set.oct + 2) | (uint32_t)set.ch << 4 | (uint32_t)set.now.p[P_SPLIT] << 12;
    char s[40];
    if (!scr_slide && page != scr_page) { scr_fwd = page > scr_page; scr_page = page; scr_slide = 1; }
    if (scr_slide) { slide_step(); return; }
    if (!scr_part) {
        scr_part = 1;
        draw_logo(scr_page == PG_STR ? &LOGO_STR : scr_page == PG_POP ? &LOGO_POP : scr_page == PG_LEAD ? &LOGO_LEAD : &LOGO_MIX, 3);
        if (!scr_page) draw_text_box(WOOD, 42, 240 - 2 * WOOD, &FONT_S, "string ensemble  v" APP_VER, C_LABEL, 1);
        return;
    }
    if (scr_page == PG_POP) { pop_screen(); return; }
    if (scr_page == PG_LEAD) { lead_screen(); return; }
    if (scr_page == PG_MIX) { mix_screen(); return; }
    if (set.now.stops != scr_stops) { scr_stops = set.now.stops; draw_stops(scr_stops); return; }
    for (k = 0; k < 4u; k++)
        if (fad_state(k) != scr_sl[k]) { scr_sl[k] = fad_state(k); draw_slider(k, scr_sl[k], 120); return; }
    if (touch_n != scr_touch) { scr_touch = touch_n; touch_str(s); draw_big(s, 188); return; }
    if (st != scr_status) { scr_status = st; draw_status(); }
}
