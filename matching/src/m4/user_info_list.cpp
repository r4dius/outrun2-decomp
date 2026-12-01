// flags: /O2 /Ob1 /GL /Gy /EHsc
#include "matching.h"
// Fixed array of lobby user infos.

struct BitBuffer_4324a0
{
    void FUN_523cd0(int type);
    void FUN_5236e0(const void *data, int bits);
};

struct C_527b20
{
    void FUN_527be0(BitBuffer_4324a0 *b);

    C_527b20();
    C_527b20(const void *id, int flags);
    virtual ~C_527b20();
};

struct Reader_4325b0
{
    virtual ~Reader_4325b0();
    int refs;

    char FUN_523580(int kind);
    char FUN_523300(void *out, int bits);
    char FUN_52b9f0(char *out, int size);
};

struct ReaderPtr_4325b0
{
    Reader_4325b0 *p;

    ReaderPtr_4325b0(const ReaderPtr_4325b0 &o) : p(o.p)
    {
        if (p)
            p->refs++;
    }
    ~ReaderPtr_4325b0()
    {
        Reader_4325b0 *q = p;
        if (q && --q->refs == 0)
        {
            delete p;
            p = 0;
        }
    }
};

typedef ReaderPtr_4325b0 Buffer_432940;

char __stdcall FUN_4325b0(ReaderPtr_4325b0 r, int *out);

static inline bool ReadUInt64_432640(Reader_4325b0 *r, void *out)
{
    return r->FUN_523580(10) && r->FUN_523300(out, 0x40);
}

struct C_627d20 : C_527b20
{
    C_627d20();
    C_627d20(const void *id, int a, int b, int c, int d, int e, int f, int g, int h, bool local);
    virtual ~C_627d20();
    static void operator delete(void *p);
    virtual void FUN_4324a0(BitBuffer_4324a0 *b);
    virtual bool FUN_432640(Buffer_432940 buffer);
    char *at(int offset)
    {
        return (char *)this + offset;
    }

    char pad4[0x64];
    int f68;
    int f6c;
    int values[8];
    bool local;
    char pad91[0xe8 - 0x91];
};

C_627d20::C_627d20(const void *id, int a, int b, int c, int d, int e, int f, int g, int h, bool local)
    : C_527b20(id, 0), f68(0), f6c(0)
{
    values[0] = a;
    values[1] = b;
    values[2] = c;
    values[3] = d;
    values[4] = e;
    values[5] = f;
    values[6] = g;
    values[7] = h;
    this->local = local;
}

struct C_527e20
{
    C_527e20();
    virtual ~C_527e20();
    bool FUN_527e60(unsigned int size, Buffer_432940 buffer);

    int pad4;
};

struct C_627d38 : C_527e20
{
    C_627d38(bool local);
    static void operator delete(void *p);
    bool FUN_432940(unsigned int size, Buffer_432940 buffer);

    int count;
    int padc;
    C_627d20 users[16];
};

C_627d38::C_627d38(bool local)
    : count(0)
{
    for (int i = 0; i < 16; i++)
        users[i].local = local;
}

static inline void WriteUInt32_4324a0(BitBuffer_4324a0 *b, unsigned int value)
{
    b->FUN_523cd0(8);
    unsigned int bits = value;
    b->FUN_5236e0(&bits, 32);
}

static inline void WriteUInt64_4324a0(BitBuffer_4324a0 *b, unsigned __int64 value)
{
    b->FUN_523cd0(9);
    unsigned __int64 bits = value;
    b->FUN_5236e0(&bits, 64);
}

void C_627d20::FUN_4324a0(BitBuffer_4324a0 *b)
{
    C_527b20::FUN_527be0(b);
    WriteUInt32_4324a0(b, values[0]);
    WriteUInt32_4324a0(b, values[1]);
    WriteUInt32_4324a0(b, values[2]);
    WriteUInt32_4324a0(b, values[3]);
    WriteUInt32_4324a0(b, values[4]);
    WriteUInt32_4324a0(b, values[5]);
    if (local)
    {
        WriteUInt64_4324a0(b, *(unsigned __int64 *)&values[6]);
    }
}
KEEP_METHOD(void, C_627d20, FUN_4324a0, (BitBuffer_4324a0 *))

bool C_627d38::FUN_432940(unsigned int size, Buffer_432940 buffer)
{
    bool ok = C_527e20::FUN_527e60(size, buffer);
    if (size > 0)
    {
        count = size;
        for (unsigned int i = 0; i < size; i++)
        {
            if (!ok)
                break;
            ok = users[i].FUN_432640(buffer);
        }
    }
    return ok;
}
KEEP_METHOD(bool, C_627d38, FUN_432940, (unsigned int, Buffer_432940))

// NONMATCHING: EXE materialises each inlined read result (mov al,1 / xor al,al) before testing it
bool C_627d20::FUN_432640(Buffer_432940 buffer)
{
    Reader_4325b0 *r = buffer.p;
    bool ok = ReadUInt64_432640(r, at(0x98)) && ReadUInt64_432640(r, at(0x10)) && ReadUInt64_432640(r, at(0x68)) &&
              r->FUN_52b9f0(at(0xa0), 0x40) && FUN_4325b0(buffer, &values[0]) && FUN_4325b0(buffer, &values[1]) &&
              FUN_4325b0(buffer, &values[2]) && FUN_4325b0(buffer, &values[3]) && FUN_4325b0(buffer, &values[4]) &&
              FUN_4325b0(buffer, &values[5]);
    if (ok && local)
        ok = ReadUInt64_432640(r, at(0x88));
    return ok;
}
KEEP_METHOD(bool, C_627d20, FUN_432640, (Buffer_432940))
