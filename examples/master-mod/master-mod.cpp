// Made for OS 1.7.3: every address below is 1.7.3's.
// master mod v8: the colours that follow the encoder remap, set while the unit runs. Display thread only.
//
// 1. The Master page: while shift is held, DRIVE's digits (blue) and RELEASE's (ochre) go dark, because shift with
//    the blue or the ochre encoder does nothing there. The two dark colours are the firmware's own words for a muted
//    track 1 and 2 on the mixer page, written where that page writes them: the paint of the label.
// 2. The signal-flow page (shift + mixer): the master's two faders and their digits take the colours of the encoders
//    that now turn them, grey for L and red for R. The pack carries no signalflow.svg: it changes the paints of the
//    picture that was loaded, the unit's own or another pack's (sidechain, 8 tracks), so nobody has to give way.
//    A paint is changed only while it holds the unit's own blue or ochre.
//
// Labels are reached through the screen objects: the firmware puts a label in the place of its part of the picture,
// and the part's id finds nothing from then on.

#include "build_m2_card.h"

typedef unsigned int u32;
typedef unsigned char u8;

enum { SCREEN_MASTER = 41, SCREEN_FLOW = 57 };
enum {
    SCREEN_DOCUMENT = 0x04,                         // every screen: its document, 0 until it is loaded
    MASTER_DRIVE = 0x24, MASTER_RELEASE = 0x28,     // the Master screen's labels
    FLOW_PILL_L = 0x118, FLOW_PILL_R = 0x11c,        // the signal-flow screen's groups master_l and master_r
    FLOW_DIGITS_L = 0x120, FLOW_DIGITS_R = 0x124,   // and its labels lev_l and lev_r
    LABEL_PAINT = 0x74,                             // a label's colour, a word
    NODE_CHILDREN = 0x48, NODE_CHILDREN_END = 0x4c,  // a group's parts, from and to
    PATH_FILL = 0x70                                // a path's fill by its number, a half word; 0 for none
};

#define STOCK_SCREENS ((u8** (*)())0x8fc261fcu)                 // the screens by their numbers
#define STOCK_FILL_OF ((u32* (*)(void*, void*))0x8fc25ee4u)     // (screen, part): the word of the part's fill. It stops the
                                                                // unit for a part with no fill of its own: ask has_fill first
#define PATH_KIND 0x11802a8cu                                   // the first word of a part that is a path
#define MUTED_BLUE (*(const u32*)0x84c96ad8u)                   // the palette's colour of a muted track 1
#define MUTED_OCHRE (*(const u32*)0x84c96ae4u)                  // and of a muted track 2

// A colour word: red in the lowest byte. The top byte is not a colour and is kept.
#define RGB(r, g, b) ((u32)(r) | (u32)(g) << 8 | (u32)(b) << 16)
enum { COLOUR = 0x00ffffff };
static const u32 BLUE = RGB(0x3c, 0x60, 0x87), OCHRE = RGB(0x8a, 0x65, 0x3c);
static const u32 GREY = RGB(0x5b, 0x66, 0x70), RED = RGB(0xe5, 0x28, 0x17);

static u8* word_at(u8* object, int offset) { return *(u8**)(object + offset); }

static struct {
    void* document;                  // the Master document the two colours were read in
    u32 blue, ochre;                 // the digits' own colours
    int dark;
    void* flow;                      // the signal-flow document already repainted
} state;

static void set(u32* paint, u32 colour) { *paint = (*paint & ~(u32)COLOUR) | (colour & COLOUR); }

static void repaint(u32* paint, u32 from, u32 to) {
    if (paint != 0 && (*paint & COLOUR) == from) set(paint, to);
}

static void master_page(u8* screen, int dark) {
    void* document = word_at(screen, SCREEN_DOCUMENT);
    u8* drive = word_at(screen, MASTER_DRIVE);
    u8* release = word_at(screen, MASTER_RELEASE);
    if (document == 0 || drive == 0 || release == 0) return;
    u32* blue = (u32*)(drive + LABEL_PAINT);
    u32* ochre = (u32*)(release + LABEL_PAINT);
    if (document != state.document) {
        state.document = document;
        state.blue = *blue;
        state.ochre = *ochre;
        state.dark = 0;
    }
    if (dark == state.dark) return;
    state.dark = dark;
    set(blue, dark ? MUTED_BLUE : state.blue);
    set(ochre, dark ? MUTED_OCHRE : state.ochre);
}

static int has_fill(u8* part) { return part != 0 && *(u32*)part == PATH_KIND && *(short*)(part + PATH_FILL) > 0; }

static void pill(u8* screen, int offset, u32 from, u32 to) {
    u8* group = word_at(screen, offset);
    if (group == 0 || word_at(group, NODE_CHILDREN) == word_at(group, NODE_CHILDREN_END)) return;
    u8* shape = *(u8**)word_at(group, NODE_CHILDREN);           // the fader's body; the line over it keeps its colour
    if (has_fill(shape)) repaint(STOCK_FILL_OF(screen, shape), from, to);
}

static void digits(u8* screen, int offset, u32 from, u32 to) {
    u8* label = word_at(screen, offset);
    if (label != 0) repaint((u32*)(label + LABEL_PAINT), from, to);
}

static void flow_page(u8* screen) {
    void* document = word_at(screen, SCREEN_DOCUMENT);
    if (document == 0 || document == state.flow) return;
    state.flow = document;
    pill(screen, FLOW_PILL_L, BLUE, GREY);
    pill(screen, FLOW_PILL_R, OCHRE, RED);
    digits(screen, FLOW_DIGITS_L, BLUE, GREY);
    digits(screen, FLOW_DIGITS_R, OCHRE, RED);
}

extern "C" void master_mod_frame(const Op1fFrame* now) OP1F_NAMED("master_mod_frame");
extern "C" void master_mod_frame(const Op1fFrame* now) {
    u8** screens = STOCK_SCREENS();
    if (screens == 0) return;
    if (screens[SCREEN_MASTER] != 0) master_page(screens[SCREEN_MASTER], now->shift != 0 && now->screen == (u32)SCREEN_MASTER);
    if (screens[SCREEN_FLOW] != 0) flow_page(screens[SCREEN_FLOW]);
}
