// flags: /O2 /Ob1 /Gy /arch:SSE
// DemonWare small helpers without a funcsig: power of two rounding, half to float conversion,
// per-entry float fill, and the lobby message factory constructor.
#include "matching.h"

unsigned int FUN_5253d0(const unsigned int n)
{
    unsigned int x = n;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    x &= ~(x >> 1);
    if (x != n)
        x <<= 1;
    return x;
}

float FUN_522aa0(const short half)
{
    unsigned int bits = 0;
    if (half)
    {
        const int value = half;
        bits = (((value & 0x7fff) + 0x1c000) << 13) | ((value & 0xffff8000) << 16);
    }
    return *(float *)&bits;
}

struct Entry_5222b0
{
    int m_data[9];
    float m_24;
    int m_28;
};

struct Entries_5222b0
{
    int m_0;
    int m_4;
    unsigned int m_size;
    Entry_5222b0 *m_entries;

    void FUN_5222b0(const float value);
    void FUN_5222f0(const float *values);
};

void Entries_5222b0::FUN_5222b0(const float value)
{
    for (unsigned int i = 1; i < m_size; ++i)
        m_entries[i].m_24 = value;
}

void Entries_5222b0::FUN_5222f0(const float *values)
{
    for (unsigned int i = 1; i < m_size; ++i)
    {
        if (values)
            m_entries[i].m_24 = *values++;
        else
            m_entries[i].m_24 = 0.0f;
    }
}

void (Entries_5222b0::*keep_dw_ps3)(const float *) = &Entries_5222b0::FUN_5222f0;

// ---------------------------------------------------------------- lobby message factory

class bdLobbyMessage;
class bdHashingClass;

template <class T>
class bdCreatorBase;

template <class K, class V, class H>
class bdHashMap
{
public:
    bdHashMap(const unsigned int initialCapacity, const float loadFactor)
    {
        createMap(initialCapacity, loadFactor);
    }

    void createMap(const unsigned int initialCapacity, const float loadFactor);

    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    void **m_map;
};

struct T_52ef50
{
    T_52ef50() : m_4(4, 0.75f)
    {
    }
    virtual ~T_52ef50();

    bdHashMap<unsigned int, bdCreatorBase<bdLobbyMessage> *, bdHashingClass> m_4;
};

struct T_52f020 : T_52ef50
{
    T_52f020();
    virtual ~T_52f020();
};

T_52f020::T_52f020()
{
}

void *keep_dw_ps0 = (void *)&FUN_5253d0;
void *keep_dw_ps1 = (void *)&FUN_522aa0;
void (Entries_5222b0::*keep_dw_ps2)(const float) = &Entries_5222b0::FUN_5222b0;
