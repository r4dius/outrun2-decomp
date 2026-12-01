// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare messages built on the (kind, id) header: their virtual destructors release the held
// reference and chain to the header destructor.
#include "matching.h"

struct C_627ff8
{
    virtual ~C_627ff8();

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

    ~bdReference()
    {
        T *p = m_ptr;
        if (p && p->releaseRef() == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct Msg_433760
{
    virtual void FUN_vf0();
    ~Msg_433760();

    int m_kind;
    int m_id;
};

struct C_5eb5d0_m : Msg_433760
{
    virtual ~C_5eb5d0_m();
    static void operator delete(void *p);

    int m_c[4];
    bdReference<C_627ff8> m_ref;
};

C_5eb5d0_m::~C_5eb5d0_m()
{
}

struct C_5eb724 : Msg_433760
{
    virtual ~C_5eb724();
    static void operator delete(void *p);
};

C_5eb724::~C_5eb724()
{
}
