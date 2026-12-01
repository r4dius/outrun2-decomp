// flags: /O2 /Ob1 /Gy /GS
// DemonWare bdDTLSAssociation::handleError: an ERROR packet for this association either resets
// it (bad security id) or is ignored.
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

class bdAddr
{
public:
    int m_0;
    int m_4;

    unsigned int FUN_525000(char *buffer, const unsigned int size) const;
};

class bdDTLSError
{
public:
    enum bdDTLSErrorType
    {
        BD_DTLS_ERROR_BAD_SECID = 0
    };
};

struct T_60d2e4
{
    T_60d2e4();
    T_60d2e4(const unsigned short vtag, const int type);

    bool FUN_56f860(const void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset);
    unsigned short FUN_56f5d0() const;
    int FUN_563b10() const;

    bool FUN_56f800(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const;

    int m_data[4];
};

class bdSocket_56b680
{
public:
    virtual void vf0();
    virtual void vf1();
    virtual void vf2();
    virtual void vf3();
    virtual int sendTo(const bdAddr &addr, const void *data, const unsigned int length);
};

class bdDTLSAssociation
{
public:
    int m_0[2];
    bdSocket_56b680 *m_socket;
    char padC[0x38 - 0xc];
    int m_state;
    char pad3c[0x5e - 0x3c];
    unsigned short m_peerTag;
    unsigned short m_localTag;

    void sendError(const bdAddr &addr, const bdDTLSError::bdDTLSErrorType &type);
    int handleError(const bdAddr &addr, void *data, const int size);
};

int bdDTLSAssociation::handleError(const bdAddr &addr, void *data, const int size)
{
    char addrString[0x16];
    T_60d2e4 error;
    unsigned int newOffset;
    if (error.FUN_56f860(data, size, 0, newOffset) && error.FUN_56f5d0() == m_peerTag)
    {
        BD_ASSERT_MSG(addr.FUN_525000(addrString, sizeof(addrString)), ".\\bdDTLS\\bdDTLSAssociation.cpp", 0x27b, "Buffer supplied does not fit an address");
        if (error.FUN_563b10())
        {
            bdLogMessage m;
            FUN_523fb0(m.FUN_523e40(".\\bdDTLS\\bdDTLSAssociation.cpp", __FUNCSIG__, 0x285, "dw/warn/"), "bdSocket/dtls",
                       "Received unrecognized error message from %s. Ignoring.", addrString);
            return -2;
        }
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40(".\\bdDTLS\\bdDTLSAssociation.cpp", __FUNCSIG__, 0x280, "dw/info/"), "bdSocket/dtls",
                       "Received bad_security_id error reset from %s. Closing the association.", addrString);
        m_state = 0;
    }
    return -2;
}
