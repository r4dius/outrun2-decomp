#include "matching.h"
// Race standings: rank of one entry against the others.

struct Obj_456670
{
    bool FUN_456670();
};

struct Entry_459d10
{
    int pad0;
    Obj_456670 obj;
    char pad8[0x34];
    unsigned int score;
    unsigned int best;
    unsigned int time;
    char pad48[0x14];
    char finished;
    char pad5d[0xf];
};

struct Table_459d10
{
    unsigned int FUN_459bb0();
    int FUN_459d10(int index);

    Entry_459d10 &entry(int i)
    {
        return *(Entry_459d10 *)((char *)this + i * sizeof(Entry_459d10));
    }
    unsigned int count()
    {
        return *(unsigned int *)this;
    }
};

// NONMATCHING: first loop counter register (eax vs ecx)
int Table_459d10::FUN_459d10(int index)
{
    unsigned int score = entry(index).score;
    unsigned int time = entry(index).time;
    Entry_459d10 &e = entry(index);
    int rank = 0;
    if (score > FUN_459bb0())
        return -1;
    if (score)
    {
        unsigned int best = e.best;
        for (unsigned int i = 0; i < count(); i++)
        {
            Entry_459d10 &o = entry(i);
            if (o.score && (best > o.best || (best == o.best && index > (int)i)))
                rank++;
        }
        return rank;
    }
    if (e.finished)
    {
        for (unsigned int i = 0; i < count(); i++)
        {
            Entry_459d10 &o = entry(i);
            if (o.score || time < o.time || (time == o.time && index > (int)i))
                rank++;
        }
        return rank;
    }
    if (e.obj.FUN_456670())
        return -1;
    for (unsigned int i = 0; i < count(); i++)
    {
        if (entry(i).obj.FUN_456670() || index > (int)i)
            rank++;
    }
    return rank;
}
KEEP_METHOD(int, Table_459d10, FUN_459d10, (int))
