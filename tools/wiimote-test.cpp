// Shows what the runtime reads from a paired Wii Remote, without the game:
//     wiimote-test SECONDS      a line whenever something changes, 5 a second at most
// wiimote-pair first. Built with wiikit/runtime/wiimote.cpp and SDL3.
#include "rt.h"
#include "wiimote.h"
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <thread>
void rt_log(const char* f, ...) { va_list a; va_start(a, f); std::vprintf(f, a); va_end(a); std::puts(""); }
int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    wiimote_start();
    float x = 0, y = 0;
    for (int i = 0, n = (argc > 1 ? std::atoi(argv[1]) : 30) * 5; i < n; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        WiimoteState s = wiimote_state();
        float a[3], b[3], dx, dy;
        if (!wiimote_acc(0, a, b)) continue;
        wiimote_take_motion(dx, dy);
        x += dx; y += dy;
        std::printf("%5.1f buttons %04X stick %5.2f %5.2f acc %5.2f %5.2f %5.2f nun %5.2f %5.2f %5.2f turned %6.1f %6.1f%s\n", i / 5.0, s.buttons,
                    s.sx, s.sy, a[0], a[1], a[2], b[0], b[1], b[2], x, y, s.gyro ? "" : " (no gyro)");
    }
    wiimote_stop();
}
