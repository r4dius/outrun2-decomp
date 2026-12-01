// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, seventeenth file).
#include "matching.h"

struct Elem_4f15d0
{
    Elem_4f15d0();
    ~Elem_4f15d0();
    char data[0x20];
};

struct Chunk_4f1730
{
    Elem_4f15d0 elems[32];
    Chunk_4f1730 *next;

    Chunk_4f1730()
    {
        next = 0;
    }
};

struct Pool_4f1730
{
    int count;
    Chunk_4f1730 *head;
    Chunk_4f1730 *tail;
    int tailIndex;

    Elem_4f15d0 *FUN_4f1730(int);
};

// NONMATCHING: register and stack allocation of the chunk walk differ
Elem_4f15d0 *Pool_4f1730::FUN_4f1730(int index)
{
    int chunk = index >> 5;
    int n;
    Chunk_4f1730 *c;
    if (!head)
    {
        c = new Chunk_4f1730;
        head = c;
        tail = c;
    }
    if (chunk >= tailIndex)
    {
        c = tail;
        n = chunk - tailIndex;
    }
    else
    {
        c = head;
        n = chunk;
    }
    if (n)
    {
        do
        {
            Chunk_4f1730 **link = &c->next;
            c = *link;
            if (!c)
            {
                c = new Chunk_4f1730;
                *link = c;
            }
        } while (--n);
    }
    if (index >= count)
        count = index + 1;
    tail = c;
    tailIndex = chunk;
    return &c->elems[index & 31];
}
KEEP_METHOD(Elem_4f15d0 *, Pool_4f1730, FUN_4f1730, (int))
