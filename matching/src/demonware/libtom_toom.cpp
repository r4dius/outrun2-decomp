// flags: /O2 /Ob1 /Gy
// LibTomMath Toom-Cook 3-way multiplication and squaring linked into the DemonWare library, named
// by address.
#include "matching.h"

typedef unsigned long mp_digit;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

int FUN_574b50(mp_int *mp, ...);                  // mp_init_multi
void FUN_5747e0(mp_int *mp, ...);                 // mp_clear_multi
int FUN_576270(mp_int *a, int b, mp_int *c);      // mp_mod_2d
int FUN_575dc0(mp_int *a, mp_int *b);             // mp_copy
void FUN_5768e0(mp_int *a, int b);                // mp_rshd
int FUN_5793f0(mp_int *a, mp_int *b);             // mp_sqr
int FUN_578e20(mp_int *a, mp_int *b, mp_int *c);  // mp_mul
int FUN_574d60(mp_int *a, mp_int *b);             // mp_mul_2
int FUN_575be0(mp_int *a, mp_int *b, mp_int *c);  // mp_add
int FUN_576a90(mp_int *a, mp_int *b, mp_int *c);  // mp_sub
int FUN_575e30(mp_int *a, mp_int *b);             // mp_div_2
int FUN_576320(mp_int *a, int b, mp_int *c);      // mp_mul_2d
int FUN_574e00(mp_int *a, mp_digit b, mp_int *c); // mp_mul_d
int FUN_575ef0(mp_int *a, mp_int *c, mp_digit *d); // mp_div_3
int FUN_574c80(mp_int *a, int b);                 // mp_lshd

int FUN_577470(mp_int *a, mp_int *b)
{
    mp_int w0, w1, w2, w3, w4, tmp1, a0, a1, a2;
    int res, B;
    if ((res = FUN_574b50(&w0, &w1, &w2, &w3, &w4, &a0, &a1, &a2, &tmp1, (mp_int *)0)) != 0)
        return res;
    B = a->used / 3;
    if ((res = FUN_576270(a, 28 * B, &a0)) != 0)
        goto ERR;
    if ((res = FUN_575dc0(a, &a1)) != 0)
        goto ERR;
    FUN_5768e0(&a1, B);
    FUN_576270(&a1, 28 * B, &a1);
    if ((res = FUN_575dc0(a, &a2)) != 0)
        goto ERR;
    FUN_5768e0(&a2, B * 2);
    if ((res = FUN_5793f0(&a0, &w0)) != 0)
        goto ERR;
    if ((res = FUN_5793f0(&a2, &w4)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&a0, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&tmp1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a2, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_5793f0(&tmp1, &w1)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&a2, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&tmp1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a0, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_5793f0(&tmp1, &w3)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&a2, &a1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a0, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_5793f0(&tmp1, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w1, &w4, &w1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w3, &w0, &w3)) != 0)
        goto ERR;
    if ((res = FUN_575e30(&w1, &w1)) != 0)
        goto ERR;
    if ((res = FUN_575e30(&w3, &w3)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w2, &w0, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w2, &w4, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w1, &w2, &w1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w3, &w2, &w3)) != 0)
        goto ERR;
    if ((res = FUN_576320(&w0, 3, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w1, &tmp1, &w1)) != 0)
        goto ERR;
    if ((res = FUN_576320(&w4, 3, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w3, &tmp1, &w3)) != 0)
        goto ERR;
    if ((res = FUN_574e00(&w2, 3, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w2, &w1, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w2, &w3, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w1, &w2, &w1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w3, &w2, &w3)) != 0)
        goto ERR;
    if ((res = FUN_575ef0(&w1, &w1, 0)) != 0)
        goto ERR;
    if ((res = FUN_575ef0(&w3, &w3, 0)) != 0)
        goto ERR;
    if ((res = FUN_574c80(&w1, 1 * B)) != 0)
        goto ERR;
    if ((res = FUN_574c80(&w2, 2 * B)) != 0)
        goto ERR;
    if ((res = FUN_574c80(&w3, 3 * B)) != 0)
        goto ERR;
    if ((res = FUN_574c80(&w4, 4 * B)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&w0, &w1, b)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&w2, &w3, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&w4, &tmp1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, b, b)) != 0)
        goto ERR;
ERR:
    FUN_5747e0(&w0, &w1, &w2, &w3, &w4, &a0, &a1, &a2, &tmp1, (mp_int *)0);
    return res;
}

void *keep_dw_tc0 = (void *)&FUN_577470;

int FUN_576c10(mp_int *a, mp_int *b, mp_int *c)
{
    mp_int w0, w1, w2, w3, w4, tmp1, tmp2, a0, a1, a2, b0, b1, b2;
    int res, B;
    if ((res = FUN_574b50(&w0, &w1, &w2, &w3, &w4, &a0, &a1, &a2, &b0, &b1, &b2, &tmp1, &tmp2, (mp_int *)0)) != 0)
        return res;
    B = (a->used < b->used ? a->used : b->used) / 3;
    if ((res = FUN_576270(a, 28 * B, &a0)) != 0)
        goto ERR;
    if ((res = FUN_575dc0(a, &a1)) != 0)
        goto ERR;
    FUN_5768e0(&a1, B);
    FUN_576270(&a1, 28 * B, &a1);
    if ((res = FUN_575dc0(a, &a2)) != 0)
        goto ERR;
    FUN_5768e0(&a2, B * 2);
    if ((res = FUN_576270(b, 28 * B, &b0)) != 0)
        goto ERR;
    if ((res = FUN_575dc0(b, &b1)) != 0)
        goto ERR;
    FUN_5768e0(&b1, B);
    FUN_576270(&b1, 28 * B, &b1);
    if ((res = FUN_575dc0(b, &b2)) != 0)
        goto ERR;
    FUN_5768e0(&b2, B * 2);
    if ((res = FUN_578e20(&a0, &b0, &w0)) != 0)
        goto ERR;
    if ((res = FUN_578e20(&a2, &b2, &w4)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&a0, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&tmp1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a2, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&b0, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp2, &b1, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&tmp2, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp2, &b2, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_578e20(&tmp1, &tmp2, &w1)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&a2, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&tmp1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a0, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&b2, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp2, &b1, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_574d60(&tmp2, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp2, &b0, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_578e20(&tmp1, &tmp2, &w3)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&a2, &a1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, &a0, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&b2, &b1, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp2, &b0, &tmp2)) != 0)
        goto ERR;
    if ((res = FUN_578e20(&tmp1, &tmp2, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w1, &w4, &w1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w3, &w0, &w3)) != 0)
        goto ERR;
    if ((res = FUN_575e30(&w1, &w1)) != 0)
        goto ERR;
    if ((res = FUN_575e30(&w3, &w3)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w2, &w0, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w2, &w4, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w1, &w2, &w1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w3, &w2, &w3)) != 0)
        goto ERR;
    if ((res = FUN_576320(&w0, 3, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w1, &tmp1, &w1)) != 0)
        goto ERR;
    if ((res = FUN_576320(&w4, 3, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w3, &tmp1, &w3)) != 0)
        goto ERR;
    if ((res = FUN_574e00(&w2, 3, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w2, &w1, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w2, &w3, &w2)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w1, &w2, &w1)) != 0)
        goto ERR;
    if ((res = FUN_576a90(&w3, &w2, &w3)) != 0)
        goto ERR;
    if ((res = FUN_575ef0(&w1, &w1, 0)) != 0)
        goto ERR;
    if ((res = FUN_575ef0(&w3, &w3, 0)) != 0)
        goto ERR;
    if ((res = FUN_574c80(&w1, 1 * B)) != 0)
        goto ERR;
    if ((res = FUN_574c80(&w2, 2 * B)) != 0)
        goto ERR;
    if ((res = FUN_574c80(&w3, 3 * B)) != 0)
        goto ERR;
    if ((res = FUN_574c80(&w4, 4 * B)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&w0, &w1, c)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&w2, &w3, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&w4, &tmp1, &tmp1)) != 0)
        goto ERR;
    if ((res = FUN_575be0(&tmp1, c, c)) != 0)
        goto ERR;
ERR:
    FUN_5747e0(&w0, &w1, &w2, &w3, &w4, &a0, &a1, &a2, &b0, &b1, &b2, &tmp1, &tmp2, (mp_int *)0);
    return res;
}

void *keep_dw_tc1 = (void *)&FUN_576c10;
