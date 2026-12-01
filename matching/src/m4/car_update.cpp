#include "matching.h"
// Per-frame update of one race car: AI and player control, speed limits,
// rotation matrix.

struct Car_47e780
{
    int id;
    unsigned int f4;
    unsigned int f8;
    unsigned int c0 : 15;
    unsigned int noSkid : 1;
    unsigned int c16 : 2;
    unsigned int airborne : 1;
    unsigned int c19 : 7;
    unsigned int offTurn : 1;
    unsigned int c27 : 5;
    char pad10[0x1];
    signed char slot;
    char pad12[0x1a];
    short rotX;
    short rotY;
    short rotZ;
    char pad32[0x2];
    int f34;
    char pad38[0x8];
    short s40;
    char pad42[0x2];
    short s44;
    char pad46[0x2];
    unsigned int speedLimit;
    char pad4c[0x10];
    int track;
    char pad60[0x4];
    short seg;
    char pad66[0x2];
    int f68;
    char pad6c[0x4];
    float matrix[16];
    char padb0[0x114];
    float speed;
    char pad1c8[0x2c];
    unsigned int speedUnits;
    char pad1f8[0x12c];
    int kind;
    char pad328[0x83a];
    short sb62;
    short sb64;
    char padb66[0xd0];
    unsigned char gear;
    char padc37[0x25];
    unsigned int fc5c;
    char padc60[0xc2];
    signed char bd22;
    signed char bd23;
    char padd24[0x84];
    int fda8;
    int fdac;
    char paddb0[0x330];
    float f10e0;
};

struct Slot_47e780
{
    Car_47e780 *car;
    char pad4[0x38];
};

struct Table_47e780
{
    float scale;
    char pad4[0x10];
};

struct Inner_47e780
{
    int f0;
    int f4;
};

struct Model_47e780
{
    Inner_47e780 **inner;
    unsigned int f4;
    float f8;
};

extern int g_802e08;
extern int g_78026c;
extern int g_780258;
extern int g_680ad4;
extern unsigned char g_79fb50[];
extern Slot_47e780 g_799d18[];
extern Table_47e780 g_5b3e08[];
extern float g_6282c0;

void FUN_4755c0(Car_47e780 *car);
unsigned char FUN_456d60();
void FUN_455150(Car_47e780 *car);
void FUN_476040(Car_47e780 *other, Car_47e780 *car, int v);
int FUN_44be50(int track);
void FUN_4a4010(Car_47e780 *car);
char FUN_4b00d0();
float FUN_4b01a0(float v, int gear);
Model_47e780 *FUN_4866c0(int slot);
int __stdcall FUN_4493b0(float x);
float __fastcall FUN_4493a0(int v);
void FUN_4a25f0(Car_47e780 *car);
void FUN_470360(Car_47e780 *car);
void FUN_470570(Car_47e780 *car);
void FUN_46eb40(Car_47e780 *car);
void FUN_470760(Car_47e780 *car);
void FUN_4a2400(Car_47e780 *car);
void FUN_4a2650(Car_47e780 *car);
void FUN_4a2910(Car_47e780 *car);
void FUN_4a2130(Car_47e780 *car);
void FUN_4a2ee0(Car_47e780 *car);
void FUN_4a45f0(Car_47e780 *car);
void FUN_409f30();
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a440(float angle);
void FUN_40a0d0(float *m);
void FUN_40a010();

int FUN_47bc00(Car_47e780 *car);
void FUN_47e6c0(Car_47e780 *car);

// NONMATCHING: callees 4755c0/47e6c0/47bc00 take the car in eax in the EXE (esi here), 470570/470760 in ebx; register choice for the constant 16 differs
void FUN_47e780(Car_47e780 *car)
{
    car->offTurn = ((car->id ^ g_802e08) & 3) != 0;
    if (!(car->offTurn && car->f10e0 >= 0.0f))
        car->airborne = 0;
    if (car->f8 & 1)
        return;
    car->noSkid = 0;
    FUN_4755c0(car);
    car->fc5c &= ~0x30;
    if (g_78026c == 16 && FUN_456d60() > 1)
        FUN_455150(car);
    if ((g_780258 == 3 || g_780258 == 4) && g_78026c == 16)
    {
        for (int i = 0; i < g_680ad4; i++)
        {
            if ((g_79fb50[i] & 3) == 2)
            {
                Car_47e780 *other = g_799d18[i].car;
                if ((other->f4 & 1) && other->fda8 == car->id)
                    FUN_476040(other, car, other->fdac);
            }
        }
    }
    if (!FUN_44be50(car->track))
    {
        car->f8 |= 1;
        car->fc5c |= 0x11;
        return;
    }
    FUN_4a4010(car);
    FUN_47e6c0(car);
    if (FUN_4b00d0() && car->id < g_680ad4 + 8)
        car->speed = FUN_4b01a0(car->speed, car->gear);
    if (!FUN_47bc00(car))
    {
        car->f8 |= 1;
        car->fc5c |= 0x11;
        return;
    }
    Model_47e780 *model = FUN_4866c0(car->slot);
    car->speedLimit = (unsigned int)((float)model->f4 * ((float)car->speedUnits / g_5b3e08[car->kind].scale));
    if (car->speedLimit < 1500)
        car->speedLimit = 1500;
    if (car->speedLimit > 10000)
        car->speedLimit = 10000;
    if ((car->f4 & 0x20) && !(car->fc5c & 0x1000))
        car->f34 = 0x80;
    else
        car->f34 = 0x100;
    if (car->bd22 > 0)
        car->bd22--;
    if (car->bd23 > 0)
        car->bd23--;
    car->s40 += FUN_4493b0(car->speed / model->f8 * g_6282c0);
    car->s44 += FUN_4493b0(car->speed / model->f8 * g_6282c0);
    FUN_4a25f0(car);
    if ((*FUN_4866c0(car->slot)->inner)->f4)
        FUN_470360(car);
    car->speedUnits = (unsigned int)(216.72f * car->speed);
    FUN_470570(car);
    FUN_46eb40(car);
    FUN_470760(car);
    FUN_4a2400(car);
    FUN_4a2650(car);
    FUN_4a2910(car);
    FUN_4a2130(car);
    FUN_4a2ee0(car);
    if (car->f4 & 1)
        FUN_4a45f0(car);
    if (g_78026c != 16 || g_780258 != 4 || (car->f4 & 1))
    {
        FUN_409f30();
        FUN_40a410(FUN_4493a0(car->rotY) * 9.58738019e-05f);
        FUN_40a3e0(FUN_4493a0(car->rotX) * 9.58738019e-05f);
        FUN_40a440(FUN_4493a0(car->rotZ) * 9.58738019e-05f);
        FUN_40a0d0(car->matrix);
        FUN_40a010();
    }
    if (car->sb62 > 0)
        car->sb62--;
    if (car->sb64 > 0)
        car->sb64--;
}
KEEP_FUNCTION(FUN_47e780)
