// flags: /O2 /Ob1 /Gy
// DemonWare reference holders compiled outside link-time code generation.
#include "matching.h"

class bdReferencable
{
public:
    virtual ~bdReferencable();
    int m_refCount;
};

struct bdRefHolder_525f50
{
    int m_0;
    bdReferencable *m_ptr;

    void FUN_525f50();
    void FUN_525f80();
};

void bdRefHolder_525f50::FUN_525f50()
{
    bdReferencable *p = m_ptr;
    if (p && --p->m_refCount == 0)
    {
        delete m_ptr;
        m_ptr = 0;
    }
}

void bdRefHolder_525f50::FUN_525f80()
{
    m_0 = 0;
    bdReferencable *p = m_ptr;
    if (p && --p->m_refCount == 0)
        delete m_ptr;
    m_ptr = 0;
}

void (bdRefHolder_525f50::*keep_dw_sm6)() = &bdRefHolder_525f50::FUN_525f50;
void (bdRefHolder_525f50::*keep_dw_sm7)() = &bdRefHolder_525f50::FUN_525f80;

// bdInetAddr::operator= (its callers do not know which registers it keeps)
class bdInAddr
{
public:
    unsigned int m_addr;
};

class bdInetAddr
{
public:
    bdInAddr m_addr;

    void FUN_524d30(const bdInetAddr &other);
};

void bdInetAddr::FUN_524d30(const bdInetAddr &other)
{
    m_addr.m_addr = other.m_addr.m_addr;
}
