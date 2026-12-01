#include "matching.h"
// Network race statistics message: writes its thirteen 32-bit fields.

struct Writer_437ba0
{
    void FUN_523cd0(int type);
    void FUN_5236e0(const void *data, int bits);
};

static inline void WriteInt_437ba0(Writer_437ba0 *w, int value)
{
    w->FUN_523cd0(7);
    int v = value;
    w->FUN_5236e0(&v, 0x20);
}

struct Msg_527d70
{
    void FUN_527d70(Writer_437ba0 *w);
};

struct Stats_437ba0 : Msg_527d70
{
    char pad0[0xc];
    int values[13];

    void FUN_437ba0(Writer_437ba0 *w);
};

void Stats_437ba0::FUN_437ba0(Writer_437ba0 *w)
{
    FUN_527d70(w);
    WriteInt_437ba0(w, values[0]);
    WriteInt_437ba0(w, values[1]);
    WriteInt_437ba0(w, values[2]);
    WriteInt_437ba0(w, values[3]);
    WriteInt_437ba0(w, values[4]);
    WriteInt_437ba0(w, values[5]);
    WriteInt_437ba0(w, values[6]);
    WriteInt_437ba0(w, values[7]);
    WriteInt_437ba0(w, values[8]);
    WriteInt_437ba0(w, values[9]);
    WriteInt_437ba0(w, values[10]);
    WriteInt_437ba0(w, values[11]);
    WriteInt_437ba0(w, values[12]);
}
KEEP_METHOD(void, Stats_437ba0, FUN_437ba0, (Writer_437ba0 *))
