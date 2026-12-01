#include "matching.h"
// Relocates the resource ids of a record chain by the owner's base id.

struct Record_4b55d0
{
    int type;
    int kind;
    int next;
    int value;
};

struct Owner_4b55d0
{
    char pad0[0x60];
    int base;
};

struct Inst_4b55d0
{
    void FUN_4b55d0(Owner_4b55d0 *owner);
};

void Inst_4b55d0::FUN_4b55d0(Owner_4b55d0 *owner)
{
    int *p = (int *)this;
    Record_4b55d0 *r = (Record_4b55d0 *)p;
    int *value = &r->value;
    while (r->type != -1)
    {
        if (r->kind >= 6 && r->kind <= 7)
        {
            unsigned int id = *value >> 16;
            if ((id < 0xbe || id > 0xcf) && (id < 0x1eb || id > 0x1ed))
                *value += owner->base;
        }
        p += r->next;
        r = (Record_4b55d0 *)p;
        value = &r->value;
    }
}
