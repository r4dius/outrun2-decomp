#include "matching.h"
// Course slot loading for the race manager (g_7f9460) and its object list.

int FUN_43f960();

int FUN_450780()
{
    return FUN_43f960() ? 14 : 4;
}

struct Item_482980
{
    virtual ~Item_482980();
};

struct Link_482980
{
    Item_482980 *item;
    Link_482980 *next;
    int owned;

    ~Link_482980()
    {
        if (item)
        {
            if (owned)
                delete item;
            item = 0;
        }
    }
};

struct List_482980
{
    char pad0[0xc];
    Link_482980 *head;
    int count;

    void FUN_482980();
};

void List_482980::FUN_482980()
{
    while (head)
    {
        Link_482980 *next = head->next;
        delete head;
        head = next;
    }
    count = 0;
}
KEEP_METHOD(void, List_482980, FUN_482980, ())

struct Row_482820
{
    char pad0[0x20];
    char key[0x54];
};

struct Slot_482820
{
    int area;
    int rows;
    int state;
    char pad0c[0x68];
};

struct Objects_482820
{
    void FUN_4820b0(Row_482820 *row);
};

struct Obj_6a54e0;

extern int g_7d2de4;
extern Obj_6a54e0 *g_7d2df4;
extern int g_7d3188;
extern int g_64ef38[];
extern const char g_5a4310[];
extern char *g_64f080[];

int FUN_44c830();
int FUN_44c940(int key);
int FUN_5802dd(char *, const char *, ...);
int FUN_4f12a0(char *, char *, int, int);
void FUN_440d50(int);
int FUN_440d70();
Row_482820 *FUN_4f1a90(char *, char *);
int FUN_4f1ba0(char *, char *);

struct Obj_7f9460
{
    char pad0[0x68];
    int f68;
    int pad6c;
    int f70;
    char pad74[0x8];
    Objects_482820 *objects;
    int pad80;
    int rowCount;
    char pad88[0x18];
    char name[0x8];
    int fa8;
    char padac[0x54];
    int slots[0xf];
    int f13c;
    int f140;
    int pad144;
    int f148;
    char pad14c[0x1c];
    int f168;
    int f16c;
    int f170;
    char pad174[0x38a0];
    Slot_482820 slot[1];

    void FUN_4ff130(char *key, int);
    void FUN_5053a0(Row_482820 *row);
    void FUN_482820();
    int FUN_4829d0();
};

void Obj_7f9460::FUN_482820()
{
    if (!objects)
        return;
    slot[slots[f170]].state = -1;
    slot[slots[f170]].rows = 0;
    Row_482820 *row = FUN_4f1a90(g_64f080[*(int *)((char *)this + 0x5810)], name);
    if (row)
    {
        rowCount = FUN_4f1ba0(g_64f080[*(int *)((char *)this + 0x5810)], name);
        for (int i = 0; i < rowCount; i++, row++)
        {
            FUN_4ff130(row->key, 1);
            FUN_5053a0(row);
            objects->FUN_4820b0(row);
            slot[slots[f170]].rows++;
            slot[slots[f170]].area = f13c;
        }
    }
}
KEEP_METHOD(void, Obj_7f9460, FUN_482820, ())

int Obj_7f9460::FUN_4829d0()
{
    if (fa8 >= 3)
        return 1;
    if (f168 == -1)
    {
        f13c = FUN_44c830();
        if (f13c == 15)
        {
            f13c = g_7d2de4;
            f140 = *(int *)g_7d2df4;
        }
        else
            f140 = **(int **)(g_7d3188 + 0x14);
    }
    else
    {
        f13c = f168;
        f16c = FUN_44c940(f168) - 1;
    }
    char path[0x50];
    FUN_5802dd(path, g_5a4310, g_64ef38[f140]);
    if (FUN_4f12a0(path, name, 1, 1))
    {
        f168 = -1;
        f170++;
        slots[f170] = f140;
        FUN_440d50(1);
        if (f68)
            *(int *)((char *)this + 0x5810) = f70;
        FUN_482820();
        FUN_440d70();
        if (f148)
            f170--;
        return 1;
    }
    return 0;
}
KEEP_METHOD(int, Obj_7f9460, FUN_4829d0, ())
