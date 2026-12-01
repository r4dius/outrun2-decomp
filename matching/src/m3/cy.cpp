// Game functions of the m3 share (hundred-and-third batch).
#include "matching.h"

struct Cfg_m3cy
{
    char pad0[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
    unsigned int sub : 3;
    unsigned int alt : 1;
    unsigned int stage : 6;
    unsigned int extra : 3;
    unsigned int rest : 11;
    unsigned int mirror : 1;
};

extern int g_78024c;
extern int g_780258;
char FUN_4eea70(int k);
bool FUN_4eead0(int what);
bool FUN_4eeb50(int kind, int a, int b);
void FUN_43f950(int value);
void FUN_48b2f0(int value);
void FUN_48b300(char value);
void FUN_495480(int value);
void FUN_4958a0(int i, int b);

// NONMATCHING: EXE keeps the constant 7 in ebx (bitfield masks and the g_780258 == 7 tests share it) and the config in edi; ours uses immediates
void FUN_4eec80(Cfg_m3cy *c)
{
    FUN_4eea70(c->laps);
    if (c->course == 0)
    {
        FUN_4eead0(c->mode);
        if (c->mode == 0)
        {
            FUN_4eeb50(c->sub, c->stage, c->extra);
            return;
        }
        if (c->mode == 4 || c->mode == 5)
        {
            int v = c->stage;
            switch (c->alt)
            {
            case 1:
                if (!g_78024c)
                {
                    if (g_780258 == 7)
                    {
                        if (v == 5)
                        {
                            FUN_43f950(2);
                            v = 0x52;
                        }
                        else if (v == 11)
                        {
                            FUN_43f950(2);
                            v = 0x53;
                        }
                        else if (v > 5)
                            v += 0x45;
                        else
                            v += 0x41;
                    }
                    else if (v > 4)
                        v += 0x46;
                    else
                        v += 0x41;
                }
                else
                {
                    if (g_780258 == 7)
                    {
                        if (v == 5)
                        {
                            FUN_43f950(3);
                            v = 0x50;
                        }
                        else if (v == 11)
                        {
                            FUN_43f950(3);
                            v = 0x51;
                        }
                        else if (v > 5)
                            v += 0x40;
                        else
                            v += 0x3c;
                    }
                    else if (v > 4)
                        v += 0x41;
                    else
                        v += 0x3c;
                }
                if (g_780258 == 7)
                {
                    FUN_48b2f0(v);
                    FUN_48b300(0);
                }
                else
                    FUN_495480(v);
                break;
            case 0:
                if (v >= 15)
                    v += 15;
                if (!g_78024c)
                    v += 15;
                if (g_780258 == 7)
                {
                    FUN_48b2f0(v);
                    FUN_48b300(c->mirror != 0);
                }
                else
                    FUN_495480(v);
                break;
            }
        }
    }
    else if (c->course == 1)
        FUN_4958a0(0, c->course);
}
KEEP_FUNCTION(FUN_4eec80)
