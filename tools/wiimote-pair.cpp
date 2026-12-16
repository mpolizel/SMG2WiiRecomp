// Pairs a Wii Remote with this PC, for good: after it, any button of the
// Remote connects it again. The game's menu does the same (Controls, Wii
// Remote); this is for other programs, and for when the game is closed.
//
//     wiimote-pair [SECONDS]        (180 by default)
//
// Built with wiikit/runtime/wiipair.cpp, which does the work.
#include "wiipair.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>

// Opened by a double click, its window would close with the last message.
static void pause_if_alone() {
    DWORD ids[2];
    if (GetConsoleProcessList(ids, 2) != 1) return;
    std::printf("\nPress Enter to close.\n");
    std::getchar();
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const int secs = argc > 1 ? std::atoi(argv[1]) : 180;
    auto line = [](const char* l) { std::printf("%s\n", l); };
    pair_start(secs < 30 ? secs : 30, false, line);
    PairState s;
    for (int paired = 0, again = secs < 30;; Sleep(100)) {
        s = pair_state();
        if (s == PairState::Known) {                           // the old pairing goes only if asked
            std::printf("\nPress Enter to forget the old pairing and pair the Remote again, or close this window.\n");
            if (std::getchar() != '\n') return 1;
            Sleep(200);
            pair_start(secs, true, line);
            continue;
        }
        if (s == PairState::NotFound && !again++) { pair_start(secs, false, line); continue; }
        if (s == PairState::Connected || s == PairState::NoBluetooth || s == PairState::NotFound) break;
        if (s == PairState::Paired && ++paired > 180) break;   // 18 s for a button of the Remote
    }
    Sleep(200);                                                // the last line
    pause_if_alone();
    return s == PairState::NoBluetooth ? 2 : s == PairState::NotFound ? 1 : 0;
}
