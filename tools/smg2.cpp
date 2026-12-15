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

void install() {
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
