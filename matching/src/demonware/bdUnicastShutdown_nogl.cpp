// flags: /O2 /Ob1 /Gy
// DemonWare bdUnicastConnection::handleShutdownAck: complete the shutdown handshake when one is in
// progress.
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);

class bdChunk;

template <class T>
class bdReference
{
public:
    T *m_ptr;
};

class bdStopwatch
{
public:
    void start();

    char m_data[0x10];
};

struct Stopwatch_560b80
{
    void FUN_565af0();
};

class bdUnicastConnection
{
public:
    virtual void vf0();
    virtual void vf1();
    virtual void vf2();
    virtual void vf3();
    virtual void vf4();
    virtual void vf5();
    virtual void vf6();
    virtual void onShutdownComplete();

    bool sendShutdownComplete();
    bool handleShutdownAck(bdReference<bdChunk> &chunk);
    bool handleCookieAck(bdReference<bdChunk> &chunk, const unsigned int vtag);
    bool handleShutdown(bdReference<bdChunk> &chunk);
    bool sendShutdownAck();
    void FUN_55eee0();
    void FUN_55ee30(const bool success);

    char pad4[0xc0 - 4];
    unsigned int m_state;
    unsigned int m_localTag;
    unsigned int m_peerTag;
    char padCC[0xe8 - 0xcc];
    bdStopwatch m_connectTimer;
    char padF8[0x100 - 0xf8];
    bdStopwatch m_shutdownTimer;
    char pad110[0x118 - 0x110];
    Stopwatch_560b80 m_disconnectTimer;
};

bool bdUnicastConnection::handleShutdownAck(bdReference<bdChunk> &chunk)
{
    bool handled = false;
    switch (m_state)
    {
    case 5:
        bdLogMessage m1;
        FUN_523fb0(m1.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x4ad, "dw/info/"), "bdConnection/connections",
                   "uc::handling shutdown ack (a)");
        sendShutdownComplete();
        onShutdownComplete();
        m_shutdownTimer.start();
        handled = true;
        break;
    case 7:
        bdLogMessage m2;
        FUN_523fb0(m2.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x4b4, "dw/info/"), "bdConnection/connections",
                   "uc::handling shutdown ack (b)");
        sendShutdownComplete();
        onShutdownComplete();
        m_shutdownTimer.start();
        handled = true;
        break;
    default:
        bdLogMessage m3;
        FUN_523fb0(m3.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x4bb, "dw/info/"), "bdConnection/connections",
                   "uc::handling shutdown ack (c) - unexpected (%u).", m_state);
    }
    return handled;
}

bool bdUnicastConnection::handleCookieAck(bdReference<bdChunk> &chunk, const unsigned int vtag)
{
    bool handled = false;
    if (vtag == m_localTag)
    {
        if (m_state == 2)
        {
            bdLogMessage m;
            FUN_523fb0(m.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x463, "dw/info/"), "bdConnection/connections",
                       "uc::handling cookie ack: m_localTag/m_peerTag: %d/%d", m_localTag, m_peerTag);
            m_state = 3;
            FUN_55ee30(true);
            m_connectTimer.start();
            handled = true;
        }
        else
        {
            bdLogMessage m;
            FUN_523fb0(m.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x46e, "dw/warn/"), "bdConnection/connections",
                       "Cookie ack received in invalid state.");
        }
    }
    else
    {
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x473, "dw/warn/"), "bdConnection/connections",
                   "Invalid verification tag on cookie ack. (%u)", vtag);
    }
    return handled;
}

bool bdUnicastConnection::handleShutdown(bdReference<bdChunk> &chunk)
{
    switch (m_state)
    {
    case 3:
        bdLogMessage ma;
        FUN_523fb0(ma.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x48e, "dw/info/"), "bdConnection/connections", "uc::handling shutdown (a)");
        m_state = 6;
        break;
    case 5:
        bdLogMessage mb;
        FUN_523fb0(mb.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x493, "dw/info/"), "bdConnection/connections", "uc::handling shutdown (b)");
        m_state = 6;
        if (!sendShutdownAck())
            return true;
        break;
    default:
        bdLogMessage mc;
        FUN_523fb0(mc.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x498, "dw/warn/"), "bdConnection/connections",
                   "uc::handling shutdown (c) - unexpected (%u)!", m_state);
        return true;
    }
    {
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40(".\\bdUnicastConnection.cpp", __FUNCSIG__, 0x49e, "dw/info/"), "bdConnection/connections",
                   "uc::handling shutdown. Calling disconnect listeners.");
    }
    FUN_55eee0();
    m_disconnectTimer.FUN_565af0();
    return true;
}
