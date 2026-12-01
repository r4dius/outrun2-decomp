// Fixed-size records copied out of the loaded record archive.
#include "matching.h"
#include <string.h>

struct Rec_480bc0;

struct Archive_416930
{
    char pad0[0x130];
    char *data;
    int size;
};
extern Archive_416930 *g_8a8c7c;

struct Slot_416930
{
    int offset;
    short page;
    unsigned short size;
};
extern Slot_416930 g_7457c8[];

// NONMATCHING: register assignment of the archive pointer and the record offset differs
bool FUN_416930(Rec_480bc0 *dst, int size, int indexed, int a3, unsigned char a4, unsigned char a5, int a6, int a7, int a8)
{
    int index;
    if (indexed)
    {
        index = (unsigned char)a6 + ((unsigned char)a8 + (a5 + (a4 + (a3 == 0) * 2) * 2) * 20) * 2 + 0x54;
        if (a7)
            index += 10;
    }
    else
    {
        index = (unsigned char)a8;
    }
    char *base = g_8a8c7c->data;
    if (base)
    {
        index = g_7457c8[index].offset;
        if (index >= 0)
        {
            if (index + size > g_8a8c7c->size)
                size = g_8a8c7c->size - index;
            memcpy(dst, base + index, size);
            return true;
        }
    }
    return false;
}
KEEP_FUNCTION(FUN_416930)

extern int g_8a8c74;

void FUN_416610()
{
    int page = 0;
    int pos = 0;
    int i = 0;
    do
    {
        if (pos + g_7457c8[i].size > 0x17ff0)
        {
            page++;
            pos = 0;
        }
        g_7457c8[i].offset = pos;
        g_7457c8[i].page = page;
        pos += g_7457c8[i].size;
    } while (++i < 0x54);
    int index = 0x54;
    for (int j = 0; j < 8; j++)
    {
        page++;
        pos = 0;
        for (int k = 0; k < 40; k++)
        {
            g_7457c8[index].offset = pos;
            pos += g_7457c8[index].size;
            g_7457c8[index].page = page;
            index++;
        }
    }
    g_8a8c74 = page + 1;
}
