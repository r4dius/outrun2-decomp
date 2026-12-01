// Network message handlers of the m3 share (hundred-and-thirty-seventh batch).
#include "matching.h"

struct Reader_m3eg
{
    char *buffer;
    int size;
    int f8;
    int pos;

    void FUN_491860(void *dst, int size);
};

struct Code_m3eg
{
    short v;

    Code_m3eg()
    {
    }

    Code_m3eg(const Code_m3eg &o)
    {
        v = o.v;
    }
};

struct Writer_m3eg
{
    virtual void write(const void *p, int size);

    char *buffer;
    int pos;
    int capacity;
    int length;
    char storage[0x518];

    Writer_m3eg()
    {
        buffer = storage;
        capacity = 0x518;
        length = 0;
        pos = 0;
    }
};

inline void put8(Writer_m3eg *s, unsigned char v)
{
    s->write(&v, 1);
}

struct Tag_m3eg
{
    short id;
    short pad2;
    short check;

    void FUN_491800(Reader_m3eg *s);
};

struct Track_m3eg
{
    char pad0[8];
    int state;
    char padc[0x248 - 0xc];
    short tag;

    void FUN_4f46a0(Code_m3eg);
    void FUN_4f4590();
    void FUN_4f4790(Writer_m3eg *w);
    void FUN_4f4950(Reader_m3eg *s);
    void FUN_4f4cd0(int);
    void FUN_4f4ed0(Writer_m3eg *w);
};

struct Net_m3eg
{
    char pad0[6];
    char dirty;
    char pad7[0x51];
    Track_m3eg *self;
    Track_m3eg *peer;
    char pad60[8];
    int best[7];
    char done;
    char pad85[0x1f];
    int target;

    Track_m3eg *FUN_453e70(int);
    Track_m3eg *FUN_453df0();
};

struct Menu_m3eg
{
    int mode;
    int sub;

    void FUN_48f8e0();
};

extern Net_m3eg *g_7d68ac;
Net_m3eg **g_7d68ac_addr = &g_7d68ac;
extern int g_7d68a8;
extern Menu_m3eg g_830bf0;
char FUN_430780(Reader_m3eg *s);

struct Obj_491860;
struct Buffer_515660;
struct Reader_5156a0;
struct Reader_m3be;
struct Stream_491860;
bool FUN_5153e0(Obj_491860 *o);
bool FUN_515410(Obj_491860 *o);
bool FUN_515440(Reader_m3be *r);
char FUN_5155a0(Reader_m3eg *r);
bool FUN_515660(Buffer_515660 *b);
char FUN_5156a0(Reader_5156a0 *r);
char FUN_515780(Stream_491860 *s);

typedef char (*Check_m3eg)(Reader_m3eg *);

void FUN_5152b0(Reader_m3eg *s)
{
    int v;
    s->FUN_491860(&v, 4);
    g_7d68a8 = v;
    g_7d68ac->peer->FUN_4f4950(s);
    Track_m3eg *t = g_7d68ac->self;
    if (!t->state)
    {
        t->state = 2;
        g_7d68ac->dirty = 1;
    }
    else
        g_7d68ac->dirty = 1;
}

void FUN_515300(Reader_m3eg *s)
{
    int save = s->pos;
    unsigned short id;
    s->FUN_491860(&id, 2);
    s->pos = save;
    Track_m3eg *t = g_7d68ac->FUN_453e70(id);
    if (!t)
    {
        t = g_7d68ac->FUN_453df0();
        if (!t)
            return;
    }
    t->FUN_4f4950(s);
}

void FUN_515350(Reader_m3eg *s)
{
    int count;
    s->FUN_491860(&count, 4);
    if (s->pos >= s->size)
        g_7d68ac->target = -1;
    else
    {
        unsigned short id;
        s->FUN_491860(&id, 2);
        g_7d68ac->target = id;
    }
    Net_m3eg *n = g_7d68ac;
    int sum = 0;
    for (int i = 0; i < 7; i++)
        sum += n->best[i];
    if (count > sum)
        n->done = 1;
}

// NONMATCHING: register-convention cluster: conventions reproduce (stream in esi/eax) but register choices differ (index in edi instead of ebx, net pointer in eax instead of ecx)
void FUN_5157b0(Reader_m3eg *s, int idx, Check_m3eg check)
{
    int v;
    s->FUN_491860(&v, 4);
    if (!g_7d68ac->self->state)
        return;
    if (g_7d68ac->best[idx] < v && check(s))
        g_7d68ac->best[idx] = v;
}

// NONMATCHING: register-convention cluster: conventions reproduce (stream in esi/eax) but register choices differ (index in edi instead of ebx, net pointer in eax instead of ecx)
void FUN_515b60(Reader_m3eg *s)
{
    Code_m3eg id;
    s->FUN_491860(&id, 2);
    g_7d68ac->self->FUN_4f46a0(id);
    g_7d68ac->self->FUN_4f4590();
    Tag_m3eg tag;
    tag.check = (short)0xa1ef;
    tag.FUN_491800(s);
    if (g_7d68ac->self->tag != tag.id)
        g_7d68ac->self->tag = tag.id;
    Writer_m3eg w;
    put8(&w, 0xc);
    g_7d68ac->self->FUN_4f4790(&w);
    g_7d68ac->peer->FUN_4f4ed0(&w);
}

// NONMATCHING: register-convention cluster: conventions reproduce (stream in esi/eax) but register choices differ (index in edi instead of ebx, net pointer in eax instead of ecx)
char FUN_515c30(int msg, Reader_m3eg *s)
{
    if (g_7d68ac->self->state == 7 || g_7d68ac->peer->state == 7)
        return 0;
    switch (msg)
    {
    case 0:
        FUN_5157b0(s, 0, (Check_m3eg)FUN_5153e0);
        return 1;
    case 1:
        FUN_5157b0(s, 1, (Check_m3eg)FUN_515410);
        return 1;
    case 2:
        FUN_5157b0(s, 2, (Check_m3eg)FUN_515440);
        return 1;
    case 3:
        FUN_5157b0(s, 3, FUN_5155a0);
        return 1;
    case 4:
        FUN_5157b0(s, 4, (Check_m3eg)FUN_515660);
        return 1;
    case 5:
        FUN_5157b0(s, 5, (Check_m3eg)FUN_5156a0);
        return 1;
    case 6:
        FUN_5157b0(s, 6, (Check_m3eg)FUN_515780);
        return 1;
    case 11:
        FUN_515b60(s);
        return 1;
    case 13:
        FUN_5152b0(s);
        return 1;
    case 14:
        FUN_515300(s);
        return 1;
    case 15:
        FUN_515350(s);
        return 1;
    case 17:
        switch (FUN_430780(s))
        {
        case 0:
            g_7d68ac->peer->FUN_4f4cd0(5);
            return 1;
        case 1:
            g_7d68ac->peer->FUN_4f4cd0(5);
            g_830bf0.FUN_48f8e0();
            g_830bf0.mode = 7;
            g_830bf0.sub = 5;
            return 1;
        case 2:
            g_7d68ac->peer->FUN_4f4cd0(5);
            g_830bf0.FUN_48f8e0();
            g_830bf0.mode = 7;
            g_830bf0.sub = 6;
            return 1;
        case 3:
            g_7d68ac->peer->FUN_4f4cd0(5);
            g_830bf0.FUN_48f8e0();
            g_830bf0.sub = 7;
            g_830bf0.mode = 7;
            return 1;
        case 4:
            g_7d68ac->peer->FUN_4f4cd0(5);
            g_830bf0.FUN_48f8e0();
            g_830bf0.sub = 8;
            g_830bf0.mode = 7;
            return 1;
        }
        return 1;
    case 20:
        return 1;
    }
    return 0;
}
KEEP_FUNCTION(FUN_515c30)
