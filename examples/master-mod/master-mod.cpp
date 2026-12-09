// master mod v7 — picker + frame function (v5 crash fix)
//
// v3 shipped the picker (master_mod_pick) and a minimal frame RTS stub in
// master-mod.s. v4/v5 moved the frame into C++ and made it do real work: when
// SHIFT is held on the Master page, the DRIVE and RELEASE encoders (blue and
// ochre after the v1 remap) go silent — SHIFT+blue / SHIFT+ochre are already
// neutralised by master_mod_input. The dim is the purely-cosmetic signal of
// that, mirroring what the firmware does on the mixer page when a track is
// muted with SHIFT+T1 / SHIFT+T2.
//
// Mechanism: the master.svg picture carries two extra top-level siblings next
// to the stock textreleaseknob and textdriveknob_... groups:
//   textreleaseknob      (stock, stroke `brown_1_` #8A653C) <-> shift_muted_ochre (stroke `offbrown` #29221D)
//   textdriveknob_...    (stock, stroke blue       #4878A8) <-> shift_muted_blue  (stroke `offblue`  #0E1C26)
// The frame function below toggles their visibility via op1f_show, driven by
// the shift-held flag that master_mod_input writes on every event.
//
// v4.1 note (kept from v5): an earlier v4 wrapped the two stock knob groups
// inside new shift_vivid_* wrappers, which moved them out of the SVG's top
// level and made a non-recursive first_node() lookup inside the firmware miss
// them, crashing in rapidxml (../te-agg/.../rapidxml.hpp:1413). v5 fixed that
// by leaving the stock knob groups at the top level untouched and only adding
// siblings — but v5 still crashed identically. v6 proved why: the v5 frame
// function on top of the v3 picture (no muted siblings, every op1f_node
// returns 0 and op1f_show is skipped) crashed the same, so the crash was
// never in the picture, it was in the frame.
//
// v7 fixes the frame. The v5/v6 frame called op1f_node four times every
// single frame (~60 Hz) on the Master page's document, which corrupts the
// parser's working memory in rapidxml and eventually traps. examples/wink is
// explicit about the right pattern: look up each node once per document, then
// keep the pointer and only re-look when op1f_screen hands back a different
// document (which happens when the firmware rebuilds its screens). This frame
// mirrors wink.cpp exactly.
//
// See examples/master-mod/README-v4-svg.md for the SVG structure expected by
// this frame function and the exact dim colours taken from palette.svg.
//
// Degrades gracefully: if the master.svg picture doesn't carry the muted
// siblings (for instance an older master.svg.make loaded alongside this
// pack), op1f_node returns 0 on each lookup and the frame does nothing — v3
// visual.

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

// The Master page is screen 41 (the number the firmware gives it; stable
// across the OS 1.7.3 bases we support).
enum { MASTER_SCREEN = 41 };

// The vivid blue group is the stock SVG's textdriveknob_... whose id carries
// the long Illustrator-generated suffix. It's the same suffix in stock and
// custom master.svg: preserved by our picture_make copy that keeps that
// stretch of the stock as-is, so hardcoding it is safe.
static const char DRIVE_KNOB_ID[] =
    "textdriveknob_00000161589593119777048110000013153570563992934075_";

// Cached document + node pointers (wink.cpp pattern). Zero-initialised in BSS.
static struct {
    void* document;    // the Master screen's document the nodes were looked for in
    void* vivid_blue;
    void* muted_blue;
    void* vivid_ochre;
    void* muted_ochre;
} master_mod;

// Look up the four knob groups in the Master screen's document, once per
// document. The screen has no document until the firmware has made its
// screens, and the firmware may re-make them: each new document triggers one
// fresh set of lookups, then nothing until the document changes again.
static void look() {
    void* document = op1f_screen(MASTER_SCREEN);
    if (document == master_mod.document) return;  // looked through already
    master_mod.document   = document;             // new document (or none): wipe the old nodes
    master_mod.vivid_blue  = (void*)0;
    master_mod.muted_blue  = (void*)0;
    master_mod.vivid_ochre = (void*)0;
    master_mod.muted_ochre = (void*)0;
    if (!document) return;                        // no screen, or no document yet: nothing to look in
    master_mod.vivid_blue  = op1f_node(document, DRIVE_KNOB_ID);
    master_mod.muted_blue  = op1f_node(document, "shift_muted_blue");
    master_mod.vivid_ochre = op1f_node(document, "textreleaseknob");
    master_mod.muted_ochre = op1f_node(document, "shift_muted_ochre");
}

// Frame function. Runs on the display thread, so op1f_screen / op1f_node /
// op1f_show are allowed (master_mod_input, which runs on the key thread, may
// not touch the firmware at all — that's why the shift flag goes through a
// mutable global).
extern "C" void master_mod_frame(const Op1fFrame*) {
    look();
    int shift = master_mod_shift_held;
    if (master_mod.vivid_blue)  op1f_show(master_mod.vivid_blue,  shift ? 0 : 1);
    if (master_mod.muted_blue)  op1f_show(master_mod.muted_blue,  shift ? 1 : 0);
    if (master_mod.vivid_ochre) op1f_show(master_mod.vivid_ochre, shift ? 0 : 1);
    if (master_mod.muted_ochre) op1f_show(master_mod.muted_ochre, shift ? 1 : 0);
}
