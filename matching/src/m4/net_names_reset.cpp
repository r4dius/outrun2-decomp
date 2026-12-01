#include "matching.h"
// Network session reset: default id and server names in the string table.

struct Id_45acb0
{
    int v;

    Id_45acb0 *FUN_524cd0();
    void FUN_524cf0();
};

struct Name_45acb0
{
    int v;

    void FUN_523d60(const char *text);
    void FUN_523df0();
};

struct Ids_45acb0
{
    Id_45acb0 *data;
    int capacity;
    int count;

    void FUN_45ab50(int grow);
    void FUN_4586a0(Id_45acb0 *slot, Id_45acb0 *v);
};

struct Names_45acb0
{
    Name_45acb0 *data;
    int capacity;
    int count;

    void FUN_45aaa0();
    void FUN_45aae0(int grow);
    void FUN_458650(Name_45acb0 *slot, Name_45acb0 *v);
};

struct Table_45acb0
{
    char pad0[8];
    Names_45acb0 names;
    char pad14[4];
    Ids_45acb0 ids;
};

Table_45acb0 *FUN_494730_s();

struct Lobby_494270
{
    void FUN_494270(int);
};

void FUN_4f52e0_s(int, int, int, int);
void FUN_525340(int);
void FUN_45ac10();
extern Lobby_494270 g_83612c;
extern const char g_5a9278[];
extern const char g_5a9258[];
extern char g_7df108;
extern char g_7df10f;
extern char g_7df10d;
extern int g_7ee230;
extern int g_7df34c;
extern int g_7f1844;

static __forceinline void PushName_45acb0(const char *text)
{
    Name_45acb0 n;
    n.FUN_523d60(text);
    Names_45acb0 *a = &FUN_494730_s()->names;
    if (a->count == a->capacity)
        a->FUN_45aae0(1);
    a->FUN_458650(&a->data[a->count], &n);
    a->count++;
    n.FUN_523df0();
}

void FUN_45acb0()
{
    FUN_4f52e0_s(6, 0x400, 4, 4);
    FUN_525340(1);
    {
        Id_45acb0 id;
        Id_45acb0 *p = id.FUN_524cd0();
        Ids_45acb0 *ids = &FUN_494730_s()->ids;
        if (ids->count == ids->capacity)
            ids->FUN_45ab50(1);
        ids->FUN_4586a0(&ids->data[ids->count], p);
        ids->count++;
        id.FUN_524cf0();
    }
    FUN_494730_s()->names.FUN_45aaa0();
    PushName_45acb0(g_5a9278);
    PushName_45acb0(g_5a9258);
    FUN_45ac10();
    g_83612c.FUN_494270(0);
    g_7df108 = 0;
    g_7df10f = 0;
    g_7df10d = 0;
    g_7ee230 = 0;
    g_7df34c = 0;
    g_7f1844 = 1;
}
KEEP_FUNCTION(FUN_45acb0)
