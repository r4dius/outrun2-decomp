// Game functions of the m3 share (batch fc).
#include "matching.h"

struct Seg_m3fc
{
    int slots[8];
    int type;
    unsigned char value;
    char pad25;
    short from;
    short to;
    unsigned char count;
    char pad2b;
};

struct Player_m3fc
{
    char pad0[0x70];
    short lanes;
    short gates;
    short marks;
    short shown;
    char pad78[4];
    Seg_m3fc *segs;
    int offset;
};

struct Car_m3fc
{
    short start;
    char pad2[0x56];
    Player_m3fc *player;
};

struct Hook_50e140
{
    char pad0[0xc];
    Seg_m3fc lanes[49];
    char pad878[0x8a4 - 0xc - 49 * 0x2c];
    Seg_m3fc gates[49];
    char pad1120[0x113c - 0x8a4 - 49 * 0x2c];
    int marks[49];

    void Add(Player_m3fc *p, Seg_m3fc *s, short pos)
    {
        if (s->type == 0)
        {
            lanes[p->lanes].type = 0;
            lanes[p->lanes].value = s->value;
            lanes[p->lanes].from = pos;
            lanes[p->lanes].to = pos;
            lanes[p->lanes].count = 1;
            p->lanes++;
        }
        else if (s->type == 1)
        {
            gates[p->gates].type = 1;
            gates[p->gates].value = s->value;
            gates[p->gates].from = pos;
            gates[p->gates].to = pos;
            gates[p->gates].count = 1;
            p->gates++;
        }
    }
    void FUN_50d600(Seg_m3fc *, int);
    void FUN_50e140(Car_m3fc *car);
};

// NONMATCHING: register assignment in the marker pass: the EXE keeps best in ebp and k on the stack and hoists the lane-count bound; segment loop offset lives in eax
void Hook_50e140::FUN_50e140(Car_m3fc *car)
{
    Player_m3fc *p = car->player;
    if (!p)
        return;
    int start = 0;
    if (p->offset)
        start = car->start;
    p->lanes = 0;
    p->gates = 0;
    p->shown = 0;
    p->marks = 0;
    int i;
    for (i = 0; p->segs && p->segs[i].from != -1; i++)
    {
        Seg_m3fc *s = &p->segs[i];
        if (s->count > 1 && s->to > s->from)
        {
            float step = (float)(s->to - s->from) / (float)(s->count - 1);
            int j;
            for (j = 0; j < s->count; j++)
            {
                int pos = s->from + ((int)((float)j * step) + start);
                if (s->type == 0)
                {
                    lanes[p->lanes].type = 0;
                    lanes[p->lanes].value = s->value;
                    lanes[p->lanes].from = pos;
                    lanes[p->lanes].to = pos;
                    lanes[p->lanes].count = 1;
                    p->lanes++;
                }
                else if (s->type == 1)
                {
                    gates[p->gates].type = 1;
                    gates[p->gates].value = s->value;
                    gates[p->gates].from = pos;
                    gates[p->gates].to = pos;
                    gates[p->gates].count = 1;
                    p->gates++;
                }
            }
        }
        else
        {
            int pos = s->from + start;
            if (s->type == 0)
            {
                lanes[p->lanes].type = 0;
                lanes[p->lanes].value = s->value;
                lanes[p->lanes].from = pos;
                lanes[p->lanes].to = pos;
                lanes[p->lanes].count = 1;
                p->lanes++;
            }
            else if (s->type == 1)
            {
                gates[p->gates].type = 1;
                gates[p->gates].value = s->value;
                gates[p->gates].from = pos;
                gates[p->gates].to = pos;
                gates[p->gates].count = 1;
                p->gates++;
            }
        }
    }
    int k = 0;
    int best = 0;
    do
    {
        marks[p->marks] = gates[k].from;
        for (i = 0; i < p->lanes; i++)
            if (lanes[i].from > marks[k])
                i = p->lanes;
        k++;
        for (i = k; i < p->gates; i++)
        {
            if (gates[i].from > best)
            {
                best = gates[i].from;
                i = p->gates;
            }
        }
        p->marks++;
    } while (k < p->gates);
    for (i = 0; i < p->marks; i++)
        FUN_50d600(&gates[i], 1);
}
KEEP_METHOD(void, Hook_50e140, FUN_50e140, (Car_m3fc *))
