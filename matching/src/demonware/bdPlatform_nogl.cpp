// flags: /O2 /Ob1 /Gy
// DemonWare platform layer: bdMallocMemory allocation entry points, bdFree, the stopwatch clock
// and socket creation.
#include "matching.h"
#include <stdlib.h>
#include <string.h>

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceFrequency(__int64 *frequency);
extern "C" __declspec(dllimport) unsigned int __stdcall socket(int af, int type, int protocol);
extern "C" __declspec(dllimport) int __stdcall setsockopt(unsigned int s, int level, int name, const char *value,
                                                          int length);

// ---------------------------------------------------------------- bdMallocMemory

class bdMallocMemory
{
public:
    struct bdMemoryChainElement
    {
        unsigned short m_magic;
        unsigned int m_size;
        bool m_aligned;
        bdMemoryChainElement *m_prev;
        bdMemoryChainElement *m_next;
    };

    static void *__cdecl allocate(unsigned int size);
    static void *__cdecl alignedAllocate(unsigned int size, unsigned int align);
    static void *__cdecl reallocate(void *p, unsigned int size);
    static void *__cdecl alignedReallocate(void *p, unsigned int size, unsigned int align);
    static void __cdecl eraseMemory(bdMemoryChainElement *e);
};

struct bdMemoryChainElement;
void *FUN_525cf0(bdMemoryChainElement *e, const unsigned int size, const bool aligned);
void *bdAlignedOffsetMalloc(const size_t size, const size_t align, const size_t offset);
void *FUN_525ec0(void *p, unsigned int oldSize, unsigned int size, unsigned int align, unsigned int offset);

void *__cdecl bdMallocMemory::allocate(unsigned int size)
{
    bdMemoryChainElement *block = (bdMemoryChainElement *)bdAlignedOffsetMalloc(size + sizeof(bdMemoryChainElement), 8, sizeof(bdMemoryChainElement));
    return FUN_525cf0((::bdMemoryChainElement *)block, size, false);
}

void *__cdecl bdMallocMemory::reallocate(void *p, unsigned int size)
{
    if (p)
    {
        bdMemoryChainElement *e = (bdMemoryChainElement *)p - 1;
        unsigned int oldSize = e->m_size + sizeof(bdMemoryChainElement);
        eraseMemory(e);
        bdMemoryChainElement *block = (bdMemoryChainElement *)FUN_525ec0(e, oldSize, size + sizeof(bdMemoryChainElement), 8, sizeof(bdMemoryChainElement));
        return FUN_525cf0((::bdMemoryChainElement *)block, size, false);
    }
    bdMemoryChainElement *block = (bdMemoryChainElement *)bdAlignedOffsetMalloc(size + sizeof(bdMemoryChainElement), 8, sizeof(bdMemoryChainElement));
    return FUN_525cf0((::bdMemoryChainElement *)block, size, false);
}

void *__cdecl bdMallocMemory::alignedAllocate(unsigned int size, unsigned int align)
{
    bdMemoryChainElement *block = (bdMemoryChainElement *)bdAlignedOffsetMalloc(size + sizeof(bdMemoryChainElement), align, sizeof(bdMemoryChainElement));
    return FUN_525cf0((::bdMemoryChainElement *)block, size, true);
}

void *__cdecl bdMallocMemory::alignedReallocate(void *p, unsigned int size, unsigned int align)
{
    if (p)
    {
        bdMemoryChainElement *e = (bdMemoryChainElement *)p - 1;
        unsigned int oldSize = e->m_size + sizeof(bdMemoryChainElement);
        eraseMemory(e);
        bdMemoryChainElement *block = (bdMemoryChainElement *)FUN_525ec0(e, oldSize, size + sizeof(bdMemoryChainElement), align, sizeof(bdMemoryChainElement));
        return FUN_525cf0((::bdMemoryChainElement *)block, size, true);
    }
    bdMemoryChainElement *block = (bdMemoryChainElement *)bdAlignedOffsetMalloc(size + sizeof(bdMemoryChainElement), align, sizeof(bdMemoryChainElement));
    return FUN_525cf0((::bdMemoryChainElement *)block, size, true);
}

void bdFree(void *p)
{
    free(((void **)p)[-1]);
}

// ---------------------------------------------------------------- bdStopwatch

unsigned __int64 FUN_534a90();

float FUN_534ab0(const unsigned __int64 start, const unsigned __int64 end)
{
    __int64 frequency;
    QueryPerformanceFrequency(&frequency);
    return (float)(__int64)(end - start) / (float)frequency;
}

class bdStopwatch
{
public:
    unsigned __int64 m_start;
    unsigned __int64 m_stop;

    void start();
    float getElapsedTimeInSeconds();
};

void bdStopwatch::start()
{
    m_start = 0;
    m_stop = 0;
}

float bdStopwatch::getElapsedTimeInSeconds()
{
    if (m_start)
        return FUN_534ab0(m_start, FUN_534a90());
    return 0.0f;
}

// ---------------------------------------------------------------- sockets

class bdPlatformSocket
{
public:
    static int __cdecl create(bool broadcast);
};

int __cdecl bdPlatformSocket::create(bool broadcast)
{
    int s = (int)socket(2, 2, 0x11);
    if (broadcast)
    {
        bool value = true;
        if (setsockopt(s, 0xffff, 0x20, (const char *)&value, sizeof(value)) != 0)
            return -1;
    }
    return s;
}

class bdPlatformStreamSocket
{
public:
    static int __cdecl create();
};

int __cdecl bdPlatformStreamSocket::create()
{
    return (int)socket(2, 1, 6);
}

void *keep_dw_pl0 = (void *)&bdMallocMemory::allocate;
void *keep_dw_pl1 = (void *)&bdMallocMemory::reallocate;
void *keep_dw_pl2 = (void *)&bdMallocMemory::alignedAllocate;
void *keep_dw_pl3 = (void *)&bdMallocMemory::alignedReallocate;
void *keep_dw_pl4 = (void *)&bdFree;
void *keep_dw_pl5 = (void *)&FUN_534ab0;
void (bdStopwatch::*keep_dw_pl6)() = &bdStopwatch::start;
float (bdStopwatch::*keep_dw_pl7)() = &bdStopwatch::getElapsedTimeInSeconds;
void *keep_dw_pl8 = (void *)&bdPlatformSocket::create;
void *keep_dw_pl9 = (void *)&bdPlatformStreamSocket::create;


// ---------------------------------------------------------------- bdInetAddr dotted string

struct in_addr_534a30
{
    unsigned int s_addr;
};

extern "C" __declspec(dllimport) char *__stdcall inet_ntoa(in_addr_534a30 in);
unsigned int FUN_431ba0(char *dst, const char *src, unsigned int size);

struct bdInetAddr_534a30
{
    in_addr_534a30 m_addr;

    unsigned int FUN_534a30(char *buffer, const unsigned int size) const;

    bool getString(char *buffer, const unsigned int size) const
    {
        bool ok = false;
        const char *s = inet_ntoa(m_addr);
        if (s)
        {
            FUN_431ba0(buffer, s, size);
            ok = true;
        }
        return ok;
    }
};

unsigned int bdInetAddr_534a30::FUN_534a30(char *buffer, const unsigned int size) const
{
    unsigned int length = 0;
    if (getString(buffer, size))
        length = strlen(buffer);
    return length;
}

// ---------------------------------------------------------------- socket blocking mode

extern "C" __declspec(dllimport) int __stdcall ioctlsocket(unsigned int s, long cmd, unsigned long *argp);

bool FUN_5667e0(int *handle, const bool blocking)
{
    if (*handle == -1)
        return false;
    unsigned long nonBlocking;
    if (!blocking)
    {
        nonBlocking = 1;
        return ioctlsocket(*handle, 0x8004667e, &nonBlocking) == 0;
    }
    nonBlocking = 0;
    return ioctlsocket(*handle, 0x8004667e, &nonBlocking) == 0;
}

// ---------------------------------------------------------------- host name lookup

struct hostent_5349b0
{
    char *h_name;
    char **h_aliases;
    short h_addrtype;
    short h_length;
    char **h_addr_list;
};

extern "C" __declspec(dllimport) hostent_5349b0 *__stdcall gethostbyname(const char *name);
extern "C" __declspec(dllimport) unsigned long __stdcall inet_addr(const char *cp);
extern "C" int __cdecl isalpha(int c);

unsigned int FUN_5349b0(const char *host, unsigned int *addresses, const unsigned int count)
{
    unsigned int found = 0;
    if (isalpha(host[0]))
    {
        hostent_5349b0 *entry = gethostbyname(host);
        if (entry)
        {
            unsigned int i;
            for (i = 0; i < count; ++i)
            {
                if (!entry->h_addr_list[i])
                    break;
                addresses[i] = *(unsigned int *)entry->h_addr_list[i];
            }
            return i;
        }
    }
    else
    {
        *addresses = inet_addr(host);
        return 1;
    }
    return found;
}

// ---------------------------------------------------------------- address handle description

struct bdAddr_566fd0
{
    unsigned int FUN_525000(char *buffer, const unsigned int size) const;
};

struct bdSocketRouter_566fd0
{
    bool FUN_5274d0();
};

struct bdAddrHandle_566fd0
{
    int m_0;
    int m_4;
    int m_status;
    bdAddr_566fd0 m_addr;
    int m_10;
    bdSocketRouter_566fd0 *m_router;
};

struct bdAddrHandleRef_566fd0
{
    bdAddrHandle_566fd0 *m_ptr;
};

unsigned int __stdcall FUN_566fd0(const bdAddrHandleRef_566fd0 &handle, char *buffer, const unsigned int size)
{
    bdAddrHandle_566fd0 *h = handle.m_ptr;
    if (h->m_status == 3)
        return h->m_addr.FUN_525000(buffer, size);
    if (h->m_router->FUN_5274d0())
    {
        const char *text = "loopback";
        FUN_431ba0(buffer, text, size);
        return strlen(text);
    }
    const char *text = "not resolved";
    FUN_431ba0(buffer, text, size);
    return strlen(text);
}
