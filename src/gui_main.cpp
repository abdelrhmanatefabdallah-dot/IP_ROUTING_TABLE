#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <sstream>
#include <string>

#include "RoutingTable.h"
#include "TestRunner.h"

// ---------------------------------------------------------------------------
// Control IDs
// ---------------------------------------------------------------------------
enum ControlId {
    ID_EDIT_CIDR = 101,
    ID_EDIT_NEXTHOP,
    ID_EDIT_IFACE,
    ID_EDIT_LOOKUP,
    ID_BTN_INSERT = 201,
    ID_BTN_UPDATE,
    ID_BTN_DELETE,
    ID_BTN_LOOKUP,
    ID_BTN_DISPLAY,
    ID_BTN_STATS,
    ID_BTN_SAMPLE,
    ID_BTN_TESTS,
    ID_EDIT_OUTPUT = 301
};

// Global routing table instance for the window
static RoutingTable g_table;

// Window handles for inputs and output
static HWND g_hCidr = nullptr;
static HWND g_hNextHop = nullptr;
static HWND g_hIface = nullptr;
static HWND g_hLookup = nullptr;
static HWND g_hOutput = nullptr;

// Helper: read text from an Edit control as std::string
std::string getText(HWND hEdit) {
    int len = GetWindowTextLengthA(hEdit);
    if (len <= 0) return "";
    std::string text(static_cast<std::size_t>(len), '\0');
    GetWindowTextA(hEdit, &text[0], len + 1);
    return text;
}

// Helper: convert '\n' to "\r\n" for Windows multiline Edit control
std::string toWinNewlines(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 64);
    for (char c : input) {
        if (c == '\n') out += "\r\n";
        else out += c;
    }
    return out;
}

// Helper: display text in the output box
void setOutput(const std::string& text) {
    std::string winText = toWinNewlines(text);
    SetWindowTextA(g_hOutput, winText.c_str());
}

// Window procedure: handles creation and button clicks
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        // Monospace font for clean routing table alignment
        HFONT hFontMono = CreateFontA(
            15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");

        // --- Row 1: Route fields (CIDR, Next Hop, Interface) ---
        CreateWindowA("STATIC", "CIDR (e.g. 192.168.1.0/24):", WS_CHILD | WS_VISIBLE,
            15, 15, 180, 20, hwnd, nullptr, nullptr, nullptr);
        g_hCidr = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            200, 12, 160, 24, hwnd, (HMENU)ID_EDIT_CIDR, nullptr, nullptr);

        CreateWindowA("STATIC", "Next Hop:", WS_CHILD | WS_VISIBLE,
            375, 15, 70, 20, hwnd, nullptr, nullptr, nullptr);
        g_hNextHop = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            445, 12, 130, 24, hwnd, (HMENU)ID_EDIT_NEXTHOP, nullptr, nullptr);

        CreateWindowA("STATIC", "Interface:", WS_CHILD | WS_VISIBLE,
            590, 15, 70, 20, hwnd, nullptr, nullptr, nullptr);
        g_hIface = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            660, 12, 100, 24, hwnd, (HMENU)ID_EDIT_IFACE, nullptr, nullptr);

        // --- Row 2: Action buttons for routes ---
        CreateWindowA("BUTTON", "Insert Route", WS_CHILD | WS_VISIBLE,
            15, 45, 120, 28, hwnd, (HMENU)ID_BTN_INSERT, nullptr, nullptr);
        CreateWindowA("BUTTON", "Update Route", WS_CHILD | WS_VISIBLE,
            145, 45, 120, 28, hwnd, (HMENU)ID_BTN_UPDATE, nullptr, nullptr);
        CreateWindowA("BUTTON", "Delete Route", WS_CHILD | WS_VISIBLE,
            275, 45, 120, 28, hwnd, (HMENU)ID_BTN_DELETE, nullptr, nullptr);
        CreateWindowA("BUTTON", "Load Sample", WS_CHILD | WS_VISIBLE,
            405, 45, 120, 28, hwnd, (HMENU)ID_BTN_SAMPLE, nullptr, nullptr);
        CreateWindowA("BUTTON", "Display Table", WS_CHILD | WS_VISIBLE,
            535, 45, 110, 28, hwnd, (HMENU)ID_BTN_DISPLAY, nullptr, nullptr);
        CreateWindowA("BUTTON", "Statistics", WS_CHILD | WS_VISIBLE,
            655, 45, 105, 28, hwnd, (HMENU)ID_BTN_STATS, nullptr, nullptr);

        // --- Row 3: Lookup (LPM) ---
        CreateWindowA("STATIC", "Destination IP (LPM Lookup):", WS_CHILD | WS_VISIBLE,
            15, 88, 180, 20, hwnd, nullptr, nullptr, nullptr);
        g_hLookup = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            200, 85, 160, 24, hwnd, (HMENU)ID_EDIT_LOOKUP, nullptr, nullptr);
        CreateWindowA("BUTTON", "Find LPM", WS_CHILD | WS_VISIBLE,
            375, 83, 110, 28, hwnd, (HMENU)ID_BTN_LOOKUP, nullptr, nullptr);
        CreateWindowA("BUTTON", "Run Tests", WS_CHILD | WS_VISIBLE,
            535, 83, 110, 28, hwnd, (HMENU)ID_BTN_TESTS, nullptr, nullptr);

        // --- Output area ---
        g_hOutput = CreateWindowExA(
            WS_EX_CLIENTEDGE, "EDIT",
            "Welcome to IP Routing Table (Binary Trie) GUI.\r\nClick 'Load Sample' or insert routes to start.",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
            ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
            15, 125, 745, 380, hwnd, (HMENU)ID_EDIT_OUTPUT, nullptr, nullptr);

        SendMessageA(g_hOutput, WM_SETFONT, (WPARAM)hFontMono, TRUE);
        return 0;
    }

    case WM_COMMAND: {
        const int id = LOWORD(wParam);
        std::ostringstream oss;

        if (id == ID_BTN_INSERT) {
            auto res = g_table.addRoute(getText(g_hCidr), getText(g_hNextHop), getText(g_hIface));
            oss << (res.success ? "[OK] " : "[ERROR] ") << res.message;
            setOutput(oss.str());
        }
        else if (id == ID_BTN_UPDATE) {
            auto res = g_table.updateRoute(getText(g_hCidr), getText(g_hNextHop), getText(g_hIface));
            oss << (res.success ? "[OK] " : "[ERROR] ") << res.message;
            setOutput(oss.str());
        }
        else if (id == ID_BTN_DELETE) {
            auto res = g_table.removeRoute(getText(g_hCidr));
            oss << (res.success ? "[OK] " : "[ERROR] ") << res.message;
            setOutput(oss.str());
        }
        else if (id == ID_BTN_LOOKUP) {
            auto res = g_table.lookup(getText(g_hLookup));
            RoutingTable::printLookupDetails(oss, res);
            setOutput(oss.str());
        }
        else if (id == ID_BTN_DISPLAY) {
            g_table.printRoutingTable(oss);
            setOutput(oss.str());
        }
        else if (id == ID_BTN_STATS) {
            g_table.printStatistics(oss);
            setOutput(oss.str());
        }
        else if (id == ID_BTN_SAMPLE) {
            g_table.loadSampleRoutes();
            oss << "[OK] Sample routing table loaded (" << g_table.size() << " routes).\n\n";
            g_table.printRoutingTable(oss);
            setOutput(oss.str());
        }
        else if (id == ID_BTN_TESTS) {
            TestRunner runner(oss);
            runner.runAll();
            setOutput(oss.str());
        }
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// Entry point for Windows GUI app
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char CLASS_NAME[] = "IPRoutingTableGUI";

    WNDCLASSA wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0, CLASS_NAME, "IP Routing Table - Longest Prefix Match (Binary Trie)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 795, 560,
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}