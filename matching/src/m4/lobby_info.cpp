#include "matching.h"
#include <string.h>
// Custom match making info: host and lobby name accessors and the info update.

struct LobbyInfo_431ce0
{
    char pad0[0x24];
    int track;
    char hostName[17];
    char lobbyName[17];
    char pad4a[2];
    int settings[13];

    void FUN_5274e0(int value);
    void FUN_527500(unsigned char value);
    void FUN_527520(unsigned char value);
    void FUN_527530(unsigned char value);
};

struct Pool_4316b0
{
    void *FUN_526300(int flags, LobbyInfo_431ce0 *info);
};

struct Holder_4316b0
{
    int pad0;
    Pool_4316b0 *pool;
    int pad8;
    LobbyInfo_431ce0 info;
};

struct Lobby_4316b0
{
    char pad0[0x18];
    void *handle;

    void FUN_4316b0();
};

void FUN_431bf0(const char *format, ...);
extern const char g_625df8[];
extern const char g_627ce8[];
extern const char g_627cbc[];
extern const char g_627c84[];

unsigned int __stdcall FUN_431ce0(LobbyInfo_431ce0 *info, char *out)
{
    unsigned int len = strlen(info->hostName);
    unsigned int n = len < 16 ? len : 16;
    memcpy(out, info->hostName, n);
    out[n] = 0;
    if (len > 17)
        FUN_431bf0(g_625df8);
    return len;
}

unsigned int __stdcall FUN_431db0(LobbyInfo_431ce0 *info, char *out)
{
    unsigned int len = strlen(info->lobbyName);
    unsigned int n = len < 16 ? len : 16;
    memcpy(out, info->lobbyName, n);
    out[n] = 0;
    if (len > 17)
        FUN_431bf0(g_625df8);
    return len;
}

unsigned int FUN_431d40(const char *name, LobbyInfo_431ce0 *info)
{
    unsigned int len = 0;
    if (name)
    {
        char *dest = info->hostName;
        len = strlen(name);
        unsigned int n = len < 16 ? len : 16;
        memcpy(dest, name, n);
        dest[n] = 0;
        if (len > 17)
        {
            FUN_431bf0(g_627ce8);
            FUN_431bf0(g_627cbc);
        }
    }
    return len;
}

unsigned int FUN_431e10(const char *name, LobbyInfo_431ce0 *info)
{
    unsigned int len = 0;
    if (name)
    {
        char *dest = info->lobbyName;
        len = strlen(name);
        unsigned int n = len < 16 ? len : 16;
        memcpy(dest, name, n);
        dest[n] = 0;
        if (len > 17)
        {
            FUN_431bf0(g_627c84);
            FUN_431bf0(g_627cbc);
        }
    }
    return len;
}

extern Holder_4316b0 *g_98a6fc;
extern int g_77ff90;
extern int g_77ff94;
extern int g_77ff98;
extern int g_77ff9c;
extern unsigned char g_77ffa0;
extern int g_77ffa4;
extern int g_77ffa8;
extern int g_77ffac;
extern int g_77ffb0;
extern int g_77ffb4;
extern int g_77ffb8;
extern int g_77ffbc;
extern int g_77ffc0;
extern int g_77ffc4;
extern int g_77ffc8;
extern int g_77ffcc;
extern int g_77ffd0;
extern int g_77ffd4;
extern char g_77ffd8[];
extern char g_830c20[];
extern int g_95ad7c;
extern int g_95ad80;
extern int g_95ad84;
extern int g_95ae88;

// NONMATCHING: EXE loads the last setting before the holder pointer
void Lobby_4316b0::FUN_4316b0()
{
    g_95ad84 = g_77ff98;
    g_95ad80 = g_77ff90 - g_77ff94 - g_77ff98;
    g_95ad7c = g_77ff94 - g_77ff9c;
    g_95ae88 = g_77ff9c;
    g_98a6fc->info.FUN_5274e0(g_95ad80);
    g_98a6fc->info.FUN_527500(g_95ad7c);
    g_98a6fc->info.FUN_527520(g_95ad84);
    g_98a6fc->info.FUN_527530(g_95ae88);
    g_98a6fc->info.track = g_77ffa0;
    FUN_431d40(g_830c20, &g_98a6fc->info);
    FUN_431e10(g_77ffd8, &g_98a6fc->info);
    g_98a6fc->info.settings[0] = g_77ffa4;
    g_98a6fc->info.settings[1] = g_77ffa8;
    g_98a6fc->info.settings[2] = g_77ffac;
    g_98a6fc->info.settings[3] = g_77ffb0;
    g_98a6fc->info.settings[4] = g_77ffb4;
    g_98a6fc->info.settings[5] = g_77ffb8;
    g_98a6fc->info.settings[6] = g_77ffbc;
    g_98a6fc->info.settings[7] = g_77ffc0;
    g_98a6fc->info.settings[8] = g_77ffc4;
    g_98a6fc->info.settings[9] = g_77ffc8;
    g_98a6fc->info.settings[10] = g_77ffcc;
    g_98a6fc->info.settings[11] = g_77ffd0;
    g_98a6fc->info.settings[12] = g_77ffd4;
    if (!handle)
        handle = g_98a6fc->pool->FUN_526300(0, &g_98a6fc->info);
}
