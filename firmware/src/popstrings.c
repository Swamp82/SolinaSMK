/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Swamp82
 * Vintage37 (it began as Popstrings): a 1970s string ensemble, a rhythm machine, piano, organ and more for the M-VAVE SMK-37 (made for the Elite), on Dinghy's
 * platform (platform.c). Two instruments at a time (rig.h, fronts.h): the strings (str_engine.h), the piano (piano.h), the lead
 * (lead.h), the soundboard (board.h); the Mini Pops (pops.h). The screen str_screen.h; this file is the strings' panel, MIDI
 * and what is kept.
 *
 * The strings' front:
 *
 *   top pads      CONTRABASS  CELLO  VIOLA  VIOLIN  TRUMPET  HORN  MODULATION  PHASER      (red: on)
 *   bottom pads   COLOR  SHARED  presets 1, 2 (hold BT (SAVE) + a preset's pad: store the panel there); 13-16 rig.h's
 *   < >           all six presets
 *   faders        VOLUME BASS   CRESCENDO   SUSTAIN   VOLUME
 *   knobs         K1 MASTER (platform.c)  K2 TUNE  K3 PHASER RATE  K4 TONE  K5 DEPTH  K6 SPEED  K7 REVERB  K8 SPLIT
 *   < >           the preset before, the next one
 *   FX            VINTAGE: a deeper, wider ensemble (lit: on)
 *   FADER BANK    the next front: MINI POPS, INSTRUMENT 1, INSTRUMENT 2, MIXER (fronts.h)
 *   SEQ  PLAY     to the rhythm machine and back; start / stop
 *   ARP  NOTE REPEAT  SCALE  CHORD  PATCH  PARA     the instruments (rig.h)
 *   OCT- OCT+     the keyboard's octave        GLOBE held + OCT- / OCT+: the MIDI channel
 *   GLOBE         the audio interrupt's highest load since the last press, in %
 *   wheels        pitch +-2 semitones, vibrato
 *   MIDI in       notes, bend, wheel, sustain pedal, program 1-6, and the CCs of midi_cc() */
#include <stdint.h>
#ifndef APP_NAME
#define APP_NAME "VINTAGE37"
#endif
static void app_idle(void);
#define LCD_IDLE app_idle                       /* while the screen's DMA runs: MIDI in */
#include "platform.c"
#if !BOARD_SMK37
#error "Vintage37 is for the SMK-37: build with BOARD=smk37"
#endif
#include "smk_wheel.h"

static void note_gate(uint32_t on, uint32_t note, uint32_t vel);
static void midi_cc(uint32_t n, uint32_t v);
static void midi_program(uint32_t n);
static void all_off(void);
#define MIDI_NOTE(on, note, vel) note_gate((on), (note), (vel))
#define MIDI_CC(n, v) midi_cc((n), (v))
#define MIDI_PROGRAM(n) midi_program(n)
#define MIDI_PANIC() all_off()
#include "kit_midi.h"
#include "str_engine.h"

static volatile uint32_t cpu_peak;
static void pop_audio(int32_t *out, uint32_t n);
static void lead_block(int32_t *out, int32_t bend);
static void wind_block(int32_t *out);
static void pno_audio(int32_t *out, uint32_t n, int32_t bend);
static void org_audio(int32_t *out, uint32_t n, int32_t bend);
static void brd_audio(int32_t *out, uint32_t n, int32_t bend);
static uint32_t str_in(void);
static void app_audio(int32_t *out, uint32_t n)
{
    int32_t bend = bend_q12();
    uint32_t i;
#ifndef DINGHY_HOST
    uint32_t t0 = fm1_ticks();
#endif
    static uint32_t str_rest;
    if (str_in() || !eng_quiet) str_rest = 0; else if (str_rest < 1000u) str_rest++;
    if (str_rest < 600u) for (i = 0; i + CTL <= n; i += CTL) eng_block(out + 2u * i, bend);   /* (out of the rack: 3.5 s, then nothing) */
    pno_audio(out, n, bend);
    org_audio(out, n, bend);
    brd_audio(out, n, bend);
    pop_audio(out, n);
    for (i = 0; i + CTL <= n; i += CTL) { lead_block(out + 2u * i, bend); wind_block(out + 2u * i); }
#ifndef DINGHY_HOST                             /* this block's time, % of the 5805 us it plays; the highest since GLOBE */
    t0 = (fm1_ticks() - t0) / (58u * FM1_TICKS_PER_US);
    if (t0 > cpu_peak) cpu_peak = t0;
#endif
}

/* ---- the panel's values */
enum { P_BASS, P_CRESC, P_SUST, P_VOL, P_TUNE, P_RATE, P_TONE, P_DEPTH, P_SPEED, P_REV, P_SPLIT, NPARAM };
static const char *const P_NAME[NPARAM] = {"VOLUME BASS", "CRESCENDO", "SUSTAIN", "VOLUME", "TUNE", "PHASER RATE",
                                           "TONE", "ENS DEPTH", "ENS SPEED", "REVERB", "SPLIT"};
static const char *const STOP_NAME[8] = {"CONTRABASS", "CELLO", "VIOLA", "VIOLIN", "TRUMPET", "HORN", "MODULATION", "PHASER"};
#define NPRESET 6u
enum { F_COLOR = 1, F_VINTAGE = 2 };            /* flags (1.0: COLOR alone, 0 or 1) */
typedef struct { uint8_t stops, flags, shared, p[NPARAM]; } panel_t;   /* (a preset's TUNE and VOLUME are not used) */
#define S(x) (1u << ST_##x)
static const panel_t FACTORY[NPRESET] = {       /* BASS CRE SUS VOL TUN RAT TON DEP SPD REV SPL */
    {S(VIOLA) | S(VIOLIN) | S(MOD), 0, 0,                        {90, 45, 80, 100, 64, 30, 100, 64, 64, 30, 60}},
    {S(CELLO) | S(VIOLA) | S(VIOLIN) | S(MOD) | S(PHASER), 0, 0, {90, 50, 88, 100, 64, 22, 110, 64, 64, 45, 60}},
    {S(VIOLIN) | S(MOD), 0, 0,                                   {90, 60, 92, 100, 64, 30, 110, 70, 60, 60, 60}},
    {S(TRUMPET) | S(HORN) | S(MOD), 0, 0,                        {90, 22, 45, 100, 64, 30, 115, 50, 64, 25, 60}},
    {S(CBASS) | S(CELLO) | S(VIOLA) | S(HORN) | S(MOD), 0, 0,    {100, 40, 75, 100, 64, 30, 80, 64, 64, 35, 60}},
    {S(CBASS) | S(CELLO) | S(VIOLA) | S(VIOLIN) | S(TRUMPET) | S(HORN) | S(MOD) | S(PHASER), 1, 0,
                                                                 {90, 40, 85, 100, 64, 15, 120, 70, 64, 45, 60}},
};
#undef S
#define SET_VER 1u
static struct {                                 /* kept in flash */
    uint8_t ver, ch, pad[2];
    int8_t oct;
    uint8_t preset;                             /* the last one called (NPRESET: none) */
    panel_t now, user[NPRESET];
} set;
static uint32_t dirty, t_change, touched = 255, touch_n;   /* touched: what the bottom line shows (0..: a value; 100+: text) */
static const char *touch_text = "";
static void change(void) { dirty = 1; t_change = fm1_ms; }
static void say(const char *t) { touched = 100; touch_text = t; touch_n++; }

static void panel_apply(void)                   /* the panel -> the engine */
{
    const panel_t *n = &set.now;
    eng.stops = n->stops; eng.color = n->flags & F_COLOR; eng.vintage = n->flags & F_VINTAGE; eng.shared = n->shared;
    eng.vol_bass = n->p[P_BASS]; eng.cresc = n->p[P_CRESC]; eng.sustain = n->p[P_SUST]; eng.vol = n->p[P_VOL];
    eng.rate = n->p[P_RATE]; eng.tone = n->p[P_TONE]; eng.depth = n->p[P_DEPTH]; eng.speed = n->p[P_SPEED];
    eng.reverb = n->p[P_REV]; eng.split = n->p[P_SPLIT];
}
static void param_set(uint32_t p, int32_t v)
{
    set.now.p[p] = (uint8_t)clampi(v, 0, 127);
    touched = p; touch_n++;
    panel_apply();
}
static void stop_set(uint32_t s, uint32_t on)
{
    if (on) set.now.stops |= (uint8_t)(1u << s); else set.now.stops &= (uint8_t)~(1u << s);
    say(STOP_NAME[s]);
    panel_apply();
}
static void flag_set(uint32_t f, uint32_t on, const char *t)
{
    if (on) set.now.flags |= (uint8_t)f; else set.now.flags &= (uint8_t)~f;
    if (f == F_VINTAGE && on) set.now.stops |= 1u << ST_MOD;   /* (it is the ensemble's: without it nothing to hear) */
    panel_apply();
    say(t);
}
static void color_set(uint32_t on) { flag_set(F_COLOR, on, on ? "COLOR ON" : "COLOR OFF"); }
static void vintage_set(uint32_t on) { flag_set(F_VINTAGE, on, on ? "VINTAGE ON" : "VINTAGE OFF"); }
static void preset_load(uint32_t i)
{
    uint8_t tune = set.now.p[P_TUNE], vol = set.now.p[P_VOL];
    static const char *const N[NPRESET] = {"PRESET 1", "PRESET 2", "PRESET 3", "PRESET 4", "PRESET 5", "PRESET 6"};
    if (i >= NPRESET) return;
    set.now = set.user[i];
    set.now.p[P_TUNE] = tune; set.now.p[P_VOL] = vol;
    set.preset = (uint8_t)i;
    panel_apply();
    say(N[i]);
    change();
}

static void midi_cc(uint32_t n, uint32_t v)
{
    if (n >= 102u && n <= 109u) stop_set(n - 102u, v >= 64u);   /* the stops, left to right */
    else if (n == 110u) color_set(v >= 64u);
    else if (n == 111u) { set.now.shared = v >= 64u; panel_apply(); }
    else if (n == 112u) vintage_set(v >= 64u);
    else switch (n) {
    case 70: param_set(P_BASS, (int32_t)v); break;
    case 73: param_set(P_CRESC, (int32_t)v); break;
    case 72: param_set(P_SUST, (int32_t)v); break;
    case 74: param_set(P_TONE, (int32_t)v); break;
    case 91: param_set(P_REV, (int32_t)v); break;
    case 93: param_set(P_DEPTH, (int32_t)v); break;
    case 94: param_set(P_SPEED, (int32_t)v); break;
    case 95: param_set(P_RATE, (int32_t)v); break;
    default: return;
    }
}
static void midi_program(uint32_t n) { preset_load(n); }

static void set_load(void)
{
    uint32_t i, k;
    if (settings_load(&set, sizeof set) || set.ver != SET_VER) {
        for (i = 0; i < NPRESET; i++) set.user[i] = FACTORY[i];
        set.now = FACTORY[0];
        set.ver = SET_VER; set.ch = 0; set.oct = 0; set.preset = 0;
    }
    if (set.ch > 16u) set.ch = 0;
    if (set.preset >= NPRESET) set.preset = 0;
    if (set.oct < -2 || set.oct > 2) set.oct = 0;
    for (k = 0; k < NPARAM; k++) if (set.now.p[k] > 127u) set.now.p[k] = 64;
}

static char *put(char *p, const char *a) { while (*a) *p++ = *a++; *p = 0; return p; }
static char *put_i(char *p, int32_t v)
{
    char b[10];
    uint32_t n = 0, u = v < 0 ? (uint32_t)-v : (uint32_t)v;
    if (v < 0) *p++ = '-';
    do { b[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}
static char *put_note(char *p, uint32_t n)
{
    static const char *const NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    p = put(p, NAME[n % 12u]);
    return put_i(p, (int32_t)(n / 12u) - 1);
}

#include "pops.h"
#include "rig.h"
#include "lead.h"
#include "amp.h"
#include "piano.h"
#include "organ.h"
#include "board.h"
#include "fronts.h"
static uint32_t str_in(void) { return rig_has(I_STR); }
#include "str_screen.h"

static uint32_t idle_ok;
static void app_idle(void) { if (idle_ok) midi_poll(1); }

/* ---- the pads: hardware 0..7 the top row, 8..15 the bottom row */
static void pad_hit(uint32_t pad)
{
    if (pad < 8u) { stop_set(pad, !(set.now.stops >> pad & 1u)); change(); }
    else if (pad == 8u) { color_set(!(set.now.flags & F_COLOR)); change(); }
    else if (pad == 9u) { set.now.shared ^= 1u; panel_apply(); say(set.now.shared ? "ENV SHARED" : "ENV PER KEY"); change(); }
    else if (fm1_in.buttons >> BTN_SAVE & 1u) {
        set.user[pad - 10u] = set.now;
        set.preset = (uint8_t)(pad - 10u);
        say("STORED");
        change();
    } else preset_load(pad - 10u);
}
static void pads_show(void)
{
    uint32_t k, sv = fm1_in.buttons >> BTN_SAVE & 1u;
    if (page == PG_MIX || mode != I_STR) {
        if (page == PG_MIX) for (k = 0; k < 12u; k++) padled_set(k, 0, 0, 0); else if (mode == FR_POP) pop_pads_show(); else if (mode == I_LEAD) lead_pads_show();
        else if (mode == I_PNO) pno_pads_show(); else if (mode == I_ORG) org_pads_show(); else if (mode == I_BRD) brd_pads_show();
        else for (k = 0; k < 16u; k++) padled_set(k, 0, 0, 0);   /* (an empty slot) */
        pads_global_show(); padled_flush(); return;
    }
    for (k = 0; k < 8u; k++) {
        if (set.now.stops >> k & 1u) padled_set(k, 160, 6, 0); else padled_set(k, 8, 0, 0);
    }
    padled_set(8, set.now.flags & F_COLOR ? 130 : 6, set.now.flags & F_COLOR ? 60 : 3, 0);
    padled_set(9, set.now.shared ? 130 : 6, set.now.shared ? 60 : 3, 0);
    for (k = 0; k < NPRESET; k++) {
        if (sv) padled_set(10u + k, 0, 90, 0);
        else if (k == set.preset) padled_set(10u + k, 90, 80, 60);
        else padled_set(10u + k, 5, 4, 3);
    }
    pads_global_show();
    padled_flush();
}

#define KEY0 53                                 /* fm1_in.notes bit 0: F3 (the keybed's key 5) */
static uint32_t mod_wheel(uint32_t raw)         /* up reads lower; its travel is learned as it moves (as OrGigs, OberVave) */
{
    static int32_t lo = 485, hi = 615;
    int32_t r = (int32_t)raw;
    if (r < lo) lo = r;
    if (r > hi) hi = r;
    return (uint32_t)clampi((hi - 12 - r) * 127 / (hi - lo - 12), 0, 127);
}

static void app_main(void)
{
    static const uint8_t ENC_P[7] = {P_TUNE, P_RATE, P_TONE, P_DEPTH, P_SPEED, P_REV, P_SPLIT};   /* K2 .. K8 */
    uint32_t prev = 0, k, fad_ok = 0, quiet_at = 0, wheel_v = 0;
    uint8_t held[27] = {0}, ext_note[FM1_NKEY] = {0};
    smk_pw_t wheel = {0};
    smk_pad_events = 1;
    set_load();
    pop_load();
    lead_load();
    rig_load();
    page_to(PG_I1 + rig.cur);
    midi_ch = set.ch;
    panel_apply();
    screen_init();

    for (;;) {
        uint32_t keys, down, up, rel, b;
        int32_t e, base;
        platform_poll();

        /* the keys (one stops the note it started: the octave may change meanwhile) */
        base = KEY0 + 12 * set.oct;
        keys = fm1_in.notes;
        down = keys & ~prev; up = prev & ~keys; prev = keys;
        for (k = 0; k < 27u; k++) {
            if (down >> k & 1u) { held[k] = (uint8_t)(base + (int32_t)k); if (!split_grab(held[k])) key_note(1, held[k], fm1_in.key_vel[SMK_KEY_F3 + k]); }
            if (up >> k & 1u) key_note(0, held[k], 0);
        }
        while ((e = smk_extkey_take()) >= 0) {  /* the keys outside the middle 27: key << 8 | velocity */
            uint32_t key = (uint32_t)e >> 8, vel = (uint32_t)e & 0x7Fu;
            if (key >= FM1_NKEY) continue;
            if (vel) { ext_note[key] = (uint8_t)(base + (int32_t)key - (int32_t)SMK_KEY_F3); if (!split_grab(ext_note[key])) key_note(1, ext_note[key], vel); }
            else if (ext_note[key]) { key_note(0, ext_note[key], 0); ext_note[key] = 0; }
        }
        while ((e = smk_pad_take()) >= 0)
        {
            uint32_t pad = (uint32_t)e >> 8 & 15u, vel = (uint32_t)e & 0x7Fu;
            if (pad_global(pad, vel) || page == PG_MIX) continue;
            if (mode == FR_POP) pop_pad(pad, vel);
            else if (vel) {
                if (mode == I_LEAD) lead_pad(pad); else if (mode == I_PNO) pno_pad(pad); else if (mode == I_ORG) org_pad(pad);
                else if (mode == I_BRD) brd_pad(pad, vel); else if (mode == I_STR) pad_hit(pad);
            }
        }

        /* faders: where they stand at power-on, then when they move (a preset's values stay until then) */
        if (fm1_in.frames >= 300u) {
            for (k = 0; k < 4u; k++) {
                int32_t v = fm1_in.fader[k], d = v - fad_at[k];
                if (fad_ok && d > -2 && d < 2 && !(d && (v == 0 || v == 127))) continue;
                if (!fad_ok) { fad_at[k] = (uint8_t)v; fad_on[k] = 1; fad_set(k, (uint32_t)v); }
                else fad_move(k, (uint32_t)v);
            }
            if (!fad_ok) say("READY");
            fad_ok = 1;
            wheel_v = mod_wheel(fm1_in.wheel[1]);
            {                                   /* the wheels: every instrument's */
                int32_t pw = smk_pw_bend(&wheel, fm1_in.wheel[0], fm1_ms), tune = ((int32_t)set.now.p[P_TUNE] - 64) * 64;   /* +-1 semitone */
                l_bend = pw;
                eng.pitch = pw + tune;
            }
#ifndef DINGHY_HOST
            {                                   /* a sustain pedal, either polarity: away from where it rests at power-on */
                static uint32_t pedal_rest = 0xFFFFu, pedal_down;
                uint32_t r = fm1_in.pedal, d;
                if (pedal_rest == 0xFFFFu) { if (fm1_ms > 1500u) pedal_rest = r; }
                else {
                    d = r > pedal_rest ? r - pedal_rest : pedal_rest - r;
                    d = pedal_down ? d > 250u : d > 400u;
                    if (d != pedal_down) { pedal_down = d; mk_pedal(d); }
                }
            }
#endif
        }
        k = wheel_v > midi_mod ? wheel_v : midi_mod;
        l_wheel = k;
        eng.wheel = (uint8_t)k;

        for (k = 0; k < 7u; k++)                /* K2 .. K8 */
            if ((e = fm1_enc_take(ENC_SELECT + k)) != 0 && mode != I_STR) {
                if (mode == FR_POP) pop_knob(k, e); else if (mode == I_LEAD) lead_knob(k, e);
                else if (mode == I_PNO) pno_knob(k, e); else if (mode == I_ORG) org_knob(k, e); else if (mode == I_BRD) brd_knob(k, e);
            }
            else if (e) {
                uint32_t p = ENC_P[k];
                int32_t v = set.now.p[p] + e * (p == P_TUNE || p == P_SPLIT ? 1 : 3);
                param_set(p, p == P_SPLIT ? clampi(v, 24, 96) : v);
                change();
            }

        b = fm1_input_edges(&rel);
        if (b & (1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP)) {
            int32_t d = b & (1u << BTN_OCT_UP) ? 1 : -1;
            if (fm1_in.buttons >> BTN_GLO & 1u) {
                mk_panic();                     /* (a note held on the old channel would stay) */
                set.ch = (uint8_t)clampi(set.ch + d, 0, 16); midi_ch = set.ch;
            } else set.oct = (int8_t)clampi(set.oct + d, -2, 2);
            touch_n++;
            change();
        }
        (void)rel;
        if (b & (1u << BTN_SEQ)) page_to(page == PG_POP ? PG_I1 + rig.cur : PG_POP);
        for (k = 0; k < NINST; k++) if (b & (1u << INST_BTN[k])) inst_pick(k);
        if (b & (1u << BTN_FADER_BANK)) page_to((page + 1u) % NPAGE);
        if (b & (1u << BTN_KNOB_BANK)) help_press();   /* the screen: what the knobs do, then the pads */
        if (b & (1u << BTN_PLAY)) pop_run(!pop_on);
        if (b & (1u << BTN_LEFT)) preset_load(set.preset ? set.preset - 1u : NPRESET - 1u);   /* (round the ends) */
        if (b & (1u << BTN_RIGHT)) preset_load(set.preset + 1u < NPRESET ? set.preset + 1u : 0u);
        if (b & (1u << BTN_FX)) { vintage_set(!(set.now.flags & F_VINTAGE)); change(); }
        if (b & (1u << BTN_GLO)) {
            static char t[16];
            put_i(put(t, "CPU % "), (int32_t)cpu_peak);
            cpu_peak = 0;
            say(t);
        }
        midi_poll(0);

        fm1_led_key(BTN_OCT_DOWN, set.oct < 0);
        fm1_led_key(BTN_OCT_UP, set.oct > 0);
        fm1_led_key(BTN_SAVE, fm1_in.buttons >> BTN_SAVE & 1u);
        fm1_led_key(BTN_GLO, fm1_in.buttons >> BTN_GLO & 1u);
        fm1_led_key(BTN_LEFT, fm1_in.buttons >> BTN_LEFT & 1u);
        fm1_led_key(BTN_RIGHT, fm1_in.buttons >> BTN_RIGHT & 1u);
        fm1_led_key(BTN_FX, (set.now.flags & F_VINTAGE) != 0);
        fm1_led_key(BTN_SEQ, page == PG_POP);
        fm1_led_key(BTN_FADER_BANK, page == PG_MIX);
        fm1_led_key(BTN_KNOB_BANK, help_pg != 0);
        fm1_led_key(BTN_PLAY, pop_on != 0);
        for (k = 0; k < NINST; k++) fm1_led_key(INST_BTN[k], rig_has(k));
        pads_show();
        idle_ok = 1;
        screen_draw();
        idle_ok = 0;

        org_build();                            /* (the organ's wave, when it changed) */
        if (!eng_quiet) quiet_at = fm1_ms;      /* an erase stalls the sound: save 3 s after the last one, silent */
        if (pop_on) quiet_at = fm1_ms;
        if (lead_wind || l_gate || ls.rest < 40000u || pno_busy() || org_busy() || brd_busy()) quiet_at = fm1_ms;   /* (the echo rings) */
        if (rig_dirty && !pop_on && eng_quiet && fm1_ms - quiet_at > 3000u && fm1_ms - rig_t > 3000u) rig_save();
        else if (lead_dirty && !pop_on && eng_quiet && fm1_ms - quiet_at > 3000u && fm1_ms - lead_t > 3000u) lead_save();
        else if (pop_dirty && !pop_on && eng_quiet && fm1_ms - quiet_at > 3000u && fm1_ms - pop_t > 3000u) pop_save();
        else if (dirty && !pop_on && eng_quiet && fm1_ms - quiet_at > 3000u && fm1_ms - t_change > 3000u) {
            settings_save(&set, sizeof set);
            dirty = 0;
        }
    }
}
