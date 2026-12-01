// flags: /O2 /Ob1 /Gy
// DemonWare bdDTLSAssociation::handleInit: answer a valid INIT packet with an INIT ACK.
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);

class bdAddr
{
public:
    int m_0;
    int m_4;
};

struct T_60d2ec
{
    T_60d2ec();

    bool FUN_56f990(const void *data, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
    unsigned short FUN_56f920() const;

    char m_data[0x10];
};

struct Stopwatch_56c550
{
    void FUN_565af0();
};

class bdDTLSAssociation
{
public:
    char pad0[0x40];
    Stopwatch_56c550 m_initTimer;
    char pad41[0x5e - 0x41];
    unsigned short m_localTag;

    void sendInitAck(const bdAddr &addr, const T_60d2ec &init);
    int handleInit(const bdAddr &addr, void *data, const int size);
};

int bdDTLSAssociation::handleInit(const bdAddr &addr, void *data, const int size)
{
    T_60d2ec init;
    unsigned int newOffset;
    if (init.FUN_56f990(data, size, 0, newOffset))
    {
        {
            bdLogMessage m;
            FUN_523fb0(m.FUN_523e40(".\\bdDTLS\\bdDTLSAssociation.cpp", __FUNCSIG__, 0x108, "dw/info/"), "bdSocket/dtls",
                       "handling init: m_localTag: %d, init->m_initTag: %d", m_localTag, init.FUN_56f920());
        }
        sendInitAck(addr, init);
        m_initTimer.FUN_565af0();
    }
    else
    {
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40(".\\bdDTLS\\bdDTLSAssociation.cpp", __FUNCSIG__, 0x111, "dw/warn/"), "bdSocket/dtls",
                   "bad init packet.");
    }
    return -2;
}
