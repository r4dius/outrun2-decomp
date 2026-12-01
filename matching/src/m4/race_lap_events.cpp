#include "matching.h"
// Starts the lap events of the current course section.

struct Event_482820
{
    char pad0[0x20];
    char data[0x54];
};

struct Lap_482820
{
    int time;
    int count;
    int id;
    char padc[0x68];
};

struct Hud_482820
{
    void FUN_4820b0(Event_482820 *e);
};

struct Race_482820
{
    char pad0[0x7c];
    Hud_482820 *hud;
    int pad80;
    int eventCount;
    char pad88[0x18];
    char key[0x60];
    int laps[15];
    int time;
    char pad140[0x30];
    int lap;
    char pad174[0x3a14 - 0x174];
    Lap_482820 lapInfo[64];
    char pad[0x5810 - 0x3a14 - 64 * 0x74];
    int course;

    void FUN_482820();
    void FUN_4ff130(char *data, int flag);
    void FUN_5053a0(Event_482820 *e);
};

int FUN_4f1a90(void *, void *);
unsigned int FUN_4f1ba0(void *, void *);
extern void *g_64f080[];

void Race_482820::FUN_482820()
{
    if (!hud)
        return;
    lapInfo[laps[lap]].id = -1;
    lapInfo[laps[lap]].count = 0;
    Event_482820 *e = (Event_482820 *)FUN_4f1a90(g_64f080[course], key);
    if (!e)
        return;
    eventCount = FUN_4f1ba0(g_64f080[course], key);
    for (int i = 0; i < eventCount; i++, e++)
    {
        FUN_4ff130(e->data, 1);
        FUN_5053a0(e);
        hud->FUN_4820b0(e);
        lapInfo[laps[lap]].count++;
        lapInfo[laps[lap]].time = time;
    }
}
KEEP_METHOD(void, Race_482820, FUN_482820, ())
