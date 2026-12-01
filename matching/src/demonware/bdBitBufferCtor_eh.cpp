// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare bdBitBuffer construction: a byte buffer sized for the requested bits and, first, the
// bit telling whether the buffer carries data type headers.
#include "matching.h"

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

class bdReferencable
{
public:
    bdReferencable() : m_refCount(0)
    {
    }
    virtual ~bdReferencable();

    int m_refCount;
};

struct bdByteArray_523a50
{
    unsigned char *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    bdByteArray_523a50() : m_data(0), m_capacity(0), m_size(0)
    {
    }
    void FUN_523640(const void *data, const unsigned int size);
    bdByteArray_523a50(const unsigned int capacity)
        : m_data((unsigned char *)bdMemory::operator new(capacity)), m_capacity(capacity), m_size(0)
    {
    }
    ~bdByteArray_523a50();
};

class D_5236c0 : public bdReferencable
{
public:
    D_5236c0(const unsigned int size, const bool typeChecked);
    D_5236c0(const void *bits, const unsigned int numBits, const bool typeChecked);
    virtual ~D_5236c0();

    void FUN_5236e0(const void *bits, const unsigned int numBits);
    bool FUN_523300(void *bits, const unsigned int numBits);

    bdByteArray_523a50 m_data;
    unsigned int m_14;
    unsigned int m_18;
    unsigned int m_19;
    bool m_failed;
    bool m_typeChecked;
};

D_5236c0::D_5236c0(const unsigned int size, const bool typeChecked)
    : m_data((size >> 3) + ((size & 7) != 0)), m_14(0), m_18(0), m_19(0), m_failed(false), m_typeChecked(typeChecked)
{
    if (typeChecked)
    {
        const unsigned char flag = 0xff;
        FUN_5236e0(&flag, 1);
    }
    else
    {
        const unsigned char flag = 0;
        FUN_5236e0(&flag, 1);
    }
    m_19 = 1;
}

D_5236c0::D_5236c0(const void *bits, const unsigned int numBits, const bool typeChecked)
    : m_14(0), m_18(0), m_19(0), m_failed(false), m_typeChecked(false)
{
    if (typeChecked && numBits)
    {
        m_data.FUN_523640(bits, (numBits >> 3) + ((numBits & 7) != 0));
        m_14 = numBits;
        m_18 = numBits;
        FUN_523300(&m_typeChecked, 1);
    }
    else
    {
        const unsigned char flag = 0;
        FUN_5236e0(&flag, 1);
        FUN_5236e0(bits, numBits);
        m_19 = 1;
    }
}
