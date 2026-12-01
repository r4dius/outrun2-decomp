// flags: /O2 /Ob1 /Gy
// DemonWare bdString construction from a C string: a reference counted buffer rounded up to 64
// bytes, or the shared empty string.
#include "matching.h"
#include <string.h>

class bdMemory
{
public:
    static void *operator new(unsigned int size);
};

struct bdStringHeader
{
    unsigned int m_refCount;
    unsigned int m_length;
    unsigned int m_capacity;
};

extern unsigned int g_7246a4;
extern char g_7246b0[];
extern char *g_7246b4;

inline unsigned int roundCapacity(const unsigned int size)
{
    unsigned int capacity = size >> 6;
    if (size & 0x3f)
        ++capacity;
    return capacity << 6;
}

class bdString
{
public:
    char *m_buffer;

    bdString(const char *s);
};

bdString::bdString(const char *s)
{
    const unsigned int length = strlen(s);
    if (length)
    {
        const unsigned int size = length + 1;
        const unsigned int capacity = roundCapacity(size);
        bdStringHeader *header = (bdStringHeader *)bdMemory::operator new(capacity + sizeof(bdStringHeader));
        header->m_capacity = capacity;
        header->m_length = length;
        header->m_refCount = 1;
        m_buffer = (char *)(header + 1);
        memcpy(m_buffer, s, size);
    }
    else
    {
        *g_7246b4 = 0;
        m_buffer = g_7246b0;
        ++g_7246a4;
    }
}
