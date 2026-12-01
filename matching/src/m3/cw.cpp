// Game functions of the m3 share (hundred-and-first batch).
#include "matching.h"

struct Stream_m3cw
{
    virtual void write(const void *p, int size);
};

struct Sub_m3cw
{
    void FUN_4917d0(Stream_m3cw *s);
};

struct Item_m3cw
{
    char a[0x10];
    char pad10[8];
    char b[0x10];
    char pad28[2];
    char b2a;
    char pad2b[0x15];
    float f40;
    float f44;
    float f48;
    char c[0x10];
    char pad5c[4];
    float f60;
    int f64;
    char b68;
    char pad69[3];
    char b6c;
    char pad6d[3];
    char b70;
    char pad71[3];
    char b74;
    char pad75[3];
    char b78;
    char pad79[3];
    char b7c;
    char pad7d[0xb];
};

struct Track_4f4790
{
    unsigned short id;
    char pad2[0xa];
    char bc;
    char padd[0xb];
    int count;
    char pad1c[4];
    Item_m3cw items[4];
    char pad240[4];
    Sub_m3cw sub;
    char pad245[0xb];
    char b250;

    void FUN_4f4790(Stream_m3cw *s);
};

inline void put16(Stream_m3cw *s, unsigned short v)
{
    s->write(&v, 2);
}

inline void put8(Stream_m3cw *s, char v)
{
    s->write(&v, 1);
}

inline void putf(Stream_m3cw *s, float v)
{
    s->write(&v, 4);
}

inline void put32(Stream_m3cw *s, int v)
{
    s->write(&v, 4);
}

void Track_4f4790::FUN_4f4790(Stream_m3cw *s)
{
    put16(s, id);
    put8(s, (char)count);
    sub.FUN_4917d0(s);
    put8(s, b250);
    put8(s, bc);
    for (int i = 0; i < count; i++)
    {
        s->write(items[i].a, 0x10);
        s->write(items[i].b, 0x10);
        put8(s, items[i].b2a);
        putf(s, items[i].f40);
        putf(s, items[i].f44);
        putf(s, items[i].f48);
        putf(s, items[i].f60);
        put32(s, items[i].f64);
        s->write(items[i].c, 0x10);
        put8(s, items[i].b68);
        put8(s, items[i].b6c);
        put8(s, items[i].b70);
        put8(s, items[i].b74);
        put8(s, items[i].b78);
        put8(s, items[i].b7c);
    }
}
KEEP_METHOD(void, Track_4f4790, FUN_4f4790, (Stream_m3cw *))
