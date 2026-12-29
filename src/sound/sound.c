/* The tunes and the effects, on the three AY chips. In main memory: the frame
 * interrupt plays them, so the game goes on.
 *
 * A tune of the original is a list of pairs: a note for the next of its 4 voices, and
 * how many ticks of 14.07 ms until the next pair. A voice is a pulse that gets
 * narrower with time, down from 1/8 of the period, so here its volume goes down. The
 * first chip and a voice of the second have the notes, and what is left of the second
 * has an echo of them. The third chip has the effects. */
#include <z80.h>
#include "game.h"

#define TUNES        0xBC37             /* the original's table of addresses: 5 words */
#define TUNE_LONGEST 26
#define TICKS        91                 /* 64 * (20 ms / 14.07 ms) */
#define ECHO_AFTER   7                  /* in 1/50 s */
#define VOICES       6                  /* the last two are the echo */

typedef struct {
    uint16_t period;
    uint8_t wide, was;                  /* the pulse now, and when it began. 0: silent */
    uint8_t ticks;                      /* to the next step of 4 */
    uint8_t late;                       /* an echo waits */
} voice_t;

uint8_t tunes_on;
static voice_t voices[VOICES];
static uint8_t tunes[5][TUNE_LONGEST];
static const uint8_t *tune;
static uint8_t voice_next, echo_next, tune_wait, tick_part;
static uint8_t effect, effect_time, effect_rnd;
static uint8_t buzz;

/* 2 * log2: two volumes of the chip for each half. */
static const uint8_t loud[33] = {
    0, 0, 2, 3, 4, 5, 5, 6, 6, 6, 7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 9, 9, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 10 };

static void ay(uint8_t r, uint8_t v)
{
    z80_outp(0xFFFD, r);
    z80_outp(0xBFFD, v);
}
static void chip(uint8_t n) { z80_outp(0xFFFD, 0xFF - n); }

static void quiet(void)
{
    uint8_t c, r;

    for (c = 0; c != 3; ++c) {
        chip(c);
        ay(7, 0x38);
        for (r = 8; r != 11; ++r)
            ay(r, 0);
    }
    for (c = 0; c != VOICES; ++c)
        voices[c].wide = 0;
    tune = 0;
    effect = 0;
}

void sound_start(void)
{
    uint16_t at[5];
    uint8_t n;

    orig_copy(at, TUNES, sizeof at);
    for (n = 0; n != 5; ++n)
        orig_copy(tunes[n], at[n], TUNE_LONGEST);
    ZXN_WRITE_REG(0x08, ZXN_READ_REG(0x08) | 0x02);     /* three chips */
    tunes_on = 1;
    __asm__("di");
    quiet();
    __asm__("ei");
}

void sound_stop(void)
{
    __asm__("di");
    quiet();
    __asm__("ei");
}

void tune_play(uint8_t n)
{
    if (!tunes_on)
        return;
    __asm__("di");
    tune = tunes[n];
    voice_next = tune_wait = tick_part = 0;
    __asm__("ei");
}

void sound_play(uint8_t n)
{
    static const uint8_t time[4] = { 0, 8, 15, 6 };

    __asm__("di");
    effect = n;
    effect_time = time[n];
    __asm__("ei");
}

static void begin_note(voice_t *v, uint8_t note)
{
    v->period = ((uint16_t)note * 153) >> 6;
    v->wide = v->was = note >> 3;
    v->ticks = 4;
}

static void tune_tick(void)
{
    uint8_t n, note;
    voice_t *v = voices;

    for (n = VOICES; n; --n, ++v)
        if (v->wide > 1 && !v->late && !--v->ticks) {
            v->ticks = 4;
            --v->wide;
        } else if (v->wide == 1 && !tune && !--v->ticks)
            v->wide = 0;
    if (!tune)
        return;
    if (tune_wait && --tune_wait)
        return;
    note = *tune++;
    if (note == 0xFF) {
        tune = 0;
        return;
    }
    begin_note(voices + voice_next, note);
    begin_note(voices + 4 + echo_next, note);
    voices[4 + echo_next].late = ECHO_AFTER;
    voices[4 + echo_next].period += 1;
    echo_next ^= 1;
    voice_next = (voice_next + 1) & 3;
    tune_wait = *tune++;
}

static void voices_out(void)
{
    uint8_t n, c = 0, down;
    voice_t *v = voices;

    chip(0);
    for (n = 0; n != VOICES; ++n, ++v, ++c) {
        if (n == 3) {
            chip(1);
            c = 0;
        }
        if (v->late) {
            --v->late;
            continue;
        }
        if (!v->wide) {
            ay(8 + c, 0);
            continue;
        }
        ay(c << 1, (uint8_t)v->period);
        ay((c << 1) + 1, (uint8_t)(v->period >> 8));
        down = loud[v->was] - loud[v->wide] + (n > 3 ? 5 : 0);
        ay(8 + c, down >= 13 ? 1 : 14 - down);
    }
}

/* Channel A has the effect, and C the noise of the scanner. */
static void effects_out(void)
{
    uint8_t mixer = 0x38, volume = 0;
    uint16_t period = 0;

    chip(2);
    if (effect) {
        --effect_time;
        switch (effect) {
        case SND_TURN:                  /* a rumble that grows */
            effect_rnd = effect_rnd * 5 + 41;
            period = 250 + ((uint16_t)effect_rnd << 1);
            volume = 14 - (effect_time >> 1);
            mixer = 0x30;
            break;
        case SND_MEANIE:                /* six knocks */
            period = 420;
            volume = effect_time % 5 == 4 ? 14 : effect_time % 5 == 2 ? 12 : 0;
            mixer = 0x30;
            break;
        default:                        /* a short high tone */
            period = 47;
            volume = effect_time == 5 ? 15 : 5 + (effect_time << 1);
        }
        if (!effect_time)
            effect = 0;
    }
    ay(0, (uint8_t)period);
    ay(1, (uint8_t)(period >> 8));
    ay(6, 31);
    ay(8, volume);
    if (watch) {
        buzz += 2;
        volume = buzz & 0x80 ? 0 - buzz : buzz;     /* 0 to 128 and back */
        ay(4, 0x54);
        ay(5, watch & SEES_BASE ? 4 : 8);
        ay(10, 7 + (volume >> 5));
    } else
        ay(10, 0);
    ay(7, mixer);
}

void sound_tick(void)
{
    uint8_t part_ = tick_part + (TICKS - 64);

    tune_tick();
    if (part_ >= 64) {
        part_ -= 64;
        tune_tick();
    }
    tick_part = part_;
    voices_out();
    effects_out();
}
