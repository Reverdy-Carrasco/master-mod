// Made for OS 1.7.3: every address below is 1.7.3's.
// master mod v3: the Master page's encoder clicks, through level 2 of the base (an input function). The pack
// changes no place of the firmware for them: the base offers every key and knob event to master_mod_input before
// the mixer's own code sees it.
//
// On the mixer's Master page (screen 41, the mixer's page word at 3), a knob's click (keys 54 to 57, blue to red):
//   gray: L to its default, or back to the value it had when it was last set to its default;
//   red: the same for R;
//   blue: the same for DRIVE;
//   ochre: the three at once. When all three stand at their defaults, all three come back; otherwise all three are
//     kept and set to their defaults. RELEASE is never touched;
//   shift + gray or shift + red: L or R as above, then the other one does the same when it is not in the same state
//     (at its default or not), so the two end together;
//   shift + blue or shift + ochre: nothing.
// After the v1 remap blue is DRIVE, ochre RELEASE, gray L and red R. Every other key, every turn and every click on
// another page or screen goes on as it always did.
//
// The values are words of the form value << 16 at 0x11b01e8c (L, R, DRIVE, RELEASE). While the mixer edits its
// other set of values (one of the two bytes at 0x849a8994 is not 0) the encoder turns write the set at 0x849a8a68,
// and so does this. Defaults: L and R 32767 (99 on the screen), DRIVE 8192 (0 on the screen).
//
// It runs on the thread that handles keys: it reads and writes a few words, calls nothing and writes no line.

#include "build_m2_card.h"

typedef int i32;
typedef unsigned int u32;

enum { MODE_MIXER = 3, SCREEN_MASTER = 41, PAGE_MASTER = 3, KEY_CLICK_FIRST = 54, KNOBS = 4 };
enum { KNOB_BLUE = 0, KNOB_OCHRE = 1, KNOB_GRAY = 2, KNOB_RED = 3 };
enum { L = 0, R = 1, DRIVE = 2 };

static const i32 DEFAULT_LR = 0x7fff0000;
static const i32 DEFAULT_DRIVE = 0x20000000;

#define MIXER_PAGE (*(volatile const i32*)0x849a89b4u)               // 0 levels, 1 EQ, 2 effect, 3 Master
#define OTHER_SET_A (*(volatile const unsigned char*)0x849a8994u)
#define OTHER_SET_B (*(volatile const unsigned char*)0x849a8995u)
#define MASTER_VALUES ((volatile i32*)0x11b01e8cu)
#define OTHER_VALUES ((volatile i32*)0x849a8a68u)

// The values kept by the last click that set each to its default (the fourth word is unused). They start at the
// defaults, so a first click on a value at its default leaves it there. RAM only, like the EQ page's.
extern "C" i32 master_mod_click_saved[4];
i32 master_mod_click_saved[4] = { DEFAULT_LR, DEFAULT_LR, DEFAULT_DRIVE, 0 };

// Shift-held tracker, written on every event received here and read by master_mod_frame
// (see master-mod.cpp). The frame function uses it to dim the DRIVE and RELEASE visuals
// when SHIFT is held — a purely cosmetic signal that SHIFT+blue / SHIFT+ochre are inert.
// A plain mutable global like master_mod_click_saved; RAM only.
extern "C" int master_mod_shift_held;
int master_mod_shift_held = 0;

static void toggle(volatile i32* v, int i, i32 def) {
    i32 now = v[i];
    if (now == def) {
        v[i] = master_mod_click_saved[i];
    } else {
        master_mod_click_saved[i] = now;
        v[i] = def;
    }
}

static void toggle_three(volatile i32* v) {
    if (v[L] == DEFAULT_LR && v[R] == DEFAULT_LR && v[DRIVE] == DEFAULT_DRIVE) {
        v[L] = master_mod_click_saved[L];
        v[R] = master_mod_click_saved[R];
        v[DRIVE] = master_mod_click_saved[DRIVE];
    } else {
        master_mod_click_saved[L] = v[L];
        master_mod_click_saved[R] = v[R];
        master_mod_click_saved[DRIVE] = v[DRIVE];
        v[L] = DEFAULT_LR;
        v[R] = DEFAULT_LR;
        v[DRIVE] = DEFAULT_DRIVE;
    }
}

// After L or R was toggled: the other one follows when the two are not in the same state.
static void follow(volatile i32* v, int other) {
    if ((v[L] == DEFAULT_LR) != (v[R] == DEFAULT_LR)) toggle(v, other, DEFAULT_LR);
}

extern "C" int master_mod_input(const Op1fInput* e) OP1F_NAMED("master_mod_input");

extern "C" int master_mod_input(const Op1fInput* e) {
    // Track shift on EVERY event the base hands us, before any filter.
    // Same disjunction as the body's local `shift` test below: e->shift reflects
    // the current held state on most events, and OP1F_DOWN_SHIFT is the one
    // edge case where shift goes high with this very event.
    master_mod_shift_held = (e->what == (u32)OP1F_DOWN_SHIFT || e->shift != 0) ? 1 : 0;

    if (e->key < (u32)KEY_CLICK_FIRST || e->key >= (u32)(KEY_CLICK_FIRST + KNOBS)) return 0;   // a turn's key is 0..3
    if (e->what == (u32)OP1F_UP) return 1;            // the up of a click whose down this pack took
    if (e->what != (u32)OP1F_DOWN && e->what != (u32)OP1F_DOWN_SHIFT) return 0;
    if (e->mode != (u32)MODE_MIXER || e->screen != (u32)SCREEN_MASTER || MIXER_PAGE != PAGE_MASTER) return 0;
    int shift = e->what == (u32)OP1F_DOWN_SHIFT || e->shift != 0;
    volatile i32* v = (OTHER_SET_A != 0 || OTHER_SET_B != 0) ? OTHER_VALUES : MASTER_VALUES;
    switch (e->key - (u32)KEY_CLICK_FIRST) {
    case KNOB_BLUE:
        if (!shift) toggle(v, DRIVE, DEFAULT_DRIVE);
        return 1;
    case KNOB_OCHRE:
        if (!shift) toggle_three(v);
        return 1;
    case KNOB_GRAY:
        toggle(v, L, DEFAULT_LR);
        if (shift) follow(v, R);
        return 1;
    case KNOB_RED:
        toggle(v, R, DEFAULT_LR);
        if (shift) follow(v, L);
        return 1;
    }
    return 0;
}
