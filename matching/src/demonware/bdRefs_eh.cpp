// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare counted references taken by value (assignment, pairs) and reference array shrinking,
// named by address.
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
    virtual ~bdReferencable();

    int releaseRef()
    {
        return --m_refCount;
    }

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

    bdReference &operator=(const bdReference &other)
    {
        if (&other != this)
        {
            if (m_ptr && m_ptr->releaseRef() == 0)
                delete m_ptr;
            m_ptr = other.m_ptr;
            if (m_ptr)
                ++m_ptr->m_refCount;
        }
        return *this;
    }
};

// ---------------------------------------------------------------- assignment from a by-value reference

struct bdRefHolder_525f50
{
    int m_0;
    bdReference<bdReferencable> m_4;

    void FUN_525fb0(bdReference<bdReferencable> ref);
};

void bdRefHolder_525f50::FUN_525fb0(bdReference<bdReferencable> ref)
{
    m_4 = ref;
}

struct bdRefHolder_566f40
{
    bdReference<bdReferencable> m_0;

    void FUN_566f40(bdReference<bdReferencable> ref);
};

void bdRefHolder_566f40::FUN_566f40(bdReference<bdReferencable> ref)
{
    m_0 = ref;
}

void (bdRefHolder_525f50::*keep_dw_rf0)(bdReference<bdReferencable>) = &bdRefHolder_525f50::FUN_525fb0;
void (bdRefHolder_566f40::*keep_dw_rf1)(bdReference<bdReferencable>) = &bdRefHolder_566f40::FUN_566f40;

