// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare bdUnicastConnection control chunk senders: queue a fresh control chunk for sending.
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);

class bdChunk
{
public:
    virtual ~bdChunk();

    int releaseRef()
    {
        return --m_refCount;
    }

    int m_refCount;
};

template <class T>
class bdRefR
{
public:
    T *m_ptr;

    bdRefR(const bdRefR &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    template <class U>
    bdRefR(const U &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    ~bdRefR()
    {
        T *p = m_ptr;
        if (p && p->releaseRef() == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

template <class T>
class bdRefD
{
public:
    T *m_ptr;

    bdRefD(T *p) : m_ptr(p)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    ~bdRefD()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct T_564480 : bdChunk
{
    T_564480();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    int m_data[3];
};

template <class T>
class bdLinkedList
{
public:
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    void insertAfter(void *const pos, const T &data);
};

struct Stopwatch_560040
{
    void FUN_565b00();
};

class bdUnicastConnection
{
public:
    class bdControlChunkStore
    {
    public:
        bdControlChunkStore(bdRefR<bdChunk> chunk, const bool lost) : m_chunk(chunk), m_lost(lost)
        {
        }

        bdRefR<bdChunk> m_chunk;
        bool m_lost;
    };

    bool sendShutdownComplete();

    char pad0[0x94];
    bdLinkedList<bdControlChunkStore> m_controlChunks;
    char padA0[0x100 - 0xa0];
    Stopwatch_560040 m_shutdownTimer;
};

bool bdUnicastConnection::sendShutdownComplete()
{
    {
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x5aa, "dw/info/"), "bdConnection/connections",
                   "uc::sending shutdown complete");
    }
    bdRefD<bdChunk> chunk(new T_564480());
    m_controlChunks.insertAfter(m_controlChunks.m_tail, bdControlChunkStore(chunk, false));
    m_shutdownTimer.FUN_565b00();
    return true;
}
