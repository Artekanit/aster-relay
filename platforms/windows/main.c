#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#include "ui.h"

static AsterGame game;
static uint32_t pixels[ASTER_PIXELS];

static RECT viewport(HWND window)
{
    RECT client;
    GetClientRect(window, &client);
    int w = client.right, h = client.bottom;
    if (w * ASTER_HEIGHT > h * ASTER_WIDTH) {
        w = h * ASTER_WIDTH / ASTER_HEIGHT;
    } else {
        h = w * ASTER_HEIGHT / ASTER_WIDTH;
    }
    int x = (client.right - w) / 2;
    int y = (client.bottom - h) / 2;
    return (RECT){x, y, x + w, y + h};
}

static int32_t key_action(WPARAM key)
{
    switch (key) {
    case VK_UP:    case 'W': return ASTER_ACT_UP;
    case VK_LEFT:  case 'A': return ASTER_ACT_LEFT;
    case VK_DOWN:  case 'S': return ASTER_ACT_DOWN;
    case VK_RIGHT: case 'D': return ASTER_ACT_RIGHT;
    case VK_RETURN: case VK_SPACE: return ASTER_ACT_ACCEPT;
    case 'R': return ASTER_ACT_RESET;
    default: return ASTER_ACT_NONE;
    }
}

static void paint(HWND window)
{
    PAINTSTRUCT paint_info;
    HDC dc = BeginPaint(window, &paint_info);
    RECT client;
    GetClientRect(window, &client);
    HBRUSH matte = CreateSolidBrush(RGB(5, 9, 17));
    FillRect(dc, &client, matte);
    DeleteObject(matte);

    RECT area = viewport(window);
    BITMAPINFO bitmap = {0};
    bitmap.bmiHeader.biSize = sizeof(bitmap.bmiHeader);
    bitmap.bmiHeader.biWidth = ASTER_WIDTH;
    bitmap.bmiHeader.biHeight = -ASTER_HEIGHT;
    bitmap.bmiHeader.biPlanes = 1;
    bitmap.bmiHeader.biBitCount = 32;
    bitmap.bmiHeader.biCompression = BI_RGB;

    aster_draw(&game, pixels);
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchDIBits(dc, area.left, area.top, area.right - area.left, area.bottom - area.top,
                  0, 0, ASTER_WIDTH, ASTER_HEIGHT, pixels, &bitmap, DIB_RGB_COLORS, SRCCOPY);
    EndPaint(window, &paint_info);
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_PAINT:
        paint(window);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *sizes = (MINMAXINFO *)lparam;
        sizes->ptMinTrackSize.x = 280;
        sizes->ptMinTrackSize.y = 390;
        return 0;
    }
    case WM_KEYDOWN: {
        int32_t action = key_action(wparam);
        if (action == ASTER_ACT_NONE) {
            break;
        }
        if (!(lparam & (1L << 30)) && aster_action(&game, action)) {
            InvalidateRect(window, NULL, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        RECT area = viewport(window);
        POINT point = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
        if (PtInRect(&area, point)) {
            int x = (point.x - area.left) * ASTER_WIDTH / (area.right - area.left);
            int y = (point.y - area.top) * ASTER_HEIGHT / (area.bottom - area.top);
            if (aster_press(&game, x, y)) {
                InvalidateRect(window, NULL, FALSE);
            }
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command, int show)
{
    (void)previous;
    (void)command;
    SetProcessDPIAware();
    if (!aster_init(&game)) {
        MessageBoxW(NULL, L"Could not load the relay rules.", L"Aster Relay", MB_ICONERROR);
        return 1;
    }

    const wchar_t *class_name = L"AsterRelayWindow";
    WNDCLASSEXW class_info = {0};
    class_info.cbSize = sizeof(class_info);
    class_info.lpfnWndProc = window_proc;
    class_info.hInstance = instance;
    class_info.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    class_info.lpszClassName = class_name;
    if (!RegisterClassExW(&class_info)) {
        return 1;
    }

    DWORD style = WS_OVERLAPPEDWINDOW;
    RECT bounds = {0, 0, 480, 696};
    AdjustWindowRect(&bounds, style, FALSE);
    HWND window = CreateWindowExW(0, class_name, L"Aster Relay", style, CW_USEDEFAULT, CW_USEDEFAULT,
                                   bounds.right - bounds.left, bounds.bottom - bounds.top,
                                   NULL, NULL, instance, NULL);
    if (!window) {
        return 1;
    }
    ShowWindow(window, show);
    UpdateWindow(window);

    MSG message;
    BOOL next;
    while ((next = GetMessageW(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return next < 0 ? 1 : (int)message.wParam;
}
