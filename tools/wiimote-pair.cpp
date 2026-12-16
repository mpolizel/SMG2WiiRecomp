// Pairs a Wii Remote with this PC, for good: after it, any button of the
// Remote connects it again.
//
//     wiimote-pair [SECONDS]        (180 by default)
//
// Windows' own dialog asks for a PIN that cannot be typed: the Remote's is
// six raw bytes, this PC's Bluetooth address backwards when its red SYNC
// button was pressed. This answers with them, then turns the Remote's HID
// service on, so that it is a HID device to every program.
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <bluetoothapis.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

static const GUID kHid = {0x00001124, 0x0000, 0x1000, {0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB}};
static HANDLE radio = nullptr;
static BLUETOOTH_ADDRESS host_addr;

static BOOL CALLBACK answer(LPVOID, PBLUETOOTH_AUTHENTICATION_CALLBACK_PARAMS p) {
    BLUETOOTH_AUTHENTICATE_RESPONSE r{};
    r.bthAddressRemote = p->deviceInfo.Address;
    r.authMethod = p->authenticationMethod;
    if (p->authenticationMethod == BLUETOOTH_AUTHENTICATION_METHOD_LEGACY) {
        std::memcpy(r.pinInfo.pin, host_addr.rgBytes, 6);      // least significant byte first: backwards
        r.pinInfo.pinLength = 6;
    }
    // on a handle of its own: the authentication waits on `radio`, whose requests run one at a time
    DWORD e = BluetoothSendAuthenticationResponseEx(nullptr, &r);
    std::printf("  PIN sent (%lu)\n", e);
    return TRUE;
}

static bool is_remote(const BLUETOOTH_DEVICE_INFO& d) { return std::wcsncmp(d.szName, L"Nintendo RVL-CNT", 16) == 0; }

static bool connected(BLUETOOTH_DEVICE_INFO d) {
    return BluetoothGetDeviceInfo(radio, &d) == ERROR_SUCCESS && d.fConnected;
}

static bool pair(BLUETOOTH_DEVICE_INFO d) {
    std::printf("Found %ls. Pairing...\n", d.szName);
    if (d.fAuthenticated || d.fRemembered) {                   // an older pairing that no longer connects
        BluetoothRemoveDevice(&d.Address);
        d.fAuthenticated = d.fRemembered = FALSE;
    }
    HBLUETOOTH_AUTHENTICATION_REGISTRATION reg = nullptr;
    DWORD e = BluetoothRegisterForAuthenticationEx(&d, &reg, answer, nullptr);
    if (e) std::printf("  register: error %lu\n", e);
    e = BluetoothAuthenticateDeviceEx(nullptr, radio, &d, nullptr, MITMProtectionNotRequired);
    std::printf("  authentication: %s (%lu)\n", e ? "failed" : "ok", e);
    if (reg) BluetoothUnregisterAuthentication(reg);
    if (e) return false;
    DWORD ns = 0;                                              // makes the Remote keep the pairing, as Dolphin found
    BluetoothEnumerateInstalledServices(radio, &d, &ns, nullptr);
    e = BluetoothSetServiceState(radio, &d, &kHid, BLUETOOTH_SERVICE_ENABLE);
    std::printf("  HID service: %s (%lu)\n", e ? "failed" : "ok", e);
    if (e) return false;
    for (int i = 0; i < 40; ++i) {
        if (connected(d)) { std::printf("Connected.\n"); return true; }
        Sleep(500);
    }
    std::printf("Paired, but it is not connected: press any button of the Remote.\n");
    return true;
}

// Opened by a double click, its window would close with the last message.
static void pause_if_alone() {
    DWORD ids[2];
    if (GetConsoleProcessList(ids, 2) != 1) return;
    std::printf("\nPress Enter to close.\n");
    std::getchar();
}

int main(int argc, char** argv) {
    std::atexit(pause_if_alone);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    DWORD secs = argc > 1 ? (DWORD)std::atoi(argv[1]) : 180, t0 = GetTickCount();
    BLUETOOTH_FIND_RADIO_PARAMS rp{sizeof rp};
    HBLUETOOTH_RADIO_FIND rf = BluetoothFindFirstRadio(&rp, &radio);
    if (!rf) { std::printf("No Bluetooth on this PC, or it is off (%lu).\n", GetLastError()); return 2; }
    BluetoothFindRadioClose(rf);
    BLUETOOTH_RADIO_INFO ri{};
    ri.dwSize = sizeof ri;
    if (BluetoothGetRadioInfo(radio, &ri)) { std::printf("The Bluetooth radio does not answer.\n"); return 2; }
    host_addr = ri.address;
    std::printf("Press the red SYNC button inside the Remote's battery cover. Searching...\n");
    while (GetTickCount() - t0 < secs * 1000) {
        BLUETOOTH_DEVICE_SEARCH_PARAMS sp{};
        sp.dwSize = sizeof sp;
        sp.fReturnAuthenticated = sp.fReturnRemembered = sp.fReturnUnknown = sp.fReturnConnected = TRUE;
        sp.fIssueInquiry = TRUE;
        sp.cTimeoutMultiplier = 3;                             // x 1.28 s
        sp.hRadio = radio;
        BLUETOOTH_DEVICE_INFO d{};
        d.dwSize = sizeof d;
        HBLUETOOTH_DEVICE_FIND f = BluetoothFindFirstDevice(&sp, &d);
        if (!f) { Sleep(300); continue; }
        do {
            if (!is_remote(d)) continue;
            if (d.fConnected && d.fAuthenticated) { std::printf("%ls is already connected.\n", d.szName); return 0; }
            SYSTEMTIME now;
            GetSystemTime(&now);
            FILETIME a, b;
            SystemTimeToFileTime(&now, &a);
            SystemTimeToFileTime(&d.stLastSeen, &b);
            ULARGE_INTEGER x{{a.dwLowDateTime, a.dwHighDateTime}}, y{{b.dwLowDateTime, b.dwHighDateTime}};
            // a remembered one is listed though it is off: only if the inquiry just heard it
            if (d.fRemembered && x.QuadPart > y.QuadPart && x.QuadPart - y.QuadPart > 100000000ull) continue;
            if (pair(d)) { BluetoothFindDeviceClose(f); return 0; }
            std::printf("Press SYNC again.\n");
        } while (BluetoothFindNextDevice(f, &d));
        BluetoothFindDeviceClose(f);
    }
    std::printf("No Wii Remote found.\n");
    return 1;
}
