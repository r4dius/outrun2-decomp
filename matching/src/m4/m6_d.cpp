// Race HUD initialisation and the time difference display.
#include "matching.h"
#include <stdio.h>
#include <string.h>

extern int g_7c24bc;
extern int g_84477c;
extern int g_844778;
extern int g_842c0c;
extern int g_8447f8;
extern int g_8446ec;
extern int g_8446d0;
extern int g_8447ac_arr[14];
extern float g_688b30;
extern int g_8446c8;
extern int g_8446e4;
extern short g_8446e8;
extern short g_8447f4;
extern int g_842bf0;
extern short g_8447a4;
extern int g_8447e4;
extern int g_844844;
extern int g_84488c;
extern int g_680ad4;
extern int g_8447fc_slots[];
extern short g_844708;
extern unsigned short g_844900;
extern int g_8447f0;
extern int g_844904;
extern int g_842c10;
extern int g_688b34;
extern int g_8428b8_buf[0x78];

struct Hint_8444d4
{
    int id;
    char pad[0x20];
};

extern Hint_8444d4 g_8444d4_hints[10];
extern int g_8448a8;
extern int g_842a98;
extern int g_844700;
extern int g_8446fc;
extern int g_8446c0;
extern float g_8448b0;
extern float g_8448b4;
extern float g_8448b8;
extern float g_8448bc;
extern float g_8448c0;
extern float g_8448c4;
extern float g_8448c8;
extern float g_8448cc;
extern float g_8448d0;
extern float g_8448d4;
extern float g_8448d8;
extern float g_8448dc;
extern float g_8448e0;
extern float g_8448e4;
extern float g_8448e8;
extern float g_8448ec;
extern float g_8448f0;
extern float g_8448f4;
extern float g_8448f8;
extern float g_8448fc;
extern float g_8446c4;

void FUN_4b8e40();
void FUN_45e0f0();
void FUN_4ba690();
void FUN_4bc390();
void FUN_4bc5b0();

// NONMATCHING: the EXE copies -1 into eax for the 8447ac stores; ours stores esi directly
void FUN_4bc9e0()
{
    float scale;
    int i;
    g_84477c = 0;
    if (!g_7c24bc)
    {
        scale = 1.0f;
        g_844778 = 0x2c00af;
        g_842c0c = 0x2c00ae;
    }
    else
    {
        scale = 0.6215f;
        g_844778 = 0x2c00b1;
        g_842c0c = 0x2c00b0;
    }
    g_8446d0 = g_8446ec = g_8447f8 = 1;
    for (i = 0; i < 14; i++)
        g_8447ac_arr[i] = -1;
    g_688b30 = scale;
    g_8446c8 = 0;
    g_8446e4 = 0;
    g_8446e8 = 0;
    g_8447f4 = 0;
    g_842bf0 = -1;
    g_8447a4 = 0;
    g_8447e4 = -1;
    g_844844 = -1;
    g_84488c = -1;
    for (i = 0; i < g_680ad4; i++)
        g_8447fc_slots[i] = 0;
    FUN_4b8e40();
    g_844708 = 0;
    g_844900 = 0;
    g_8447f0 = 0;
    g_844904 = 0;
    g_842c10 = 0;
    FUN_45e0f0();
    g_688b34 = -1;
    FUN_4ba690();
    FUN_4bc390();
    FUN_4bc5b0();
    memset(g_8428b8_buf, 0, sizeof(g_8428b8_buf));
    for (i = 0; i < 10; i++)
        g_8444d4_hints[i].id = -1;
    g_8448a8 = -1;
    g_842a98 = -1;
    g_844700 = -1;
    g_8446fc = 0;
    g_8446c0 = 0;
    g_8448fc = g_8448f8 = g_8448f4 = g_8448f0 = g_8448ec = g_8448e8 = g_8448e4 = g_8448e0 = g_8448dc = g_8448d8 = g_8448d4 = g_8448d0 = g_8448cc = g_8448c8 = g_8448c4 = g_8448c0 = g_8448bc = g_8448b8 = g_8448b4 = g_8448b0 = 0.0f;
    g_8446c4 = 0.0f;
}

extern int g_780258;
extern unsigned short g_844738_time[4];
extern int g_5c6fe0[];
extern int g_688b48;

struct Race_799d18
{
    char pad0[0x68];
    int course;
};

extern Race_799d18 *g_799d18;

struct Stage_7f257c
{
    int count;
    char pad[0x40];
};

extern Stage_7f257c g_7f257c_stages[];

int FUN_43fa00_u2();
void FUN_4ba7b0();
void FUN_4b9320(int hidden, unsigned short *t);
int FUN_44c940(int);
int FUN_45df90(int);
void FUN_429530(int id, float x, float y, int a, int b);
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42ccb0(int);
void FUN_42cc00(int, int);
void FUN_42cce0(const char *);
void FUN_4ba9d0(int font, int x, int y, const char *text, int a, float scale);

// NONMATCHING: the EXE loads g_8446e8 into cx once and reuses it in case 0; ours reloads it
void FUN_4bd0a0()
{
    char sign[12];
    char text[12];
    int variant = g_780258;
    if (variant == 5 || g_8446e8 <= 0)
        return;
    switch (variant)
    {
    case 2:
    {
        int stage = FUN_44c940(g_799d18->course) - 1;
        int diff = FUN_45df90(stage);
        int x = 0x163;
        FUN_429530(g_5c6fe0[stage], 0.0f, 0.0f, 2, 1);
        if (diff < 0)
        {
            int sx;
            diff = -diff;
            sprintf(sign, "%d", diff);
            if (diff >= 1000)
            {
                sx = 0x154;
                x = 0x173;
            }
            else
                sx = 0x184 - strlen(sign) * 16;
            FUN_42ca60(3);
            FUN_42cc60(1.0f, 1.0f);
            FUN_42ccb0(1);
            FUN_42cc00(sx, g_688b48 - 0x10);
            FUN_42cce0("-");
        }
        sprintf(text, "%4d", diff);
        FUN_4ba9d0(10, x, g_688b48, text, 9, 1.0f);
        if (g_7f257c_stages[stage].count > 0)
            FUN_429530(0x2b0016, 40.0f, -10.0f, 2, 1);
        break;
    }
    case 0:
    {
        int left = g_8446e8;
        if ((unsigned int)(left - 0xd2) < (unsigned int)FUN_43fa00_u2())
            FUN_4ba7b0();
    }
    case 1:
        FUN_4b9320(variant, g_844738_time);
        break;
    }
}
