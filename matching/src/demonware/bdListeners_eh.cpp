// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare connection listener notification: every registered listener gets a counted reference
// to the connection.
#include "matching.h"

class bdConnection
{
public:
    virtual ~bdConnection();

    int m_refCount;
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    bdReference(T *p) : m_ptr(p)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    bdReference(const bdReference &other);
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

class bdConnectionListener
{
public:
    virtual void onConnect(bdReference<bdConnection> connection);
    virtual void onConnectFailed(bdReference<bdConnection> connection);
    virtual void onDisconnect(bdReference<bdConnection> connection);
    virtual void onReconnect(bdReference<bdConnection> connection);
    virtual void onReconnectFailed(bdReference<bdConnection> connection);
};

template <class T>
class bdFastArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    T &operator[](const unsigned int i);
};

struct C_55b6d0 : bdConnection
{
    char pad8[0x50 - 8];
    bdFastArray<bdConnectionListener *> m_listeners;

    void FUN_55b6d0();
    void FUN_55b620(const bool success);
};

void C_55b6d0::FUN_55b620(const bool success)
{
    for (unsigned int i = 0; i < m_listeners.m_size; ++i)
    {
        if (success)
            m_listeners[i]->onConnectFailed(this);
        else
            m_listeners[i]->onDisconnect(this);
    }
}

void C_55b6d0::FUN_55b6d0()
{
    for (unsigned int i = 0; i < m_listeners.m_size; ++i)
        m_listeners[i]->onReconnect(this);
}

struct C_55eee0 : bdConnection
{
    char pad8[0x50 - 8];
    bdFastArray<bdConnectionListener *> m_listeners;
    int m_5c;
    int m_status;

    void FUN_55eee0();
    void FUN_55ef50();
    void FUN_55ee30(const bool success);
    void FUN_5615e0();
};

void C_55eee0::FUN_5615e0()
{
    switch (m_status)
    {
    case 1:
        for (unsigned int i = 0; i < m_listeners.m_size; ++i)
            m_listeners[i]->onConnectFailed(this);
        m_status = 2;
        break;
    case 3:
        for (unsigned int i = 0; i < m_listeners.m_size; ++i)
            m_listeners[i]->onReconnect(this);
        m_status = 4;
        break;
    }
}

void C_55eee0::FUN_55ee30(const bool success)
{
    for (unsigned int i = 0; i < m_listeners.m_size; ++i)
    {
        if (success)
            m_listeners[i]->onConnectFailed(this);
        else
            m_listeners[i]->onDisconnect(this);
    }
}

void C_55eee0::FUN_55eee0()
{
    for (unsigned int i = 0; i < m_listeners.m_size; ++i)
        m_listeners[i]->onReconnect(this);
}

void C_55eee0::FUN_55ef50()
{
    for (unsigned int i = 0; i < m_listeners.m_size; ++i)
        m_listeners[i]->onReconnectFailed(this);
}
