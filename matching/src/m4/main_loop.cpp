// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include <string.h>
// Main loop: message pump, device loss handling, game ticks and frame pacing.

struct Msg_417b20
{
    void *hwnd;
    unsigned int message;
    unsigned int wParam;
    long lParam;
    unsigned long time;
    long x;
    long y;
};

extern "C" __declspec(dllimport) int __stdcall PeekMessageA(Msg_417b20 *, void *, unsigned int, unsigned int, unsigned int);
extern "C" __declspec(dllimport) int __stdcall TranslateMessage(const Msg_417b20 *);
extern "C" __declspec(dllimport) long __stdcall DispatchMessageA(const Msg_417b20 *);
extern "C" __declspec(dllimport) int __stdcall QueryPerformanceFrequency(__int64 *);
extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64 *);
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);

struct Device_417b20
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual long __stdcall TestCooperativeLevel();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual long __stdcall Reset(void *params);
    virtual long __stdcall Present(const void *, const void *, void *, const void *);
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual long __stdcall CreateCubeTexture(unsigned int, unsigned int, unsigned long, int, int, void **, void *);
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual long __stdcall CreateDepthStencilSurface(unsigned int, unsigned int, int, int, unsigned long, int, void **, void *);
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual long __stdcall BeginScene();
    virtual long __stdcall EndScene();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void v66();
    virtual void v67();
    virtual void v68();
    virtual void v69();
    virtual void v70();
    virtual void v71();
    virtual void v72();
    virtual void v73();
    virtual void v74();
    virtual void v75();
    virtual void v76();
    virtual void v77();
    virtual void v78();
    virtual void v79();
    virtual void v80();
    virtual void v81();
    virtual void v82();
    virtual void v83();
    virtual void v84();
    virtual void v85();
    virtual void v86();
    virtual void v87();
    virtual void v88();
    virtual void v89();
    virtual void v90();
    virtual void v91();
    virtual void v92();
    virtual void v93();
    virtual long __stdcall SetVertexShaderConstantF(unsigned int, const float *, unsigned int);
    virtual void v95();
    virtual void v96();
    virtual void v97();
    virtual void v98();
    virtual void v99();
    virtual void v100();
    virtual void v101();
    virtual void v102();
    virtual void v103();
    virtual void v104();
    virtual void v105();
    virtual void v106();
    virtual void v107();
    virtual void v108();
    virtual void v109();
    virtual void v110();
    virtual void v111();
    virtual void v112();
    virtual void v113();
    virtual void v114();
    virtual void v115();
    virtual void v116();
    virtual void v117();
    virtual long __stdcall CreateQuery(int, void **);
};

struct Menu_7f9460
{
    int FUN_55a930();
    void FUN_4819c0();
};

extern Device_417b20 *g_89bd60;
extern char g_89bd64[];
extern long g_89bdb0;
extern float g_8a8cb8;
extern float g_8a8cbc;
extern int g_8a8cc4;
extern int g_8a8cc8;
extern __int64 g_8a8c98;
extern __int64 g_8a8ca0;
extern __int64 g_8a8c90;
extern __int64 g_8a8cd0;
extern int g_95af0c;
extern int g_95af48;
extern int g_8a8cdc;
extern int g_78026c;
extern Menu_7f9460 g_7f9460;
extern const char g_624d08[];
extern float g_8a8cb4;
extern int g_8a8cc0;
extern int g_8a8cac;
extern const float g_628074;
extern const float g_6280e8;

void FUN_449410();
int FUN_417890(int ms);
void FUN_417970();
void FUN_417a20();
void FUN_449430();
int FUN_455c20();
void FUN_43fa10(unsigned int value);
void FUN_453bb0();
void FUN_42f330();
void FUN_455130();
void FUN_43fa20();
void FUN_43fab0();
void FUN_480f80();
void FUN_4666a0();
void FUN_454670();
void FUN_449050();
void FUN_4021b0(const char *format, ...);
void FUN_44fba0(int);
float FUN_449df0();

void FUN_417b20()
{
    char lost = 0;
    Msg_417b20 msg;
    memset(&msg, 0, sizeof(msg));
    FUN_449410();
    g_8a8cb8 = 3.4028235e38f;
    g_8a8cbc = 1.17549435e-38f;
    g_8a8cc4 = 0;
    g_8a8cc8 = 1;
    g_8a8c98 = 0;
    QueryPerformanceFrequency(&g_8a8c98);
    QueryPerformanceCounter(&g_8a8ca0);
    g_8a8c90 = g_8a8ca0;
    g_8a8cd0 = 0;
    g_95af0c++;
    do
    {
        if (PeekMessageA(&msg, 0, 0, 0, 1))
        {
            if (msg.message == 0x12)
                return;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        g_89bdb0 = g_89bd60->TestCooperativeLevel();
        if (g_89bdb0)
        {
            if (g_89bdb0 == (long)0x88760868)
            {
                if (!lost)
                {
                    lost = 1;
                }
                else
                {
                    FUN_417890(0x3c);
                    Sleep(100);
                    continue;
                }
            }
            else if (g_89bdb0 == (long)0x88760869)
            {
                FUN_417970();
                g_89bdb0 = g_89bd60->Reset(g_89bd64);
                if (!g_89bdb0)
                {
                    FUN_417a20();
                    lost = 0;
                }
                else if (g_89bdb0 != (long)0x88760868)
                {
                    return;
                }
            }
            else
            {
                return;
            }
        }
        FUN_449430();
        if ((unsigned int)FUN_455c20() > 1 || g_78026c == 0x20 || g_78026c == 0x24 || g_78026c == 0x18)
        {
            FUN_417890(0x3c);
            g_95af48 = 1;
        }
        else
        {
            g_95af48 = FUN_417890(0x3c);
            if (!g_95af48)
                g_95af48 = 1;
        }
        FUN_43fa10(g_95af48);
        for (g_8a8cdc = 0; g_8a8cdc < g_95af48; g_8a8cdc++)
        {
            FUN_453bb0();
            FUN_42f330();
            FUN_455130();
            FUN_43fa20();
            FUN_43fab0();
            FUN_480f80();
            FUN_4666a0();
        }
        g_8a8cdc = 0;
        FUN_454670();
        g_89bd60->BeginScene();
        FUN_449050();
        if (g_7f9460.FUN_55a930())
            g_7f9460.FUN_4819c0();
        g_89bd60->EndScene();
        if (g_89bd60->Present(0, 0, 0, 0) == (long)0x88760868)
            FUN_4021b0(g_624d08);
        g_95af0c++;
        FUN_44fba0(0);
        g_8a8cb4 = FUN_449df0();
        g_8a8cc0 = 0;
        if (g_8a8cb4 > g_628074)
        {
            g_8a8cc4++;
            g_8a8cc0 = 1;
        }
        if (FUN_449df0() < g_6280e8)
        {
            do
            {
                if (PeekMessageA(&msg, 0, 0, 0, 1))
                {
                    if (msg.message == 0x12)
                        return;
                    TranslateMessage(&msg);
                    DispatchMessageA(&msg);
                }
            } while (FUN_449df0() < g_6280e8);
        }
    } while (!g_8a8cac);
}

extern float g_95af40;

int FUN_417890(int frameMs)
{
    QueryPerformanceFrequency(&g_8a8c98);
    QueryPerformanceCounter(&g_8a8ca0);
    __int64 delta = g_8a8ca0 - g_8a8c90;
    g_8a8c90 = g_8a8ca0;
    __int64 acc = g_8a8cd0 + delta;
    int frames = (int)(acc * frameMs / g_8a8c98);
    g_95af40 = 1.0f;
    acc -= (__int64)frames * g_8a8c98 / frameMs;
    g_8a8cd0 = acc;
    if (!g_8a8cc8)
    {
        frames = 1;
        g_8a8cd0 = 0;
    }
    return frames;
}

struct Sprite_417a20
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual long __stdcall OnResetDevice();
};

struct Restorable_417a20
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void Restore();
};

extern const float g_625668[];
extern const float g_625658[];
extern void *g_8a89f4;
extern void *g_8a8a00;
extern unsigned char g_79fb50;
extern Sprite_417a20 *g_95b218;
extern Restorable_417a20 *g_7f94e8;
extern void *g_89f680;
extern int g_89f684;
extern int g_89f66c;
extern char g_73e2b0;
void FUN_4041e0();
void FUN_46bb90();
void FUN_477ed0();
void FUN_414c00();
void FUN_4227c0();
void FUN_42fd90();

void FUN_417a20()
{
    FUN_4041e0();
    g_89bd60->SetVertexShaderConstantF(0, g_625668, 1);
    g_89bd60->SetVertexShaderConstantF(1, g_625658, 1);
    g_89bd60->CreateCubeTexture(0x80, 1, 1, 0x15, 0, &g_8a89f4, 0);
    g_89bd60->CreateDepthStencilSurface(0x80, 0x80, 0x4b, 0, 0, 0, &g_8a8a00, 0);
    if ((g_79fb50 & 3) && g_78026c != 0x20 && g_78026c != 0xa)
    {
        FUN_46bb90();
        FUN_477ed0();
    }
    FUN_414c00();
    FUN_4227c0();
    g_95b218->OnResetDevice();
    if (g_7f94e8)
        g_7f94e8->Restore();
    g_89bd60->CreateQuery(9, &g_89f680);
    g_89f684 = 0;
    g_89f66c = 0;
    g_73e2b0 = 1;
    FUN_42fd90();
}
