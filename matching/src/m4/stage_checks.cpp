#include "matching.h"
// Stage kind checks used by the result screens.

int FUN_44dc50(int key);

struct Obj_424bf0
{
    char pad0[0x68];
    int key;
};

int FUN_424bf0(const Obj_424bf0 *o)
{
    switch (FUN_44dc50(o->key))
    {
    case 0:
    case 15:
    case 60:
    case 61:
        return 1;
    }
    return 0;
}
