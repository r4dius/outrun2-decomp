// Loading of the record table file.
#include "matching.h"
#include <stdio.h>
#include <stdlib.h>

struct Record_40ed70
{
    int offset;
    int size;
    unsigned int *words;
};
extern Record_40ed70 g_89bdb8[0x400];
extern int g_95af10;
extern const char g_625640[];
extern const char g_62563c[];

void FUN_440d10(int);
void FUN_440d50(int);
int FUN_440d30();
int FUN_440d70();
void FUN_49a650_p(void *);

struct Tail_40ee20
{
    unsigned int *data;
    int f4;
};

unsigned int *FUN_40ee20(const char *name)
{
    FILE *f = fopen(name, g_62563c);
    if (!f)
        return 0;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    FUN_440d10(0);
    FUN_440d50(0);
    unsigned int *buf = (unsigned int *)malloc(size + 8);
    Tail_40ee20 *t = (Tail_40ee20 *)((char *)buf + size);
    t->data = buf;
    t->f4 = 0;
    FUN_440d30();
    FUN_440d70();
    FUN_49a650_p(t);
    FUN_49a650_p(t);
    buf = t->data;
    if (buf)
        fread(buf, size, 1, f);
    fclose(f);
    return buf;
}

// NONMATCHING: EXE walks the file with a byte offset from the data pointer kept on the stack
int FUN_40ed70()
{
    unsigned int i;
    g_95af10 = 1;
    for (i = 0; i < 0x400; i++)
    {
        g_89bdb8[i].offset = 0;
        g_89bdb8[i].size = 0;
        g_89bdb8[i].words = 0;
    }
    unsigned int *data = FUN_40ee20(g_625640);
    unsigned int n = data[0];
    unsigned int *p = data + 1;
    for (; n; n--)
    {
        unsigned int id = p[0];
        unsigned int count = p[1];
        unsigned int size = p[2];
        unsigned int *words = p + 3;
        p = words + size;
        if (count)
        {
            Record_40ed70 *r = &g_89bdb8[id];
            unsigned int step = size / count;
            int offset = 0;
            for (; count; count--, r++)
            {
                r->offset = offset;
                r->size = size;
                r->words = words;
                offset += step;
            }
        }
    }
    return 1;
}
KEEP_FUNCTION(FUN_40ed70)
