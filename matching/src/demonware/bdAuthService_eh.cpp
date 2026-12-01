// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare auth service polling: hand a finished task's reply to handleReply and report the
// status.
#include "matching.h"

class bdMessage
{
public:
    virtual ~bdMessage();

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

    bdReference() : m_ptr(0)
    {
    }
    bdReference(const bdReference &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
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

enum bdLobbyErrorCode
{
    BD_NO_ERROR = 0
};

class bdRemoteTask_52d8f0
{
public:
    virtual void vf0();
    virtual void vf1();
    virtual void vf2();
    virtual bool getReply(bdReference<bdMessage> &reply);
};

class bdAuthService
{
public:
    int m_0;
    bdRemoteTask_52d8f0 *m_task;
    int m_8[2];
    int m_status;
    char pad14[0x4c - 0x14];
    bdLobbyErrorCode m_errorCode;

    bdLobbyErrorCode handleReply(bdReference<bdMessage> reply);
    int FUN_52d8f0();
};

int bdAuthService::FUN_52d8f0()
{
    bdReference<bdMessage> reply;
    if (m_task && m_task->getReply(reply))
    {
        m_errorCode = handleReply(reply);
        m_status = 0;
    }
    return m_status;
}
