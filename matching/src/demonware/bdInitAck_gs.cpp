// flags: /O2 /Ob1 /Gy /GS
// DemonWare bdDTLSInitAck: HMAC signature over the packet fields (stack buffers, security cookie).
#include "matching.h"

class bdLogMessage
{
public:
    int m_buffer[4];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);
extern bool g_85dea4;

#define BD_ASSERT_MSG(cond, file, line, msg)                                                           \
    do                                                                                                 \
    {                                                                                                  \
        if (!(cond))                                                                                   \
        {                                                                                              \
            bdLogMessage m;                                                                            \
            FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, "dw/err"), "", msg);                      \
        }                                                                                              \
    } while (g_85dea4)

class bdHMacSHA1
{
public:
    virtual ~bdHMacSHA1();
    virtual bool process(const unsigned char *const data, const unsigned int length);
    virtual bool getData(unsigned char *out, unsigned int &length);
};

struct bdAddr_570320
{
    unsigned int m_address;
    unsigned short m_port;

    bool FUN_524f40(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
};

class bdDTLSInitAck
{
public:
    void *m_vtable;
    unsigned char m_type;
    unsigned char m_version;
    unsigned short m_vtag;
    unsigned short m_counter;
    unsigned int m_c;
    unsigned int m_signature;
    unsigned short m_14;
    unsigned short m_16;
    unsigned short m_18;
    unsigned short m_1a;
    unsigned short m_1c;
    bdAddr_570320 m_20;

    void sign(bdHMacSHA1 &hmac);
    bool verify(bdHMacSHA1 &hmac) const;
};

void bdDTLSInitAck::sign(bdHMacSHA1 &hmac)
{
    unsigned int size = 4;
    m_signature = 0;
    hmac.process((const unsigned char *)&m_c, 4);
    hmac.process((const unsigned char *)&m_14, 2);
    hmac.process((const unsigned char *)&m_16, 2);
    hmac.process((const unsigned char *)&m_18, 2);
    hmac.process((const unsigned char *)&m_1a, 2);
    hmac.process((const unsigned char *)&m_1c, 2);
    unsigned char addr[8];
    unsigned int addrSize = 0;
    m_20.FUN_524f40(addr, sizeof(addr), 0, addrSize);
    hmac.process(addr, addrSize);
    hmac.getData((unsigned char *)&m_signature, size);
    BD_ASSERT_MSG(size == 4, ".\\bdDTLS\\bdPacket\\bdDTLSInitAck.cpp", 0x3d,
                  "HMAC signature returned is smaller than the field.");
}

bool bdDTLSInitAck::verify(bdHMacSHA1 &hmac) const
{
    unsigned int size = 4;
    hmac.process((const unsigned char *)&m_c, 4);
    hmac.process((const unsigned char *)&m_14, 2);
    hmac.process((const unsigned char *)&m_16, 2);
    hmac.process((const unsigned char *)&m_18, 2);
    hmac.process((const unsigned char *)&m_1a, 2);
    hmac.process((const unsigned char *)&m_1c, 2);
    unsigned char addr[8];
    unsigned int addrSize = 0;
    m_20.FUN_524f40(addr, sizeof(addr), 0, addrSize);
    hmac.process(addr, addrSize);
    unsigned int signature;
    hmac.getData((unsigned char *)&signature, size);
    BD_ASSERT_MSG(size == 4, ".\\bdDTLS\\bdPacket\\bdDTLSInitAck.cpp", 0x51,
                  "HMAC signature returned is smaller than the field.");
    return m_signature == signature;
}

void (bdDTLSInitAck::*keep_dw_ia0)(bdHMacSHA1 &) = &bdDTLSInitAck::sign;
bool (bdDTLSInitAck::*keep_dw_ia1)(bdHMacSHA1 &) const = &bdDTLSInitAck::verify;
