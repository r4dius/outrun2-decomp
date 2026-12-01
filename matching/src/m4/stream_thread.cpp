// flags: /O2 /Ob1 /GL /Gy /GS
// Streaming thread: copies or inflates pending read requests.
#include "matching.h"
#include <string.h>

extern "C" __declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void *, unsigned long);
extern "C" __declspec(dllimport) unsigned long __stdcall SuspendThread(void *);
extern "C" __declspec(dllimport) int __stdcall ReleaseSemaphore(void *, long, long *);
extern "C" __declspec(dllimport) void *__stdcall CreateSemaphoreA(void *, long, long, const char *);
extern "C" __declspec(dllimport) int __stdcall CloseHandle(void *);

struct ZStream_423530
{
    const unsigned char *next_in;
    unsigned int avail_in;
    unsigned long total_in;
    unsigned char *next_out;
    unsigned int avail_out;
};

struct Stream_423530
{
    char pad0[8];
    unsigned int position;
    char padc[0x1c];
    ZStream_423530 *z;
};

struct Request_423530
{
    unsigned char *dest;
    const unsigned char *src;
    unsigned int size;
    unsigned int remaining;
    unsigned int done;
    int slot;
    Stream_423530 *stream;
};

struct Slot_423530
{
    char pad0[0xc];
    int pending;
};

extern unsigned int g_7528ec;
extern const float g_62814c;
extern void *g_955a5c;
extern Slot_423530 *g_955a98;
extern void *g_955ab4;
extern int g_95aff8;
float FUN_449df0();
int FUN_43aa80(ZStream_423530 *z, int flush);
void FUN_4234a0(Request_423530 *r);
void FUN_423670(Request_423530 *r);

// NONMATCHING: EXE passes the request to FUN_4234a0 in ebx; left and chunk registers swapped
void FUN_423530(Request_423530 *r)
{
    unsigned char discard[64];
    if (!r->remaining)
        return;
    ZStream_423530 *z = r->stream->z;
    if (z)
    {
        z->next_in = r->src;
        z->avail_in = r->size;
        unsigned int chunk;
        unsigned int left = r->remaining;
        if (r->dest)
        {
            do
            {
                chunk = g_7528ec;
                if (left < chunk)
                    chunk = left;
                if (FUN_449df0() > g_62814c)
                    SuspendThread(g_955a5c);
                z->avail_out = chunk;
                FUN_43aa80(z, 0);
                left += z->avail_out - chunk;
                if (!left)
                    break;
            } while (z->avail_in);
        }
        else
        {
            do
            {
                chunk = left < 64 ? left : 64;
                z->avail_out = chunk;
                z->next_out = discard;
                FUN_43aa80(z, 0);
                left += z->avail_out - chunk;
                if (!left)
                    break;
            } while (z->avail_in);
        }
        r->remaining = left;
        r->done += r->size - z->avail_in;
    }
    else
    {
        memcpy(r->dest, r->src, r->size);
        r->remaining -= r->size;
        r->done += r->size;
    }
    g_955a98[r->slot].pending--;
    if (!r->remaining)
    {
        if (r->stream->z)
            r->stream->position += r->done;
        FUN_4234a0(r);
    }
}

unsigned long __stdcall FUN_423940(void *param)
{
    Request_423530 r;
    r.remaining = 0;
    while (g_95aff8 == 1)
    {
        if (WaitForSingleObject(g_955ab4, 0) == 0)
        {
            FUN_423670(&r);
        }
        else
        {
            FUN_423530(&r);
            WaitForSingleObject(g_955ab4, 0xffffffff);
            FUN_423670(&r);
        }
    }
    g_95aff8 = 0;
    return 0;
}
KEEP_FUNCTION(FUN_423940)

struct Handler_423bd0;

struct Buffer_423bd0
{
    char pad0[0x38];
};

struct Job_423bd0
{
    char pad0[0xc];
    int id;
    int active;
    char pad14[8];
    int pending;
    void *done;
    char pad24[4];
    Buffer_423bd0 *buffer;
    Handler_423bd0 *handler;
};

struct Handler_423bd0
{
    char pad0[0x10];
    void (*finish)(Job_423bd0 *job);
};

struct QueueItem
{
    Job_423bd0 *job;
    QueueItem *next;
};

struct Queue
{
    QueueItem *head;
    void *lock;
};

QueueItem *FUN_4243c0(Queue *list, QueueItem *node);

extern Queue g_955a60;
extern Buffer_423bd0 *g_955ab8;
extern unsigned int g_955abc;
extern void *g_955a80;
extern QueueItem *g_955a7c;

int FUN_423bd0(QueueItem *handle)
{
    QueueItem *node = FUN_4243c0(&g_955a60, handle);
    if (node)
    {
        Job_423bd0 *job = node->job;
        if (job)
        {
            if (job->pending)
            {
                job->done = CreateSemaphoreA(0, 0, 1, 0);
                WaitForSingleObject(job->done, 0xffffffff);
                CloseHandle(job->done);
                job->done = 0;
            }
            if (job->handler->finish)
                job->handler->finish(job);
            if (job->buffer)
                g_955abc &= ~(1 << (job->buffer - g_955ab8));
            if (!g_955a80 || !WaitForSingleObject(g_955a80, 0xffffffff))
            {
                node->next = g_955a7c;
                g_955a7c = node;
                ReleaseSemaphore(g_955a80, 1, 0);
            }
            return 0;
        }
    }
    return -1;
}
KEEP_FUNCTION(FUN_423bd0)

extern void *g_955aac;
extern QueueItem *g_955aa4;
extern void *g_955a90;
extern QueueItem *g_955a88;

int FUN_423e30(int unused, int id)
{
    if (id != (int)0x80000000)
    {
        if (!WaitForSingleObject(g_955aac, 0xffffffff))
        {
            QueueItem *n = g_955aa4;
            if (n)
            {
                Job_423bd0 *job;
                do
                {
                    job = n->job;
                    if (job->id == id)
                        break;
                    n = n->next;
                } while (n);
                if (job->id == id)
                {
                    job->active = 0;
                    ReleaseSemaphore(g_955aac, 1, 0);
                    return 0;
                }
            }
            ReleaseSemaphore(g_955aac, 1, 0);
        }
        if (!WaitForSingleObject(g_955a90, 0xffffffff))
        {
            QueueItem *n = g_955a88;
            if (n)
            {
                Job_423bd0 *job;
                do
                {
                    job = n->job;
                    if (job->id == id)
                        break;
                    n = n->next;
                } while (n);
                if (job->id == id)
                {
                    job->active = 0;
                    ReleaseSemaphore(g_955a90, 1, 0);
                    return 0;
                }
            }
            ReleaseSemaphore(g_955a90, 1, 0);
        }
        return 1;
    }
    return 1;
}
KEEP_FUNCTION(FUN_423e30)
