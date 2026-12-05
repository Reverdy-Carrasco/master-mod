// master mod v4 — picker + frame function
//
// v3 shipped the picker (master_mod_pick) and a minimal frame RTS stub in
// master-mod.s. v4 moves the frame into C++ and makes it do real work: when
// SHIFT is held on the Master page, the DRIVE and RELEASE encoders (blue and
// ochre after the v1 remap) go silent — SHIFT+blue / SHIFT+ochre are already
// neutralised by master_mod_input. The dim is the purely-cosmetic signal of
// that, mirroring what the firmware does on the mixer page when a track is
// muted with SHIFT+T1 / SHIFT+T2.
//
// Mechanism: the master.svg picture carries two parallel groups per encoder,
// identical geometry, different stroke colour from the unit's palette.svg:
//   shift_vivid_blue  (stroke `darkblue`   #2B4261) + shift_muted_blue  (stroke `offblue`  #0E1C26)
//   shift_vivid_ochre (stroke `brown_1_`   #8A653C) + shift_muted_ochre (stroke `offbrown` #29221D)
// The frame function below toggles their visibility via op1f_show, driven by
// the shift-held flag that master_mod_input writes on every event.
//
// See examples/master-mod/README-v4-svg.md for the SVG structure expected by
// this frame function and the exact dim colours taken from palette.svg.
//
// Degrades gracefully: if the master.svg picture doesn't carry the groups yet
// (for instance a v4 pack loaded alongside an old master.svg.make), op1f_node
// returns 0 on each lookup and the frame does nothing — v3 visual.

#include "build_m2_card.h"

// Sidechain's signal-flow screen drawer — weak optional import, unchanged from v3.
extern "C" void __attribute__((weak)) op1f_duck_screen(void*) asm("op1f_duck_screen");

// Shift-held flag, written on every event by master_mod_input (master-mod-input.cpp).
extern "C" int master_mod_shift_held;

// Declarations (OP1F_NAMED carries the asm-rename and must be on the declaration,
// not the definition).
extern "C" const char* master_mod_pick(const char*) OP1F_NAMED("master_mod_pick");
extern "C" void        master_mod_frame(const Op1fFrame*) OP1F_NAMED("master_mod_frame");

// Tiny constant-time string equal — pack code can't call strcmp.
static int streq(const char* a, const char* b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

// Picture picker. Called by base every time the firmware asks for a picture.
// Returns the name we serve, or 0 to let another pack (or stock) serve it.
extern "C" const char* master_mod_pick(const char* name) {
    if (!name) return (const char*)0;
    if (streq(name, "master.svg"))     return "master.svg";
    if (streq(name, "signalflow.svg")) {
        if (&op1f_duck_screen != 0) return (const char*)0;  // sidechain present -> let it serve
        return "signalflow.svg";                             // sidechain absent -> serve ours
    }
    return (const char*)0;
}

// Frame function. Runs on the display thread, so op1f_screen / op1f_node /
// op1f_show are allowed (master_mod_input, which runs on the key thread, may
// not touch the firmware at all — that's why the shift flag goes through a
// mutable global).
extern "C" void master_mod_frame(const Op1fFrame*) {
    void* doc = op1f_screen(41);  // the Master page's document; 0 until it exists
    if (!doc) return;

    void* vivid_blue  = op1f_node(doc, "shift_vivid_blue");
    void* muted_blue  = op1f_node(doc, "shift_muted_blue");
    void* vivid_ochre = op1f_node(doc, "shift_vivid_ochre");
    void* muted_ochre = op1f_node(doc, "shift_muted_ochre");

    int shift = master_mod_shift_held;
    if (vivid_blue)  op1f_show(vivid_blue,  shift ? 0 : 1);
    if (muted_blue)  op1f_show(muted_blue,  shift ? 1 : 0);
    if (vivid_ochre) op1f_show(vivid_ochre, shift ? 0 : 1);
    if (muted_ochre) op1f_show(muted_ochre, shift ? 1 : 0);
}
