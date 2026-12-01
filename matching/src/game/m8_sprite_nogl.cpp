// flags: /O2 /Ob1 /Gy /arch:SSE
// Sprite move and scale tweens, compiled without whole program optimisation.
#include "matching.h"

struct Sprite_465310
{
    int f0;
    char pad4[0x4];
    int f8;
    char padc[0x1c];
    int f28;
    char pad2c[0x14];
    float x;
    float y;
    float z;
    float targetX;
    float targetY;
    float f54;
    float velX;
    float velY;
    float f60;
    float scaleX;
    float scaleY;
    float scaleZ;
    float scaleTargetX;
    float scaleTargetY;
    float f78;
    float scaleVelX;
    float scaleVelY;
    float f84;
    int moving;
    int scaling;
    int moveNext;
    int scaleNext;
    int *anchor;
    int hasAnchor;

    void setAnchor(int *p) { anchor = p; hasAnchor = p != 0; };
    void FUN_465200(Sprite_465310 *from);
    void FUN_465250();
    int FUN_4652e0();
    void FUN_465310(float x, float y, float time, int next);
    void FUN_4653c0(float x, float y, float time, int next);
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

// NONMATCHING: same code, only xmm register numbering differs (EXE x=xmm0 y=xmm1 one=xmm2 zero=xmm3 t=xmm4); store orders, if/else order, divisions and zero locals tried
void Sprite_465310::FUN_465310(float x, float y, float time, int next)
{
    scaleTargetX = x;
    scaling = 1;
    f84 = 0.0f;
    scaleTargetY = y;
    if (time == 0.0f)
    {
        scaleNext = next;
        scaleX = x;
        scaleY = y;
        scaleZ = 0.0f;
        f78 = 0.0f;
        scaleVelX = 0.0f;
        scaleVelY = 0.0f;
    }
    else
    {
        scaleNext = next;
        f78 = 1.0f;
        scaleVelX = (x - scaleX) / time;
        scaleVelY = (y - scaleY) / time;
    }
}
KEEP_METHOD(void, Sprite_465310, FUN_465310, (float, float, float, int))

// NONMATCHING: same code, only xmm register numbering differs (EXE zero=xmm0 x=xmm1 y=xmm2 one=xmm3 t=xmm4), see FUN_465310
void Sprite_465310::FUN_4653c0(float x, float y, float time, int next)
{
    moving = 1;
    f60 = 0.0f;
    f54 = 0.0f;
    targetY = y;
    targetX = x;
    if (time == 0.0f)
    {
        this->x = x;
        this->y = y;
        z = 0.0f;
        velX = 0.0f;
        velY = 0.0f;
        moveNext = next;
    }
    else
    {
        velX = (x - this->x) / time;
        velY = (y - this->y) / time;
        moveNext = next;
    }
}
KEEP_METHOD(void, Sprite_465310, FUN_4653c0, (float, float, float, int))
