#include "matching.h"
#include <string.h>

// NONMATCHING: EXE loads mask into eax before the outer jump table (hoisted for all cases); 3052 loads it in each case
int FUN_4b1680(int bits, int count)
{
    int mask = bits;
    switch (count)
    {
    case 0:
        switch (mask)
        {
        default:
            return 0;
        }
    case 1:
        switch (mask)
        {
        case 0:
        case 2:
        case 4:
        case 6:
        case 8:
        case 10:
        case 12:
        case 14:
            return 1;
        case 1:
        case 3:
        case 5:
        case 7:
        case 9:
        case 11:
        case 13:
        case 15:
            return 2;
        }
        break;
    case 2:
        switch (mask)
        {
        case 0:
        case 4:
        case 8:
        case 12:
            return 3;
        case 1:
        case 2:
        case 5:
        case 6:
        case 9:
        case 10:
        case 13:
        case 14:
            return 4;
        case 3:
        case 7:
        case 11:
        case 15:
            return 5;
        }
        break;
    case 3:
        switch (mask)
        {
        case 0:
        case 8:
            return 6;
        case 1:
        case 2:
        case 4:
        case 9:
        case 10:
        case 12:
            return 7;
        case 3:
        case 5:
        case 6:
        case 11:
        case 13:
        case 14:
            return 8;
        case 7:
        case 15:
            return 9;
        }
        break;
    case 4:
        switch (mask)
        {
        case 0:
            return 10;
        case 1:
        case 2:
        case 4:
        case 8:
            return 11;
        case 3:
        case 5:
        case 6:
        case 9:
        case 10:
        case 12:
            return 12;
        case 7:
        case 11:
        case 13:
        case 14:
            return 13;
        case 15:
            return 14;
        }
        break;
    }
    return 15;
}

KEEP_FUNCTION(FUN_4b1680)
struct Rec_480bc0
{
    int magic;
    char pad4[8];
    int length;
    char pad10[0x24 - 0x10];
    short version;
    unsigned short sum;
};

extern char g_813730;
extern unsigned char g_80fb45;
extern unsigned char g_813738;
extern int g_813734;
extern char g_62563c[];
void FUN_480130(char *name, int course, char id, char flags, char def, int key);
void FUN_416930(Rec_480bc0 *, int, int, int, unsigned char, unsigned char, int, int, int);
unsigned short FUN_449a80(Rec_480bc0 *, int);
void *FUN_4239c0(char *, const char *);
int FUN_423f10(void *);
void FUN_423cb0(Rec_480bc0 *, int, int, void *);
void FUN_423bd0(void *);

// NONMATCHING: after the CRC retry the EXE pushes the FUN_4239c0 arguments inside the memset and keeps the length in eax (0.92)
void FUN_480bc0(Rec_480bc0 *rec, int key, char course, int id, int flags)
{
    char name[0x100];
    memset(rec, 0, 0xfd4);
    rec->magic = 0;
    FUN_480130(name, course, id, flags, 0, key);
    FUN_416930(rec, 0xfd4, 1, g_813730, g_80fb45, g_813738, flags, g_813734, key);
    if (rec->magic == 0x544f4851 && rec->version == 0x132)
    {
        unsigned short sum = rec->sum;
        rec->sum = 0xffff;
        unsigned short check = FUN_449a80(rec, rec->length + 0x40);
        rec->sum = sum;
        if (check == sum)
            return;
        rec->magic = 0;
    }
    FUN_480130(name, 0, 0, flags, 1, key);
    memset(rec, 0, 0xfd4);
    void *f = FUN_4239c0(name, g_62563c);
    if (f)
    {
        int n = FUN_423f10(f);
        FUN_423cb0(rec, n, 1, f);
        FUN_423bd0(f);
        unsigned short sum = rec->sum;
        rec->sum = 0xffff;
        unsigned short check = FUN_449a80(rec, 0xfd4);
        rec->sum = sum;
        if (check == sum)
            return;
    }
    rec->magic = 0;
}

KEEP_FUNCTION(FUN_480bc0)

struct Menu_48f8e0
{
    int state;
    int f4;

    void FUN_48f8e0();
};

struct Rect_b27
{
    int x0, y0, x1, y1;
};

struct Session_491cd0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7(int);

    int FUN_453df0();
};

struct Peer_491cd0
{
    char pad[8];
    int busy;
};

struct Host_491cd0
{
    char pad[0x244];
    char list[1];

    void FUN_4917a0(void *, unsigned short, int, int);
};

struct Data_7d68ac
{
    char pad[0x58];
    Peer_491cd0 *local;
    Host_491cd0 *host;
};

struct Server_659930
{
    int count;
    int cur;
    int found;
    int index;

    void FUN_48ff00(int);
};

struct Slot_7dbddc
{
    int used;
    char pad[0x90 - 4];
};

struct Game_4035f0
{
    int FUN_442ef0();
};

extern Data_7d68ac *g_7d68ac_d491cd0;
extern Menu_48f8e0 g_830bf0;
extern int g_830bf4;
extern int g_68c81c;
extern Server_659930 g_659930_s491cd0;
extern Slot_7dbddc g_7dbddc[];
extern unsigned short g_7d6898;
extern char g_7d689c[];
Game_4035f0 *FUN_4035f0();

struct Lobby_491cd0
{
    int f0;
    Menu_48f8e0 menu;
    char pad0c[0x14 - 0xc];
    int state;
    int timer;

    void FUN_491cd0();
};

void Lobby_491cd0::FUN_491cd0()
{
    switch (state)
    {
    case 5:
    {
        Session_491cd0 *s = (Session_491cd0 *)g_7d68ac_d491cd0;
        s->v7(0);
        g_7d68ac_d491cd0->host = (Host_491cd0 *)((Session_491cd0 *)g_7d68ac_d491cd0)->FUN_453df0();
        ((Host_491cd0 *)g_7d68ac_d491cd0->host->list)->FUN_4917a0(g_7d689c, g_7d6898, 0, 0);
        state = 6;
        timer = 0;
        break;
    }
    case 6:
    {
        Peer_491cd0 *peer = g_7d68ac_d491cd0->local;
        if (peer && peer->busy)
        {
            state = 7;
            menu.FUN_48f8e0();
            return;
        }
        if (g_830bf0.state == 0 || g_830bf0.state == 1)
        {
            if (++timer <= 600)
                return;
            if (FUN_4035f0()->FUN_442ef0() == 7 && g_68c81c == 0)
            {
                state = 0;
                menu.FUN_48f8e0();
                for (++g_659930_s491cd0.cur; g_659930_s491cd0.cur < g_659930_s491cd0.count; g_659930_s491cd0.cur++)
                {
                    if (g_7dbddc[g_659930_s491cd0.cur].used)
                        break;
                }
                if (g_659930_s491cd0.cur < g_659930_s491cd0.count)
                {
                    g_659930_s491cd0.found = g_659930_s491cd0.count;
                    g_659930_s491cd0.index = g_659930_s491cd0.cur;
                    g_659930_s491cd0.FUN_48ff00(0x21);
                }
                else
                {
                    g_659930_s491cd0.found = 0;
                    g_659930_s491cd0.index = 0;
                    g_659930_s491cd0.FUN_48ff00(0x22);
                }
                return;
            }
            g_830bf0.FUN_48f8e0();
            g_830bf0.state = 7;
            g_830bf4 = 9;
        }
        state = 0;
        menu.FUN_48f8e0();
        break;
    }
    }
}

KEEP_METHOD(void, Lobby_491cd0, FUN_491cd0, ())

struct Elem_492280
{
    char pad[0x18];
    Rect_b27 rect;
};

struct Item_989330_b27
{
    char pad[0x10];
    Rect_b27 rect;
    char pad20[0x30 - 0x20];
};

struct Block_492280
{
    int data[0x2e];
};

extern int g_98a5f0;
extern Item_989330_b27 g_989330_b27[];
extern void *g_7d68ac_v492280;
int FUN_454800(void *, void *, int, int);

struct Panel_492280
{
    Block_492280 blocks[1];
    char padb8[0x4d48 - 0xb8];
    Rect_b27 rects[100];

    void FUN_491f80(Rect_b27, void **);
    void FUN_491e70(void *, void *, Elem_492280 *, Rect_b27);
    void FUN_492280(int idx, char online, int mode);
};

// NONMATCHING: EXE tail-merges the two FUN_454800 calls and keeps rects[idx].x0/y0 in edx/esi across the loop
void Panel_492280::FUN_492280(int idx, char online, int mode)
{
    if (online)
    {
        void *found;
        Elem_492280 *elems[16];
        void *groups[16];
        int n;
        if (g_7d68ac_v492280)
        {
            switch (mode)
            {
            case 0:
                n = FUN_454800(elems, groups, 3, 0);
                break;
            case 1:
                n = FUN_454800(elems, groups, 4, 0);
                break;
            }
        }
        else
            n = 0;
        for (int j = 0; j < n; j++)
        {
            if (elems[j]->rect.x0 == rects[idx].x0 && elems[j]->rect.y0 == rects[idx].y0)
            {
                FUN_491f80(elems[j]->rect, &found);
                FUN_491e70(found, groups[j], elems[j], elems[j]->rect);
                return;
            }
        }
        return;
    }
    for (int i = 0; i < g_98a5f0; i++)
    {
        if (g_989330_b27[i].rect.x0 == rects[idx].x0 && g_989330_b27[i].rect.y0 == rects[idx].y0)
        {
            blocks[0] = blocks[i + 1];
            return;
        }
    }
}

KEEP_METHOD(void, Panel_492280, FUN_492280, (int, char, int))
