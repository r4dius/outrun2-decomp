// Record board row creation (FUN_51e140).
#include "matching.h"
#include <stdio.h>
#include <string.h>

struct Rec_m3rb
{
    int time;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    unsigned char b18;
    unsigned char b19;
    char name[16];
    char pad2a[2];
};

struct Label_m3rb
{
    virtual void v0();
    virtual void v1();
    void FUN_48ef40(int);
};

struct Row_m3rb
{
    int index;
    int f4;
    float f8;
    float pos0[3];
    float pos1[3];
    float pad[3];
    int visible;
    int f34;
    int f38;
    int kind;
    int slot[8];
    char pad60[0x68 - 0x60];
    Label_m3rb place;
    char pad6c[0x4f4 - 0x6c];
    Label_m3rb name;
    char pad4f8[0x980 - 0x4f8];
    Label_m3rb time;
    char pad984[0x144c - 0x984];
};

struct Peer_m3rb
{
    int f0;
    char name[16];
    int id;
    int f18;
    unsigned char b1c;
    char pad1d[3];
    int f20;
    unsigned char b24;
    char pad25[3];
    int f28;
    int f2c;
    int f30;
    int f34;
    char pad38[0x40 - 0x38];
};

struct Peers_m3rb
{
    int FUN_494070(int);
};

struct Names_m3rb
{
    int FUN_48fa00(int, int, int, int, int);
};

struct Opt_m3rb
{
    char pad0[0x208];
    unsigned int diff;
};

struct Game_m3rb
{
    Opt_m3rb *FUN_535ef0();
};

struct Board_m3rb
{
    int count;
    Rec_m3rb rec;
    Row_m3rb rows[15];
    char pad[0x2666d - 0x30 - 15 * 0x144c];
    char b2666d;

    int FUN_51c710(int, int);
    void FUN_51e140(int kind, int a1, int a2, int a3, int a4, int a5, int a6, short idx, int a8, char net, char a10, int a11);
};

extern Peer_m3rb g_65f0c0[];

extern Names_m3rb g_659930;
extern char g_85b318;
extern char g_85b319;
extern unsigned char g_85b317;
extern char g_84b0f6;
extern char g_85b308[];
extern char g_5e7838[];
extern const float g_5e7830;
extern const float g_59dccc;
extern const float g_6282cc;

Game_m3rb *FUN_4035f0();
Rec_m3rb FUN_51d0f0(short net, short kind, short a3, short a4, short a5, short a6);
void FUN_48f280(Label_m3rb *l, const char *text, int, int);
char *FUN_51daf0(int);

// NONMATCHING: 0.63: the EXE frame is 0x2c larger (one more record temporary) and it passes the difficulty as an int, ours narrows it to short
void Board_m3rb::FUN_51e140(int kind, int a1, int a2, int a3, int a4, int a5, int a6, short idx, int a8, char net, char a10, int a11)
{
    rows[count].kind = kind;
    rows[count].f34 = 0;
    rows[count].f38 = (unsigned char)g_85b318;
    g_85b319 = net;
    if (net)
    {
        if (g_65f0c0[idx].id == -1)
            return;
        strncpy(rec.name, g_65f0c0[idx].name, 16);
        rec.time = g_65f0c0[idx].id;
        rec.fc = ((Peers_m3rb *)g_65f0c0)->FUN_494070(g_65f0c0[idx].id);
        rec.f8 = g_65f0c0[idx].f18;
        rec.f14 = g_65f0c0[idx].f20;
        rec.b18 = g_65f0c0[idx].b24;
        rec.f4 = g_65f0c0[idx].f28;
        if ((FUN_4035f0()->FUN_535ef0()->diff & 0xe0) != 0x80 && rec.f4 == 0x10)
            rows[count].f38 = 1;
        rec.b19 = g_65f0c0[idx].b1c;
        rec.f10 = 0;
    }
    else
    {
        switch ((FUN_4035f0()->FUN_535ef0()->diff >> 5) & 7)
        {
        case 0:
            break;
        case 1:
            {
                int dv = FUN_4035f0()->FUN_535ef0()->diff;
                rec = FUN_51d0f0(0, 2, (char)dv & 3, g_85b317, idx, a8);
            }
            break;
        case 2:
            {
                int dv = FUN_4035f0()->FUN_535ef0()->diff;
                rec = FUN_51d0f0(0, 3, dv & 3, g_85b317, idx, a8);
            }
            break;
        case 3:
            {
                int dv = FUN_4035f0()->FUN_535ef0()->diff;
                rec = FUN_51d0f0(0, 4, (char)dv & 3, g_85b317, idx, a8);
            }
            break;
        case 5:
            {
                int dv = FUN_4035f0()->FUN_535ef0()->diff;
                rec = FUN_51d0f0(0, 1, (char)dv & 3, g_85b317, idx, a8);
            }
            break;
        default:
            {
                int dv = FUN_4035f0()->FUN_535ef0()->diff;
                rec = FUN_51d0f0(0, 0, dv & 3, g_85b317, idx, a8);
            }
            break;
        }
    }
    rows[count].name.v1();
    FUN_48f280(&rows[count].name, net ? g_65f0c0[idx].name : rec.name, 9, -1);
    rows[count].name.FUN_48ef40(0xb);
    rows[count].time.v1();
    int s = rec.fc / 1000;
    sprintf(g_85b308, g_5e7838, (unsigned int)s / 60, s % 60, rec.fc % 1000);
    FUN_48f280(&rows[count].time, g_85b308, 9, -1);
    rows[count].time.FUN_48ef40(0xb);
    rows[count].place.v1();
    FUN_48f280(&rows[count].place, FUN_51daf0(rec.time), 9, -1);
    rows[count].place.FUN_48ef40(0xb);
    rows[count].index = count;
    rows[count].f4 = 0;
    rows[count].f8 = 0.0f;
    rows[count].pos0[0] = 0.0f;
    rows[count].pos0[1] = 0.0f;
    rows[count].pos0[2] = 0.0f;
    rows[count].pos1[0] = 0.0f;
    rows[count].pos1[1] = 0.0f;
    rows[count].pos1[2] = 0.0f;
    rows[count].pad[0] = 0.0f;
    rows[count].pad[1] = 0.0f;
    rows[count].pad[2] = 0.0f;
    rows[count].visible = 0;
    b2666d = 0;
    int r;
    switch (kind)
    {
    case 1:
    case 4:
        if (net)
            rows[count].slot[0] = FUN_51c710(7, g_659930.FUN_48fa00(rec.f4, (FUN_4035f0()->FUN_535ef0()->diff & 0xe0) == 0x80, a11, a10, g_65f0c0[idx].f2c));
        else
            rows[count].slot[0] = FUN_51c710(7, a1);
        break;
    case 0:
    case 3:
    case 5:
    case 6:
    case 7:
        if (net)
            rows[count].slot[0] = FUN_51c710(6, g_65f0c0[idx].f0 - 1);
        else
            rows[count].slot[0] = FUN_51c710(6, a1);
        b2666d = 1;
        break;
    case 2:
        if (net)
        {
            r = g_659930.FUN_48fa00(rec.f4, (FUN_4035f0()->FUN_535ef0()->diff & 0xe0) == 0x80, a11, a10, g_65f0c0[idx].f2c);
            if ((FUN_4035f0()->FUN_535ef0()->diff & 0xe0) == 0x80)
                rows[count].slot[0] = FUN_51c710(5, 0);
            else
                rows[count].slot[0] = FUN_51c710(0, r);
            rows[count].slot[1] = FUN_51c710(0xb, r);
        }
        else
        {
            rows[count].slot[0] = FUN_51c710(0, a1);
            rows[count].slot[1] = FUN_51c710(0xb, idx);
        }
        break;
    }
    rows[count].slot[2] = FUN_51c710(1, rec.b18);
    rows[count].slot[3] = FUN_51c710(2, rec.f14);
    rows[count].slot[4] = FUN_51c710(3, rec.b19);
    rows[count].slot[5] = FUN_51c710(4, rec.f8);
    if (net)
    {
        rows[count].slot[6] = FUN_51c710(5, (g_65f0c0[idx].f30 | g_65f0c0[idx].f34) ? 1 : 0);
        rows[count].slot[7] = FUN_51c710(5, 0);
        if ((FUN_4035f0()->FUN_535ef0()->diff & 0xe0) != 0x80)
        {
            if (kind == 6 || kind == 1 || kind == 4 || kind == 0)
            {
                if (rows[count].f38)
                    rows[count].slot[7] = FUN_51c710(8, 0);
                else
                    rows[count].slot[7] = FUN_51c710(9, rec.f4);
            }
            else if (kind == 7)
                rows[count].slot[7] = FUN_51c710(0xa, idx);
        }
        else if (a10)
        {
            if (kind == 2)
            {
                int v = rec.f4;
                if (FUN_4035f0()->FUN_535ef0()->diff & 3)
                    v -= 0xf;
                rows[count].slot[7] = FUN_51c710(0xa, v);
            }
            else
            {
                if (kind == 1 && g_84b0f6 == 1)
                {
                    if ((unsigned int)rec.f4 < 0x10)
                        rows[count].slot[7] = FUN_51c710(9, rec.f4);
                    else
                        rows[count].slot[7] = FUN_51c710(8, 0);
                    r = g_659930.FUN_48fa00(rec.f4, 0, a11, 0, g_65f0c0[idx].f2c);
                }
                else
                {
                    switch (g_659930.FUN_48fa00(rec.f4, 1, a11, 0, g_65f0c0[idx].f2c))
                    {
                    case 1:
                        rows[count].slot[7] = FUN_51c710(9, 1);
                        r = 1;
                        break;
                    case 2:
                        if (FUN_4035f0()->FUN_535ef0()->diff & 3)
                            rows[count].slot[7] = FUN_51c710(9, 5);
                        else
                            rows[count].slot[7] = FUN_51c710(9, 9);
                        rows[count].slot[0] = FUN_51c710(7, 2);
                        rows[count].slot[6] = FUN_51c710(5, 0);
                        goto place;
                    case 3:
                        if (FUN_4035f0()->FUN_535ef0()->diff & 3)
                            rows[count].slot[7] = FUN_51c710(9, 0xd);
                        else
                            rows[count].slot[7] = FUN_51c710(9, 7);
                        r = 3;
                        break;
                    case 4:
                        rows[count].slot[7] = FUN_51c710(9, 0xf);
                        r = 4;
                        break;
                    case 5:
                        rows[count].slot[7] = FUN_51c710(8, 0);
                        r = 5;
                        break;
                    default:
                        rows[count].slot[7] = FUN_51c710(9, 0);
                        r = 0;
                        break;
                    }
                }
                rows[count].slot[0] = FUN_51c710(7, r);
            }
            rows[count].slot[6] = FUN_51c710(5, 0);
        }
        else if (g_84b0f6 == 1)
        {
            if ((unsigned int)rec.f4 < 0x10)
                rows[count].slot[7] = FUN_51c710(9, rec.f4);
            else
                rows[count].slot[7] = FUN_51c710(8, 0);
        }
    }
    else
    {
        rows[count].slot[6] = FUN_51c710(5, a6);
        if (kind == 6 || kind == 1 || kind == 4)
        {
            if (rows[count].f38)
                rows[count].slot[7] = FUN_51c710(8, 0);
            else
                rows[count].slot[7] = FUN_51c710(9, rec.f4);
        }
        else if (kind == 7)
            rows[count].slot[7] = FUN_51c710(0xa, idx);
        else
            rows[count].slot[7] = FUN_51c710(5, 0);
    }
place:
    Row_m3rb *row = &rows[count];
    float y = (float)count * g_59dccc - g_6282cc;
    row->pos0[0] = g_5e7830;
    row->pos0[1] = y;
    row->pos0[2] = 0.0f;
    row->pos1[0] = g_5e7830;
    row->pos1[1] = y;
    row->pos1[2] = 0.0f;
    row->pad[0] = 0.0f;
    row->pad[1] = 0.0f;
    row->pad[2] = 0.0f;
    row->visible = 1;
    count++;
}
KEEP_METHOD(void, Board_m3rb, FUN_51e140, (int, int, int, int, int, int, int, short, int, char, char, int))
