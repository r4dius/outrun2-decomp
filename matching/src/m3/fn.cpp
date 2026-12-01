// Game functions of the m3 share (batch fn).
#include "matching.h"

struct Buffer_m3fn
{
    char *buffer;
    int pos;
    int capacity;
    int length;

    Buffer_m3fn(char *buf, int size)
    {
        buffer = buf;
        capacity = size;
        length = 0;
        pos = 0;
    }
};

struct Writer_m3fn : Buffer_m3fn
{
    virtual void write(const void *p, int size);

    char storage[0x518];

    Writer_m3fn() : Buffer_m3fn(storage, 0x518)
    {
    }
    void FUN_4918a0(int tag, int v);
};

struct Storage_430ac0
{
    char *data;
    int length;
    int capacity;
    int f10;

    Storage_430ac0(char *p, int n)
    {
        data = p;
        capacity = n;
        f10 = 0;
        length = 0;
    }
};

struct Buffer_430ac0 : Storage_430ac0
{
    __declspec(dllexport) Buffer_430ac0();
    virtual void v0(const void *p, int size);

    char storage[0x518];
};

struct Sub_m3fn
{
    void FUN_4917d0(Writer_m3fn *w);
};

struct Track_m3fn
{
    unsigned short code;
    char pad2[6];
    int state;
    char padc[0x238];
    Sub_m3fn sub;
    char pad245[0xf];
    int timeout;
    char pad258[0x30];
    int sent;
    char pad28c[4];
    int idle;

    bool FUN_4f4b90();
    unsigned int FUN_4f4700();
    void FUN_4f4cd0(int);
    void FUN_4f4ed0(void *w);
};

struct Net_m3fn
{
    char pad0[0x58];
    Track_m3fn *self;
    Track_m3fn *peer;
    int count;
    char pad64[4];
    int best[7];
    char dirty;
    char pad85;
    unsigned short ids[4];
    char pad8e[0xa];
    int players;
};

struct Slot_m3fn
{
    unsigned short a;
    unsigned short b;
    int key;
    char pad8[0xc];
};

extern Net_m3fn *g_7d68ac;
Net_m3fn **g_7d68ac_addr_fn = &g_7d68ac;
extern int g_7d68a4;
extern int g_7d6888;
extern char g_98a650[];
extern int g_98a644;
extern Slot_m3fn g_7d68e0[];

int FUN_43fa00();

static inline void put8(Writer_m3fn *w, unsigned char v)
{
    w->write(&v, 1);
}

static inline void put32(Writer_m3fn *w, int v)
{
    w->write(&v, 4);
}

static inline void bput8(Buffer_430ac0 *b, unsigned char v)
{
    b->v0(&v, 1);
}

static inline void bput32(Buffer_430ac0 *b, int v)
{
    b->v0(&v, 4);
}

static inline void bput16(Buffer_430ac0 *b, int v)
{
    b->v0(&v, 2);
}

// NONMATCHING: frame is 4 bytes larger than the EXE's 0x538 (one more temporary slot), so every stack offset is shifted
bool FUN_515800()
{
    Track_m3fn *t = g_7d68ac->peer;
    if (t->state == 7)
        return false;
    if (!g_7d68ac->self->state)
    {
        if (t->idle > 4)
        {
            Writer_m3fn w;
            put8(&w, 10);
            put32(&w, g_7d6888);
            put8(&w, 1);
            put8(&w, (char *)g_7d68ac == g_98a650 ? g_98a644 < 0 : 0);
            g_7d68ac->self->sub.FUN_4917d0(&w);
            t->FUN_4f4ed0(&w);
            t->idle = 0;
        }
        return true;
    }
    t->timeout += FUN_43fa00();
    if (t->timeout >= 300)
    {
        t->FUN_4f4cd0(0);
        return false;
    }
    bool ch = t->FUN_4f4b90();
    if (g_7d68ac->dirty || g_7d68ac->ids[0] || g_7d68ac->ids[1] || g_7d68ac->ids[2] || g_7d68ac->ids[3])
    {
        if (ch && t->sent > 7)
        {
            Buffer_430ac0 b;
            bput8(&b, 8);
            int i;
            for (i = 0; i < 7; i++)
                bput32(&b, g_7d68ac->best[i]);
            for (i = 0; i < 4; i++)
            {
                unsigned short v = g_7d68ac->ids[i];
                if (v)
                {
                    bput16(&b, v);
                    g_7d68ac->ids[i] = 0;
                }
            }
            t->FUN_4f4ed0(&b);
            g_7d68ac->dirty = 0;
            t->sent = 0;
        }
    }
    if ((ch && t->idle > 10) || g_7d68ac->players < 6)
    {
        Writer_m3fn w;
        put8(&w, 0x10);
        put8(&w, g_7d68ac->self->FUN_4f4700());
        int j;
        for (j = 0; j < g_7d68ac->count; j++)
        {
            if (g_7d68e0[j].key >= 0)
            {
                unsigned short code = g_7d68ac->self->code;
                if ((g_7d68e0[j].a & 0xfffc) == code || (g_7d68e0[j].b & 0xfffc) == code)
                    w.FUN_4918a0(j + g_7d68a4 % 3 * 20, g_7d68e0[j].key);
            }
        }
        t->FUN_4f4ed0(&w);
        t->idle = 0;
    }
    return true;
}
KEEP_FUNCTION(FUN_515800)
