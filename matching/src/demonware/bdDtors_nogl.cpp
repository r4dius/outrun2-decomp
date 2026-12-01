// flags: /O2 /Ob1 /Gy
// DemonWare DTLS init packet destructors (the packet base destructor is empty and inline).
#include "matching.h"

unsigned char FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                         const void *data, const unsigned int dataSize);
unsigned char FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, void *data, const unsigned int dataSize);

template <class T>
__forceinline bool appendBasicType(const T value, void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset)
{
    return FUN_525ad0(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) ? true : false;
}

template <class T>
__forceinline bool removeBasicType(T &value, const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                                   unsigned int &newOffset)
{
    return FUN_525b30(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) ? true : false;
}

struct I_524cf0
{
    unsigned int m_address;

    ~I_524cf0();
};

struct A_524e80
{
    I_524cf0 m_address;
    unsigned short m_port;

    bool FUN_524f40(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    bool FUN_524fa0(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
};

struct H_56f580
{
    virtual bool serialize(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    virtual bool deserialize(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);

    unsigned char m_type;
    unsigned char m_version;
    unsigned short m_vtag;
    unsigned short m_counter;
};

bool H_56f580::serialize(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    if (appendBasicType(m_type, buffer, size, offset, newOffset) && appendBasicType(m_version, buffer, size, newOffset, newOffset) &&
        appendBasicType(m_vtag, buffer, size, newOffset, newOffset) &&
        appendBasicType(m_counter, buffer, size, newOffset, newOffset))
        return true;
    newOffset = offset;
    return false;
}

bool H_56f580::deserialize(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    if (FUN_525b30(buffer, size, offset, newOffset, &m_type, sizeof(m_type)) && FUN_525b30(buffer, size, newOffset, newOffset, &m_version, sizeof(m_version)) &&
        FUN_525b30(buffer, size, newOffset, newOffset, &m_vtag, sizeof(m_vtag)) &&
        FUN_525b30(buffer, size, newOffset, newOffset, &m_counter, sizeof(m_counter)))
        return true;
    newOffset = offset;
    return false;
}

struct T_56bed0 : H_56f580
{
    virtual bool serialize(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    virtual bool deserialize(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
    virtual ~T_56bed0();
    static void operator delete(void *p);

    unsigned int m_c;
    unsigned int m_10;
    unsigned short m_14;
    unsigned short m_16;
    unsigned short m_18;
    unsigned short m_1a;
    unsigned short m_1c;
    A_524e80 m_addr;
};

T_56bed0::~T_56bed0()
{
}

bool T_56bed0::serialize(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    if (H_56f580::serialize(buffer, size, offset, newOffset) && appendBasicType(m_c, buffer, size, newOffset, newOffset) &&
        appendBasicType(m_10, buffer, size, newOffset, newOffset) && appendBasicType(m_14, buffer, size, newOffset, newOffset) &&
        appendBasicType(m_16, buffer, size, newOffset, newOffset) && appendBasicType(m_18, buffer, size, newOffset, newOffset) &&
        appendBasicType(m_1a, buffer, size, newOffset, newOffset) && appendBasicType(m_1c, buffer, size, newOffset, newOffset) &&
        m_addr.FUN_524f40(buffer, size, newOffset, newOffset))
        return true;
    newOffset = offset;
    return false;
}

bool T_56bed0::deserialize(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    bool ok = H_56f580::deserialize(buffer, size, offset, newOffset);
    ok = ok && FUN_525b30(buffer, size, newOffset, newOffset, &m_c, sizeof(m_c));
    ok = ok && FUN_525b30(buffer, size, newOffset, newOffset, &m_10, sizeof(m_10));
    ok = ok && FUN_525b30(buffer, size, newOffset, newOffset, &m_14, sizeof(m_14));
    ok = ok && FUN_525b30(buffer, size, newOffset, newOffset, &m_16, sizeof(m_16));
    ok = ok && FUN_525b30(buffer, size, newOffset, newOffset, &m_18, sizeof(m_18));
    ok = ok && FUN_525b30(buffer, size, newOffset, newOffset, &m_1a, sizeof(m_1a));
    ok = ok && FUN_525b30(buffer, size, newOffset, newOffset, &m_1c, sizeof(m_1c));
    ok = ok && m_addr.FUN_524fa0(buffer, size, newOffset, newOffset);
    if (!ok)
        newOffset = offset;
    return ok;
}

struct T_570a10 : H_56f580
{
    virtual bool serialize(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    virtual bool deserialize(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
    virtual ~T_570a10();
    static void operator delete(void *p);

    T_56bed0 m_init;
    unsigned char m_34[0x19];
    unsigned char m_4d[8];
    unsigned char m_55[0x8c];
};


bool T_570a10::serialize(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    if (H_56f580::serialize(buffer, size, offset, newOffset) && m_init.serialize(buffer, size, newOffset, newOffset) &&
        FUN_525ad0(buffer, size, newOffset, newOffset, m_34, sizeof(m_34)) &&
        FUN_525ad0(buffer, size, newOffset, newOffset, m_4d, sizeof(m_4d)) &&
        FUN_525ad0(buffer, size, newOffset, newOffset, m_55, sizeof(m_55)))
        return true;
    newOffset = offset;
    return false;
}

bool T_570a10::deserialize(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    if (H_56f580::deserialize(buffer, size, offset, newOffset) && m_init.deserialize(buffer, size, newOffset, newOffset) &&
        FUN_525b30(buffer, size, newOffset, newOffset, m_34, sizeof(m_34)) &&
        FUN_525b30(buffer, size, newOffset, newOffset, m_4d, sizeof(m_4d)) &&
        FUN_525b30(buffer, size, newOffset, newOffset, m_55, sizeof(m_55)))
        return true;
    newOffset = offset;
    return false;
}

T_570a10::~T_570a10()
{
}

// ---------------------------------------------------------------- queue of references

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

struct R_562260 : bdMemory
{
    void *m_value;
    R_562260 *m_next;
    R_562260 *m_prev;

    ~R_562260();
};

struct Q_55d1b0
{
    R_562260 *m_head;
    R_562260 *m_tail;
    unsigned int m_size;

    ~Q_55d1b0();
};

Q_55d1b0::~Q_55d1b0()
{
    while (m_head)
    {
        R_562260 *next = m_head->m_next;
        delete m_head;
        m_head = next;
    }
    m_tail = 0;
    m_size = 0;
}

// ---------------------------------------------------------------- bdHashTiger192 (kept outside link-time code
// generation: callers in /GL files must not inline it)

struct D_525cd0
{
    virtual ~D_525cd0();
    static void operator delete(void *p);
};

struct bdHashTiger192 : D_525cd0
{
    virtual ~bdHashTiger192();
    static void operator delete(void *p);
};

bdHashTiger192::~bdHashTiger192()
{
}
