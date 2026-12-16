// Super Mario Galaxy 2 - the port's own layer over wiikit.
#include "rt.h"
#include "video.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

extern const PPCHook g_ppc_hooks[];       // build/recomp/hooks.cpp

namespace {
constexpr uint32_t R13 = 0x807D7320u;
bool ram(uint32_t a) { return a % 4 == 0 && (a >= 0x80000000u && a < 0x81800000u) || (a >= 0x90000000u && a < 0x94000000u); }
float f32(uint32_t a) { uint32_t u = ld32(a); float f; std::memcpy(&f, &u, 4); return f; }

// SMG2_WORLD=FILE: twice a second, where Mario is and what is around, for a
// run steered by a script (tools/pilot.py): the stage, Mario's position and
// gravity, the camera's direction, then every object of the scene that has a
// position (its vtable, position and name, in Shift-JIS).
const char* world_file = std::getenv("SMG2_WORLD");
PPCFunc kpad_read_ex = nullptr;

uint32_t call(const PPCContext& c, uint32_t fn, uint32_t r3 = 0) {
    PPCContext e = c;
    e.r[1] -= 0x200;
    e.r[3] = r3;
    ppc_call_indirect(e, fn);
    return e.r[3];
}
void write_world(const PPCContext& c) {
    uint32_t system = ld32(R13 - 0x657C), scenes = ram(system) ? ld32(system + 0x24) : 0;
    if (!ram(scenes) || !ram(ld32(scenes + 0x128))) return;
    bool mario = call(c, 0x80051240) && ram(call(c, 0x803B7310));   // MR::isExistMario, MarioAccess::getPlayerActor
    std::string tmp = std::string(world_file) + ".new";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return;
    auto vec = [&](const char* what, uint32_t a) { if (ram(a)) std::fprintf(f, "%s %.1f %.1f %.1f\n", what, f32(a), f32(a + 4), f32(a + 8)); };
    std::fprintf(f, "stage %s\n", (const char*)g_mem + (scenes + 0x40));
    auto unit = [&](const char* what, uint32_t a) { if (ram(a)) std::fprintf(f, "%s %.4f %.4f %.4f\n", what, f32(a), f32(a + 4), f32(a + 8)); };
    uint32_t v = c.r[1] - 0x40;
    bool in = call(c, 0x80029EC0, 0) & 0xFF;         // MR::isCorePadPointInScreen(0)
    PPCContext e = c;
    e.r[1] -= 0x200; e.r[3] = v; e.r[4] = 0;
    ppc_call_indirect(e, 0x80029E00);                // MR::getCorePadPointingPos(&pos, 0)
    std::fprintf(f, "pointer %.1f %.1f %d\n", f32(v), f32(v + 4), in);
    if (!mario) { std::fclose(f); std::remove(world_file); std::rename(tmp.c_str(), world_file); return; }
    vec("mario", call(c, 0x8004F0F0));               // MR::getPlayerPos
    unit("gravity", call(c, 0x8004F320));            // MR::getPlayerGravity
    call(c, 0x8001D0E0, v);                          // MR::getCamZdir
    unit("camera", v);
    uint32_t objs = ld32(scenes + 0x128), list = ld32(objs), n = ld32(objs + 8);
    if (!ram(list) || n >= 20000 || !ram(list + 4 * n)) n = 0;   // a scene being built or taken down
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t o = ld32(list + 4 * i);
        if (!ram(o) || !ram(ld32(o)) || !ld32(o + 4) || !ram(ld32(o + 4) & ~3u)) continue;
        float x = f32(o + 0x14), y = f32(o + 0x18), z = f32(o + 0x1C);
        if (!(std::fabs(x) < 1e6f && std::fabs(y) < 1e6f && std::fabs(z) < 1e6f) || (std::fabs(x) + std::fabs(y) + std::fabs(z) < 1e-3f)) continue;
        std::fprintf(f, "obj %08X %08X %.1f %.1f %.1f %.60s\n", o, ld32(o), x, y, z, (const char*)g_mem + (ld32(o + 4)));
    }
    std::fclose(f);
    std::remove(world_file);
    std::rename(tmp.c_str(), world_file);
}

// A picture wider than 16:9 (--aspect screen or W:H). The game's screen is 812
// x 456 units in 16:9; the wide one has more of them, and the camera, its
// clipping and the pointer follow from that width. Layouts (text, icons,
// menus) are drawn 608 wide over the whole screen: here they keep their shape
// in the middle, and only the pictures exactly as wide as the screen (fades,
// backgrounds, frames) stretch over all of it.
float wide = 1;                              // the screen's width over 16:9's
bool wide_ortho = false;                     // the next C_MTXOrtho is a layout's
PPCFunc o_width, o_clip, o_sfw, o_sfl, o_sfr, o_fb2s, o_s2fb, o_s2l, o_l2s, o_setup, o_home, o_hbmpad, o_ortho, o_pic, o_hbmpic, o_book, o_select, o_opening;
void set_f32(uint32_t a, float f) { uint32_t u; std::memcpy(&u, &f, 4); st32(a, u); }
void ret_f(PPCContext& c, double v) { c.f[1] = c.ps1[1] = (float)v; }
int wide_width() { return (int)std::lround(812 * wide); }

void wide_picture(PPCContext& c, PPCFunc draw, bool home) {
    constexpr uint32_t SIZE = 0x4C, MTX = 0x84;  // Pane: the size, the global matrix
    uint32_t m = c.r[3] + MTX;
    float w = std::fabs(f32(c.r[3] + SIZE) * f32(m)), x = f32(m + 12);
    bool full = std::fabs(x) < 4 && (home ? w >= 600 : w >= 600 && w <= 625);
    if (!full) { draw(c); return; }
    float row[4];
    for (int i = 0; i < 4; ++i) { row[i] = f32(m + 4 * i); set_f32(m + 4 * i, row[i] * wide); }
    draw(c);
    for (int i = 0; i < 4; ++i) set_f32(m + 4 * i, row[i]);
}

void install_wide() {
    video_can_wide = true;
    wide = video_aspect() / (16.0f / 9);
    if (wide < 1.01f) { wide = 1; return; }
    rt_log("smg2: the picture is %d x 456 units (812 in 16:9)", wide_width());
    o_width = ppc_hook("getScreenWidth__2MRFv", [](PPCContext& c) { c.r[3] = wide_width(); });
    o_clip = ppc_hook("fn_801117D0__13CameraContextCFv", [](PPCContext& c) { o_clip(c); ret_f(c, c.f[1] * wide); });
    // the part of the screen a TV is sure to show: widened with it
    o_sfw = ppc_hook("getSafetyFrameWidth__2MRFv", [](PPCContext& c) { o_sfw(c); c.r[3] = (int)((int)c.r[3] * wide); });
    o_sfl = ppc_hook("getSafetyFrameLeft__2MRFv", [](PPCContext& c) { ppc_call_indirect(c, 0x80058590); c.r[3] = (wide_width() - (int)c.r[3]) / 2; });
    o_sfr = ppc_hook("getSafetyFrameRight__2MRFv", [](PPCContext& c) { ppc_call_indirect(c, 0x80058590); c.r[3] = (wide_width() + (int)c.r[3]) / 2; });
    o_fb2s = ppc_hook("convertFrameBufferPosToScreenPos__2MRFPQ29JGeometry8TVec2<f>RCQ29JGeometry8TVec2<f>", [](PPCContext& c) {
        uint32_t out = c.r[3]; o_fb2s(c); set_f32(out, f32(out) * wide); });
    o_s2fb = ppc_hook("convertScreenPosToFrameBufferPos__2MRFPQ29JGeometry8TVec2<f>RCQ29JGeometry8TVec2<f>", [](PPCContext& c) {
        uint32_t out = c.r[3]; o_s2fb(c); set_f32(out, f32(out) / wide); });
    o_s2l = ppc_hook("convertScreenPosToLayoutPos__2MRFPQ29JGeometry8TVec2<f>RCQ29JGeometry8TVec2<f>", [](PPCContext& c) {
        uint32_t out = c.r[3]; o_s2l(c); set_f32(out, f32(out) * wide); });
    o_l2s = ppc_hook("convertLayoutPosToScreenPos__2MRFPQ29JGeometry8TVec2<f>RCQ29JGeometry8TVec2<f>", [](PPCContext& c) {
        uint32_t out = c.r[3]; o_l2s(c); float h = wide_width() * 0.5f; set_f32(out, h + (f32(out) - h) / wide); });
    o_setup = ppc_hook("setupDrawForNW4RLayout__2MRFf", [](PPCContext& c) { wide_ortho = true; o_setup(c); wide_ortho = false; });
    o_home = ppc_hook("draw__16HomeButtonLayoutCFv", [](PPCContext& c) { wide_ortho = true; o_home(c); wide_ortho = false; });
    o_hbmpad = ppc_hook("getHBMKPadData__2MRFP11HBMKPadDatal", [](PPCContext& c) {
        uint32_t d = c.r[3]; o_hbmpad(c); set_f32(d + 4, f32(d + 4) * wide); });
    o_ortho = ppc_hook("C_MTXOrtho", [](PPCContext& c) {
        if (wide_ortho) {
            wide_ortho = false;
            c.f[3] *= wide; c.ps1[3] = c.f[3];
            c.f[4] *= wide; c.ps1[4] = c.f[4];
        }
        o_ortho(c);
    });
    // the story book's page: a model drawn to fill a 16:9 screen, with the game in its window
    o_book = ppc_hook("calcAndSetBaseMtx__13StoryBookDemoFv", [](PPCContext& c) {
        uint32_t page = c.r[3];
        o_book(c);
        for (uint32_t actor : {page, ld32(page + 0xA0)}) {     // and its shadow
            uint32_t model = ram(actor) ? call(c, 0x80042C70, actor) : 0;   // MR::getJ3DModel
            if (ram(model)) set_f32(model + 0x18, wide);       // the base scale's x
        }
    });
    o_select = ppc_hook("appear__20ScenarioSelectLayoutFv", [](PPCContext& c) {
        uint32_t layout = c.r[3];
        o_select(c);
        uint32_t sky = ld32(layout + 0x6C);                    // the level select's sky, a screen wide
        if (ram(sky)) set_f32(sky + 0x2C, f32(sky + 0x2C) * wide);   // appear has just set it
    });
    o_opening = ppc_hook("init__14OpeningDemoObjFRC12JMapInfoIter", [](PPCContext& c) {
        uint32_t demo = c.r[3];
        o_opening(c);
        uint32_t sky = ld32(demo + 0x94);                      // the book's first picture: its sky, a little off centre
        if (ram(sky)) set_f32(sky + 0x2C, wide * 1.08f);
    });
    o_pic = ppc_hook("DrawSelf__Q34nw4r3lyt7PictureFRCQ34nw4r3lyt8DrawInfo", [](PPCContext& c) { wide_picture(c, o_pic, false); });
    o_hbmpic = ppc_hook("DrawSelf__Q36nw4hbm3lyt7PictureFRCQ36nw4hbm3lyt8DrawInfo", [](PPCContext& c) { wide_picture(c, o_hbmpic, true); });
}

void install() {
    install_wide();
    wpad_set_nunchuk(true);      // played with the Remote and the Nunchuk
    wpad_set_sample_rate(200);   // a spin is told by samples 20 apart
    if (!world_file) return;
    for (const PPCHook* h = g_ppc_hooks; h->name; ++h)   // wpad.cpp's, installed before
        if (std::string(h->name) == "KPADReadEx") kpad_read_ex = *h->slot;
    ppc_hook("KPADReadEx", [](PPCContext& c) {
        static int n = 0;
        if (c.r[3] == 0 && ++n % 30 == 0) write_world(c);
        kpad_read_ex(c);
    });
}
RtGameLayer layer("smg2", install);
}  // namespace
