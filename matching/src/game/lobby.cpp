#include "matching.h"

struct LobbyPlayer
{
    char pad[3];
    char active;
    char rest[0x88 - 4];
};

struct LobbyState
{
    int unk0;
    int unk4;
    unsigned int flags;
    int mode;
    int pad10[2];
    int playerCount;
    char pad1c[0x48 - 0x1c];
    LobbyPlayer players[8];

    unsigned int FUN_4f4700();
};

unsigned int LobbyState::FUN_4f4700()
{
    unsigned int f = flags & 0xf;
    for (int i = 0; i < playerCount; i++)
    {
        if (players[i].active)
            f |= 0x10 << i;
    }
    return ((mode + 1) << 5) & 0x60 | f;
}

struct PriorityEntry
{
    char pad[0x30];
    unsigned int priority;
    unsigned int mask;
    unsigned int shift;
    char rest[0x6c - 0x3c];
};

struct PriorityTable
{
    PriorityEntry entries[16];

    void FUN_4567d0(int index, unsigned int mask, unsigned int priority);
};

static unsigned int FindPair(unsigned int m)
{
    unsigned int n;
    for (n = 0; n < 14; n++)
    {
        if ((m & 3) == 2)
            break;
        m >>= 2;
    }
    return n;
}

// NONMATCHING: register allocation differs (entry pointer kept in esi in the EXE).
void PriorityTable::FUN_4567d0(int index, unsigned int mask, unsigned int priority)
{
    PriorityEntry *e = &entries[index];
    if (priority < e->priority)
        return;
    unsigned int n = 0;
    unsigned int m = mask;
    while (n < 14)
    {
        if ((m & 3) == 2)
            break;
        m >>= 2;
        n++;
    }
    e->mask = mask;
    e->shift = n;
    e->priority = priority;
}

KEEP_METHOD(unsigned int, LobbyState, FUN_4f4700, ())
KEEP_METHOD(void, PriorityTable, FUN_4567d0, (int, unsigned int, unsigned int))
