// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare accessors returning a counted reference by value (unwind-aware return slot).
#include "matching.h"

class bdReferencable
{
public:
    virtual ~bdReferencable();
    int m_refCount;
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    bdReference(const bdReference &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    ~bdReference()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

// ---------------------------------------------------------------- references returned by value

struct S_5277f0
{
    char pad0[0x1c];
    bdReference<bdReferencable> m_1c;

    bdReference<bdReferencable> FUN_5277f0() const;
};

bdReference<bdReferencable> S_5277f0::FUN_5277f0() const
{
    return m_1c;
}

struct S_5300e0
{
    char pad0[0x2c];
    bdReference<bdReferencable> m_2c;

    bdReference<bdReferencable> FUN_5300e0() const;
};

bdReference<bdReferencable> S_5300e0::FUN_5300e0() const
{
    return m_2c;
}

struct S_534420
{
    bdReference<bdReferencable> m_0;
    int m_4;
    bdReference<bdReferencable> m_8;
    int m_c;
    bdReference<bdReferencable> m_10;

    bdReference<bdReferencable> FUN_534420() const;
    bdReference<bdReferencable> FUN_534500() const;
    bdReference<bdReferencable> FUN_534520() const;
};

bdReference<bdReferencable> S_534420::FUN_534420() const
{
    return m_0;
}

bdReference<bdReferencable> S_534420::FUN_534500() const
{
    return m_8;
}

bdReference<bdReferencable> S_534420::FUN_534520() const
{
    return m_10;
}

template <class T>
class bdArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    T &operator[](const unsigned int i);
};

class bdLobbyMessage : public bdReferencable
{
};

struct S_529ad0
{
    char pad0[8];
    bdArray<bdReference<bdLobbyMessage> > m_messages;

    bdReference<bdLobbyMessage> FUN_529ad0(const unsigned int i);
};

bdReference<bdLobbyMessage> S_529ad0::FUN_529ad0(const unsigned int i)
{
    return m_messages[i];
}

bdReference<bdReferencable> (S_5277f0::*keep_dw_s2_13)() const = &S_5277f0::FUN_5277f0;
bdReference<bdReferencable> (S_5300e0::*keep_dw_s2_14)() const = &S_5300e0::FUN_5300e0;
bdReference<bdReferencable> (S_534420::*keep_dw_s2_15)() const = &S_534420::FUN_534420;
bdReference<bdReferencable> (S_534420::*keep_dw_s2_16)() const = &S_534420::FUN_534500;
bdReference<bdReferencable> (S_534420::*keep_dw_s2_17)() const = &S_534420::FUN_534520;
bdReference<bdLobbyMessage> (S_529ad0::*keep_dw_s2_18)(const unsigned int) = &S_529ad0::FUN_529ad0;


struct S_55c950
{
    int m_0;
    bdReference<bdReferencable> m_4;
    int m_8;
    bdReference<bdReferencable> m_c;

    bdReference<bdReferencable> FUN_55c950() const;
    bdReference<bdReferencable> FUN_55e2e0() const;
};

bdReference<bdReferencable> S_55c950::FUN_55c950() const
{
    return m_c;
}

bdReference<bdReferencable> S_55c950::FUN_55e2e0() const
{
    return m_4;
}

bdReference<bdReferencable> (S_55c950::*keep_dw_eh_0)() const = &S_55c950::FUN_55c950;
bdReference<bdReferencable> (S_55c950::*keep_dw_eh_1)() const = &S_55c950::FUN_55e2e0;

struct bdStopwatch_560b40
{
    int m_data[4];

    void FUN_565af0();
};

struct S_560b40
{
    char pad0[0xb0];
    bdStopwatch_560b40 m_timer;

    bool FUN_55fc40(bdReference<bdReferencable> chunk);
    void FUN_560b40(const bdReference<bdReferencable> &chunk);
};

void S_560b40::FUN_560b40(const bdReference<bdReferencable> &chunk)
{
    m_timer.FUN_565af0();
    FUN_55fc40(chunk);
}

void (S_560b40::*keep_dw_eh_2)(const bdReference<bdReferencable> &) = &S_560b40::FUN_560b40;

struct S_56bdc0
{
    char pad0[0x34];
    bdReference<bdReferencable> m_34;

    bdReference<bdReferencable> FUN_56bdc0() const;
};

bdReference<bdReferencable> S_56bdc0::FUN_56bdc0() const
{
    return m_34;
}

bdReference<bdReferencable> (S_56bdc0::*keep_dw_eh_3)() const = &S_56bdc0::FUN_56bdc0;
