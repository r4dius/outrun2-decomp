// Game functions from 0x4b99e0 upwards (seventy-third batch).
#include "matching.h"

struct Vec3_m3bu
{
    float x;
    float y;
    float z;
};

struct Car_m3bu
{
    char pad0[0x14];
    Vec3_m3bu pos;
    char pad20[0x5c - 0x20];
    char track[8];
    short lap;
    char pad66[0x1f8 - 0x66];
    int f1f8;
};

struct Race_m3bu
{
    char pad0[0x7660];
    Car_m3bu *car;
};

struct Ev_m3bu
{
    short w0;
    short w2;
    char pad4[4];
    int kind;
};

struct Sample_m3bu
{
    int id;
    float along;
};
extern Sample_m3bu g_856948[];
void FUN_43d920(int *, int *, void *, int);
void FUN_43d1d0(int, int, Vec3_m3bu *, Vec3_m3bu *, Vec3_m3bu *, Vec3_m3bu *);
void FUN_40efa0(Vec3_m3bu *, Vec3_m3bu *, Vec3_m3bu *);

struct Hook_50bb30
{
    int f0;
    Race_m3bu *race;
    char pad8[8];
    int count;
    int done;
    int finished;

    void FUN_50b780();
    void FUN_50bb30(Ev_m3bu *);
};

// NONMATCHING: load/multiply order of the projection denominator
void Hook_50bb30::FUN_50bb30(Ev_m3bu *e)
{
    if (e->kind == 4)
    {
        Car_m3bu *car = race->car;
        int n = car->lap - e->w0;
        if (n >= 0 && n < 300 && done < n)
        {
            do
            {
                int segA;
                int segB;
                Vec3_m3bu dir;
                Vec3_m3bu p0;
                Vec3_m3bu p1;
                g_856948[count].id = car->f1f8;
                FUN_43d920(&segA, &segB, car->track, -1);
                FUN_43d1d0(segA, 0, &dir, &dir, &dir, &p0);
                FUN_43d1d0(segB, 0, &dir, &dir, &p1, &dir);
                FUN_40efa0(&dir, &p1, &p0);
                g_856948[count].along = ((car->pos.z - p0.z) * dir.z + (car->pos.x - p0.x) * dir.x + (car->pos.y - p0.y) * dir.y) / (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
                count++;
                done++;
            } while (done < n);
        }
        done = n;
        return;
    }
    if (e->kind >= 7 && !finished)
    {
        FUN_50b780();
        finished = 1;
    }
}
KEEP_METHOD(void, Hook_50bb30, FUN_50bb30, (Ev_m3bu *))
