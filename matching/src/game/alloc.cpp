// Zero-filled array allocators.
#include "matching.h"
#include <stdlib.h>
#include <string.h>

void *FUN_51f6f0(int count)
{
    size_t size = count * 32;
    void *p = malloc(size);
    memset(p, 0, size);
    return p;
}

void *FUN_520390(int count)
{
    size_t size = count * 0x74;
    void *p = malloc(size);
    memset(p, 0, size);
    return p;
}

void *FUN_5203f0(int count)
{
    size_t size = count * 0x78;
    void *p = malloc(size);
    memset(p, 0, size);
    return p;
}

void *FUN_520420(int count)
{
    size_t size = count * 0x34;
    void *p = malloc(size);
    memset(p, 0, size);
    return p;
}

void *FUN_520480(int count)
{
    size_t size = count * 0x4c;
    void *p = malloc(size);
    memset(p, 0, size);
    return p;
}

void *FUN_5204b0(int count)
{
    size_t size = count * 8;
    void *p = malloc(size);
    memset(p, 0, size);
    return p;
}

void *FUN_5204e0(int count)
{
    size_t size = count * 0x2c;
    void *p = malloc(size);
    memset(p, 0, size);
    return p;
}

void *FUN_520510(int count)
{
    size_t size = count * 16;
    void *p = malloc(size);
    memset(p, 0, size);
    return p;
}

void *FUN_520540(int count)
{
    size_t size = count * 0x44;
    void *p = malloc(size);
    memset(p, 0, size);
    return p;
}
KEEP_FUNCTION(FUN_51f6f0)
KEEP_FUNCTION(FUN_520390)
KEEP_FUNCTION(FUN_5203f0)
KEEP_FUNCTION(FUN_520420)
KEEP_FUNCTION(FUN_520480)
KEEP_FUNCTION(FUN_5204b0)
KEEP_FUNCTION(FUN_5204e0)
KEEP_FUNCTION(FUN_520510)
KEEP_FUNCTION(FUN_520540)
