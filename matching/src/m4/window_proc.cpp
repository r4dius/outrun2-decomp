#include "matching.h"
// Main window procedure: quit messages and text entry characters.

extern "C" __declspec(dllimport) void __stdcall PostQuitMessage(int);
extern "C" __declspec(dllimport) long __stdcall DefWindowProcA(void *, unsigned int, unsigned int, long);

struct Inner_4659f0
{
    void FUN_4659f0();
    int FUN_4652e0();
    int pad[2];
    int value;
};

struct Obj_468dc0
{
    void FUN_468dc0();
};

struct Entry_469030
{
    void FUN_469030(char accept);
};

struct Text_468d80
{
    void FUN_468d80(char c);
};

struct Console_417f90
{
    char pad0[0x4c];
    Inner_4659f0 inner;
};

extern Console_417f90 *g_95af38;

long __stdcall FUN_417f90(void *window, unsigned int message, unsigned int wparam, long lparam)
{
    switch (message)
    {
    case 2:
    case 0x10:
        PostQuitMessage(0);
        return 0;
    case 0x100:
        return 0;
    case 0x102:
        if (g_95af38 && g_95af38->inner.FUN_4652e0())
        {
            switch (wparam)
            {
            case 8:
                if (g_95af38)
                    ((Obj_468dc0 *)g_95af38)->FUN_468dc0();
                break;
            case 9:
                break;
            case 27:
                if (g_95af38)
                    ((Entry_469030 *)g_95af38)->FUN_469030(0);
                break;
            case 10:
            case 13:
                if (g_95af38)
                    ((Entry_469030 *)g_95af38)->FUN_469030(1);
                break;
            default:
                if (g_95af38)
                    ((Text_468d80 *)g_95af38)->FUN_468d80((char)wparam);
                break;
            }
        }
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}
KEEP_FUNCTION(FUN_417f90)
