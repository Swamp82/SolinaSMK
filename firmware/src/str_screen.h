/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * Strings-37 - the screen: the instrument's front. Black, wooden ends, eight red switches with a light above each, four
 * sliders, what was touched last in big letters, the octave / split / channel below. Redraws only what changed. */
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
static uint8_t scr_sl[4] = {255, 255, 255, 255};

static void draw_logo(int32_t y)                /* cream, its edges towards black */
{
    uint32_t i;
    cv_begin(LOGO_W, LOGO_H, C_BLACK);
    for (i = 0; i < LOGO_W * LOGO_H; i++) {
        uint32_t a = i & 1u ? LOGO[i >> 1] & 15u : LOGO[i >> 1] >> 4;
        if (a) cv_pset((int32_t)(i % LOGO_W), (int32_t)(i / LOGO_W), RGB(236u * a / 15u, 226u * a / 15u, 180u * a / 15u));
    }
    cv_blit((240u - LOGO_W) / 2u, (uint32_t)y);
}

static void screen_init(void)
{
    uint32_t i;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    for (i = 0; i < WOOD; i++) {                /* the grain */
        uint16_t c = i % 3u == 1u ? RGB(128, 70, 34) : i % 3u == 2u ? RGB(158, 92, 46) : RGB(144, 80, 40);
        lcd_fill(i, 0, 1, 240, c);
        lcd_fill(239u - i, 0, 1, 240, c);
    }
    draw_logo(3);
    draw_text_box(WOOD, 42, 240 - 2 * WOOD, &FONT_S, "string ensemble  v" APP_VER, C_LABEL, 1);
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

static void draw_slider(uint32_t i, uint32_t v)   /* two rows of two */
{
    static const char *const N[4] = {"BASS", "CRESCENDO", "SUSTAIN", "VOLUME"};
    int32_t x = (int32_t)v * 82 / 127;
    cv_begin(104, 34, C_BLACK);
    cv_rect(4, 7, 96, 4, C_SLOT);
    cv_rect(4 + x, 0, 14, 18, C_REDD);
    cv_rect(5 + x, 1, 12, 15, C_RED);
    cv_rect(10 + x, 1, 2, 15, C_CREAM);
    cv_text((104 - text_w(&FONT_S, N[i])) / 2, 18, &FONT_S, N[i], C_LABEL);
    cv_blit(i & 1u ? 124 : 12, i < 2u ? 120 : 154);
}

static char *put_note(char *p, uint32_t n)
{
    static const char *const NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    p = put(p, NAME[n % 12u]);
    return put_i(p, (int32_t)(n / 12u) - 1);
}

static void draw_touch(void)
{
    char s[32], *p;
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
    cv_begin(224, 32, C_BLACK);
    {
        const felucca_font_t *f = text_w(&FONT_L, s) <= 224 ? &FONT_L : &FONT_S;   /* (a long name: the small one) */
        cv_text((224 - text_w(f, s)) / 2, f == &FONT_L ? 0 : 8, f, s, C_CREAM);
    }
    cv_blit(WOOD, 188);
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

static void screen_draw(void)                   /* at most one part a pass: the main loop stays quick */
{
    uint32_t k, st = (uint32_t)(set.oct + 2) | (uint32_t)set.ch << 4 | (uint32_t)set.now.p[P_SPLIT] << 12;
    if (set.now.stops != scr_stops) { scr_stops = set.now.stops; draw_stops(scr_stops); return; }
    for (k = 0; k < 4u; k++)
        if (set.now.p[k] != scr_sl[k]) { scr_sl[k] = set.now.p[k]; draw_slider(k, scr_sl[k]); return; }
    if (touch_n != scr_touch) { scr_touch = touch_n; draw_touch(); return; }
    if (st != scr_status) { scr_status = st; draw_status(); }
}
