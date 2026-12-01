#include "matching.h"
#include <string.h>

struct Request_45a310
{
    int mode;
    int players;
    int course;
    int pad0c[3];
    int port;
    int version;
    const char *name;
    int one;
    int addr;
    int mask;
    int pad30[8];
    int lap;
    int pad54[2];
};

struct Reply_45a310
{
    int f0;
    char status;
    char pad5[3];
    char course;
    char pad9[3];
};

extern int g_7df34c;
extern int g_7edf98;
extern int g_7edf9c;
extern int g_7edfa0;
extern int g_7edfa4;
extern int g_7edfa8;
extern int g_7edfac;
extern int g_680ad4;
extern char g_7df10a;
extern signed char g_7df10b;
extern signed char g_7df10c;
extern char g_7df10d;
extern char g_7df10e;
extern char g_7df109;
extern char g_7df1bc;
extern char g_7df1bd;
extern int g_7de38c;
extern int g_7ee20c;
extern int g_63e0b4;
extern int g_63e0b8;
extern char g_5a4742[];
extern int g_7dd13c;
extern int g_7f1888;
extern int g_7f1884;
extern int g_7f1930;
extern int g_7e16c0;
extern int g_7dece0;
int FUN_42e020_n();
int FUN_47f110_n(void *);
int FUN_42e0a0();
void FUN_455010();
void FUN_42e060();
void FUN_49a650_n(Reply_45a310 *);
void FUN_4550f0();
int FUN_42e050();
int FUN_42e030_n(int);
void FUN_455730();
int FUN_458d10();
int FUN_455a00();

union Buffer_45a310
{
    Request_45a310 req;
    Reply_45a310 reply;
};

// NONMATCHING: the EXE keeps 1 in esi for the request setup and state stores
int FUN_45a310()
{
    int result;
    Buffer_45a310 buf;
    int done = 0;
    if (!g_7df34c)
        return 1;
    switch (g_7edf98)
    {
    case 0:
        g_7edfa0 = done;
        g_7edfa4 = done;
        g_7edf9c = g_7df34c != 1;
        if (!FUN_42e020_n())
            goto retry;
        memset(&buf.req, 0, sizeof(buf.req));
        buf.req.mode = g_7edf9c;
        buf.req.course = g_7df10b;
        buf.req.addr = g_63e0b4;
        buf.req.players = g_680ad4;
        buf.req.port = 0xc500;
        buf.req.version = 0x6829;
        buf.req.name = g_5a4742;
        buf.req.one = 1;
        buf.req.mask = g_63e0b8;
        buf.req.lap = g_7df10c;
        FUN_47f110_n(&buf.req);
        g_7edf98 = 1;
        break;
    case 1:
        if (!FUN_47f110_n(&result))
        {
        retry:
            g_7edfa8 = 600;
            g_7edf98 = 2;
            break;
        }
        if (result == done)
        {
            g_7edfa8 = 300;
            g_7edf98 = 3;
            break;
        }
        g_7edfa4++;
        break;
    case 2:
        g_7edfa0 = FUN_42e0a0();
        FUN_455010();
        if (--g_7edfa8 > done)
            break;
        FUN_42e060();
        g_7edf98 = done;
        break;
    case 3:
        FUN_49a650_n(&buf.reply);
        g_7df10b = buf.reply.course;
        g_7df10a = buf.reply.status;
        if (buf.reply.status == 1)
            g_7df34c = done;
        FUN_4550f0();
        if (--g_7edfa8 > done)
            break;
        g_7edf98 = 4;
        break;
    case 4:
        g_7dd13c = FUN_42e050();
        g_7f1888 = FUN_42e050();
        g_7f1884 = FUN_42e030_n(g_7df10b);
        g_7f1930 = FUN_42e030_n(g_7df10b);
        g_7e16c0 = FUN_42e030_n(done);
        g_7dece0 = FUN_42e030_n(-1);
        g_7df1bc = (char)done;
        g_7df1bd = (char)done;
        g_7df10e = (char)done;
        g_7de38c = done;
        g_7ee20c = done;
        g_7df109 = (char)done;
        g_7df10d = 1;
        FUN_455730();
        g_7edf98 = 5;
        g_7edfac = 10;
        break;
    case 5:
        if (FUN_458d10() && --g_7edfac <= done)
            g_7edf98 = 6;
        break;
    case 6:
        if (FUN_455a00())
            done = 1;
        break;
    }
    return done;
}

KEEP_FUNCTION(FUN_45a310)
