// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Program entry: single instance check, window class and main window.

struct WndClassEx_418080
{
    unsigned int cbSize;
    unsigned int style;
    long(__stdcall *lpfnWndProc)(void *, unsigned int, unsigned int, long);
    int cbClsExtra;
    int cbWndExtra;
    void *hInstance;
    void *hIcon;
    void *hCursor;
    void *hbrBackground;
    const char *lpszMenuName;
    const char *lpszClassName;
    void *hIconSm;
};

struct Rect_418080
{
    long left;
    long top;
    long right;
    long bottom;
};

extern "C" __declspec(dllimport) void *__stdcall CreateMutexA(void *, int, const char *);
extern "C" __declspec(dllimport) unsigned long __stdcall GetLastError();
extern "C" __declspec(dllimport) int __stdcall CloseHandle(void *);
extern "C" __declspec(dllimport) unsigned short __stdcall RegisterClassExA(const WndClassEx_418080 *);
extern "C" __declspec(dllimport) int __stdcall AdjustWindowRectEx(Rect_418080 *, unsigned long, int, unsigned long);
extern "C" __declspec(dllimport) void *__stdcall CreateWindowExA(unsigned long, const char *, const char *, unsigned long, int, int, int, int, void *, void *, void *, void *);
extern "C" __declspec(dllimport) int __stdcall ShowWindow(void *, int);
extern "C" __declspec(dllimport) int __stdcall UpdateWindow(void *);
extern "C" __declspec(dllimport) int __stdcall UnregisterClassA(const char *, void *);

long __stdcall FUN_417f90(void *window, unsigned int message, unsigned int wparam, long lparam);
void FUN_40e4d0(const char *path);
int FUN_4176e0();

extern "C" __declspec(dllimport) int __stdcall ShowCursor(int);
extern "C" __declspec(dllimport) int __stdcall MessageBoxA(void *, const char *, const char *, unsigned int);

int FUN_40e400();
const char *__stdcall FUN_536d82(long hr);
extern int g_740ca0;
extern const char g_625588[], g_625530[], g_6254e8[], g_625490[], g_625448[];
extern const char g_625418[], g_6253f4[], g_6253c0[], g_625390[], g_625368[];
extern const char g_624fa0[], g_624f10[], g_624e78[], g_624dd8[], g_624d50[];
extern const char g_6252c8[], g_625210[], g_625178[], g_6250c8[], g_625040[];
extern const char g_624d18[], g_624d34[];
extern long g_89bdb0;

void FUN_40e750(void *window)
{
    ShowWindow(window, 0);
    ShowCursor(1);
    const char *text;
    switch (g_89bdb0)
    {
    case (long)0x88760827:
        switch (g_740ca0)
        {
        case 1:
            text = g_625588;
            break;
        case 2:
            text = g_625530;
            break;
        case 3:
            text = g_6254e8;
            break;
        case 4:
            text = g_625490;
            break;
        default:
            text = g_625448;
            break;
        }
        break;
    case (long)0x8876017c:
        switch (g_740ca0)
        {
        case 1:
            text = g_625418;
            break;
        case 2:
            text = g_6253f4;
            break;
        case 3:
            text = g_6253c0;
            break;
        case 4:
            text = g_625390;
            break;
        default:
            text = g_625368;
            break;
        }
        break;
    case (long)0x8876086a:
        switch (g_740ca0)
        {
        case 1:
            text = g_624fa0;
            break;
        case 2:
            text = g_624f10;
            break;
        case 3:
            text = g_624e78;
            break;
        case 4:
            text = g_624dd8;
            break;
        default:
            text = g_624d50;
            break;
        }
        break;
    case (long)0x8876086c:
        switch (g_740ca0)
        {
        case 1:
            text = g_6252c8;
            break;
        case 2:
            text = g_625210;
            break;
        case 3:
            text = g_625178;
            break;
        case 4:
            text = g_6250c8;
            break;
        default:
            text = g_625040;
            break;
        }
        break;
    default:
        text = FUN_536d82(g_89bdb0);
        break;
    }
    MessageBoxA(window, text, !FUN_40e400() ? g_624d34 : g_624d18, 0);
}

extern const char *g_74db8c;
extern void *g_8a8cd8;
extern void *g_8a8c88;
extern float g_740c8c;
extern float g_740c90;
extern char g_95af08;
extern const char g_625de4[];

int __stdcall FUN_418080(void *instance, void *previous, char *cmdLine, int show)
{
    g_8a8cd8 = instance;
    void *mutex = CreateMutexA(0, 0, g_74db8c);
    if (!mutex)
        return 1;
    if (GetLastError() == 0xb7)
    {
        CloseHandle(mutex);
        return 2;
    }
    FUN_40e4d0(g_625de4);
    WndClassEx_418080 wc;
    wc.cbSize = sizeof(wc);
    wc.style = 0x40;
    wc.lpfnWndProc = FUN_417f90;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_8a8cd8;
    wc.hIcon = 0;
    wc.hCursor = 0;
    wc.hbrBackground = 0;
    wc.lpszMenuName = 0;
    wc.lpszClassName = g_74db8c;
    wc.hIconSm = 0;
    if (!RegisterClassExA(&wc))
        return 0x80004005;
    Rect_418080 r;
    r.left = 0;
    r.top = 0;
    r.right = (long)g_740c8c;
    r.bottom = (long)g_740c90;
    unsigned long exStyle;
    unsigned long style;
    if (g_95af08)
    {
        exStyle = 0x200;
        style = 0x10040000;
    }
    else
    {
        exStyle = 8;
        style = 0x80000000;
    }
    AdjustWindowRectEx(&r, style, 0, exStyle);
    g_8a8c88 = CreateWindowExA(exStyle, g_74db8c, g_74db8c, style, 500, 400, r.right - r.left, r.bottom - r.top, 0, 0,
                               wc.hInstance, 0);
    if (g_8a8c88)
    {
        ShowWindow(g_8a8c88, show);
        UpdateWindow(g_8a8c88);
        FUN_4176e0();
        if (g_89bdb0)
            FUN_40e750(g_8a8c88);
    }
    CloseHandle(mutex);
    UnregisterClassA(g_74db8c, wc.hInstance);
    return 0;
}
KEEP_FUNCTION(FUN_418080)
