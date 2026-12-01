// flags: /O2 /Ob1 /GL /Gy /GS
// Keyboard key binding: maps the pressed key to an action slot.
#include "matching.h"

extern "C" __declspec(dllimport) void *__stdcall GetKeyboardLayout(unsigned long);
extern "C" __declspec(dllimport) unsigned int __stdcall MapVirtualKeyExA(unsigned int, unsigned int, void *);
extern "C" __declspec(dllimport) int __stdcall ToAscii(unsigned int, unsigned int, const unsigned char *, unsigned short *, unsigned int);

struct Keyboard_403660
{
    char pad0[0x1d0];
    signed char keys[256];
    signed char prev[256];
    int keyIds[16];

    void FUN_403a60(int action);
};

void FUN_403bd0(int slot, Keyboard_403660 *k, int key);
void FUN_445e30(short *dst, const char *src, int max);
void FUN_445da0(unsigned short *s);

void Keyboard_403660::FUN_403a60(int action)
{
    int key = -1;
    for (int i = 0; i < 256; i++)
    {
        if (keys[i] != prev[i] && (keys[i] & 0x80))
        {
            key = i;
            break;
        }
    }
    unsigned int vk = MapVirtualKeyExA(key, 3, GetKeyboardLayout(0));
    unsigned char state[256] = {0};
    if (vk)
    {
        unsigned short ch;
        ToAscii(vk, key, state, &ch, 0);
        short text[256] = {0};
        FUN_445e30(text, (const char *)&ch, 3);
        FUN_445da0((unsigned short *)text);
        if (text[0] == 0xd1)
            return;
    }
    switch (action)
    {
    case 0:
        FUN_403bd0(7, this, key);
        break;
    case 1:
        FUN_403bd0(6, this, key);
        break;
    case 2:
        FUN_403bd0(0, this, key);
        break;
    case 3:
        FUN_403bd0(1, this, key);
        break;
    case 4:
        FUN_403bd0(10, this, key);
        break;
    case 5:
        FUN_403bd0(11, this, key);
        break;
    case 6:
        FUN_403bd0(2, this, key);
        break;
    case 7:
        FUN_403bd0(3, this, key);
        break;
    case 8:
        FUN_403bd0(12, this, key);
        break;
    default:
        FUN_403bd0(16, this, key);
        break;
    }
}
KEEP_METHOD(void, Keyboard_403660, FUN_403a60, (int))
