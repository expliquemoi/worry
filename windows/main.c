/* Worry for Windows 10 and 11: first native shell of the desktop port.
 * It opens a real Win32 window. The shared streaming engine is not wired to
 * this shell yet: no game streaming happens here. */

#include <windows.h>
#include <shellapi.h>

static void open_url(const char *url)
{
    ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOWNORMAL);
}

static HWND make_label(HWND parent, const char *text, int x, int y, int w, int h, int size, int bold)
{
    HWND c = CreateWindowExA(0, "STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, h, parent, NULL, NULL, NULL);
    HFONT font = CreateFontA(-size, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    SendMessageA(c, WM_SETFONT, (WPARAM)font, TRUE);
    return c;
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        if (LOWORD(wp) == 1) open_url("https://github.com/expliquemoi/worry/releases");
        if (LOWORD(wp) == 2) open_url("https://github.com/expliquemoi/worry#readme");
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    (void)prev;
    (void)cmd;
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)COLOR_WINDOW;
    wc.lpszClassName = "WorryWindow";
    RegisterClassA(&wc);

    RECT r = {0, 0, 760, 440};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowExA(0, "WorryWindow", "Worry", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                                NULL, NULL, inst, NULL);

    make_label(hwnd, "Worry", 40, 30, 660, 60, 44, 1);
    make_label(hwnd, "Cloud gaming for your handheld. Native Windows version for Windows 10 and 11.", 40, 100, 660, 24, 16, 0);
    make_label(hwnd, "Preview shell: this window and the build pipeline work, but the streaming engine\n"
                     "(GeForce NOW, Xbox, Steam Link) and the Game Boy Retro mode are not ported to Windows yet.",
               40, 150, 660, 60, 14, 0);
    make_label(hwnd, "Builds for New 3DS, PS Vita and Android are available on the Releases page.", 40, 225, 660, 24, 14, 0);

    CreateWindowExA(0, "BUTTON", "Releases", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                    40, 280, 130, 34, hwnd, (HMENU)1, inst, NULL);
    CreateWindowExA(0, "BUTTON", "README", WS_CHILD | WS_VISIBLE,
                    182, 280, 130, 34, hwnd, (HMENU)2, inst, NULL);

    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG m;
    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return (int)m.wParam;
}
