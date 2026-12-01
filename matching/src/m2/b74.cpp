#include "matching.h"

struct Note_4562c0
{
    int text;
    char name[0x14];
};

struct Ticker_4562c0
{
    Note_4562c0 notes[16];
    int cur;
    int pad184;
    int timer;
    int name_width;
    int text_width;
    int pending;

    void FUN_4562c0(int x, int y);
};

extern float g_5a91bc;
extern float g_5a91b8;
extern float g_62806c;
extern char g_626468[];
extern char g_5a91b0[];
void FUN_42ca60(int);
void FUN_42c360(int);
void FUN_42cca0(int);
void FUN_42cc00(int, int);
void FUN_42cdd0(const char *, ...);
int FUN_465eb0(int i);
int FUN_43fa00();

void Ticker_4562c0::FUN_4562c0(int x, int y)
{
    if (!pending)
        return;
    int alpha;
    if (timer > 0xd2)
        alpha = (int)(g_5a91b8 * (g_62806c - (timer - 0xd2) * g_5a91bc));
    else if (timer > 0x1e)
        alpha = 0xff;
    else
        alpha = (int)(timer * g_5a91bc * g_5a91b8);
    FUN_42ca60(9);
    FUN_42c360(0x101);
    if (text_width + name_width > 0x80)
    {
        FUN_42cca0(alpha << 24);
        FUN_42cc00(x - name_width + 1, y - 0x23);
        FUN_42cdd0(g_626468, notes[cur].name);
        FUN_42cc00(x - text_width + 1, y - 0x11);
        FUN_42cdd0(g_626468, (const char *)FUN_465eb0(notes[cur].text));
        FUN_42cca0((alpha << 24) | 0xffffff);
        FUN_42cc00(x - name_width, y - 0x24);
        FUN_42cdd0(g_626468, notes[cur].name);
        FUN_42cc00(x - text_width, y - 0x12);
        FUN_42cdd0(g_626468, (const char *)FUN_465eb0(notes[cur].text));
    }
    else
    {
        FUN_42cca0(alpha << 24);
        FUN_42cc00(x - name_width - text_width - 7, y - 0x11);
        FUN_42cdd0(g_5a91b0, notes[cur].name, (const char *)FUN_465eb0(notes[cur].text));
        FUN_42cca0((alpha << 24) | 0xffffff);
        FUN_42cc00(x - name_width - text_width - 8, y - 0x12);
        FUN_42cdd0(g_5a91b0, notes[cur].name, (const char *)FUN_465eb0(notes[cur].text));
    }
    timer -= FUN_43fa00();
    if (timer <= 0)
    {
        cur = (cur + 1) % 16;
        timer = 0xf0;
        pending--;
    }
}

KEEP_METHOD(void, Ticker_4562c0, FUN_4562c0, (int, int))
