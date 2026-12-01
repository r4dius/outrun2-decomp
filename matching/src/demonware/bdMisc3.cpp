// flags: /O2 /Ob1 /GL /Gy
// DemonWare: unicast connect, sockets, NAT traversal HMAC, DTLS association state, Tiger hash.
#include "matching.h"
#include <string.h>

class bdLogMessage
{
public:
    char m_buffer[16];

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

#define BD_LOG(channel, file, line, sub, msg)                                                         \
    {                                                                                                  \
        bdLogMessage m;                                                                                \
        FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, channel), sub, msg);                          \
    }

// ---------------------------------------------------------------- bdUnicastConnection::connect

void FUN_55a960();

class bdStopwatch
{
public:
    void start();
};

template <class T>
class bdReference
{
public:
    T *m_ptr;
};

class bdChunk;

class bdConnection
{
public:
    enum Status
    {
        BD_NOT_CONNECTED,
        BD_CONNECTING,
        BD_CONNECTED,
        BD_DISCONNECTING,
        BD_DISCONNECTED
    };
};

class bdUnicastConnection
{
public:
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void close();

    char pad4[0xc0 - 4];
    int m_state;
    char padc4[0x100 - 0xc4];
    bdStopwatch m_closeTimer;

    bool sendInit();
    bool connect();
    bdConnection::Status getStatus() const;
    bool handleShutdownComplete(bdReference<bdChunk> &chunk);
};

bdConnection::Status bdUnicastConnection::getStatus() const
{
    bdConnection::Status status = bdConnection::BD_DISCONNECTED;
    switch (m_state)
    {
    case 0:
        status = bdConnection::BD_DISCONNECTED;
        break;
    case 1:
    case 2:
        status = bdConnection::BD_CONNECTING;
        break;
    case 3:
        status = bdConnection::BD_CONNECTED;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        status = bdConnection::BD_DISCONNECTING;
        break;
    default:
        BD_LOG("dw/warn/", ".\\bdUnicastConnection.cpp", 0x115, "bdConnection/connections", "Unknown state");
    }
    return status;
}

bool bdUnicastConnection::handleShutdownComplete(bdReference<bdChunk> &chunk)
{
    bool ok = false;
    if (m_state != 7)
        BD_LOG("dw/warn/", ".\\bdUnicastConnection.cpp", 0x4cf, "bdConnection/connections", "uc::handling shutdown complete (b) - unexpected!")
    else
    {
        BD_LOG("dw/info/", ".\\bdUnicastConnection.cpp", 0x4c9, "bdConnection/connections", "uc::handling shutdown complete (a)");
        m_closeTimer.start();
        close();
        ok = true;
    }
    return ok;
}

bool bdUnicastConnection::connect()
{
    bool ok = false;
    if (m_state == 0)
    {
        FUN_55a960();
        if (sendInit())
        {
            m_state = 1;
            return true;
        }
    }
    BD_LOG("dw/warn/", ".\\bdUnicastConnection.cpp", 0xb2, "bdConnection/connections", "failed to connect!");
    return ok;
}

// ---------------------------------------------------------------- bdSocket

class bdPlatformSocket
{
public:
    static int create(bool blocking);
};

class bdSocket
{
public:
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual bool setNonBlocking(bool block);

    int m_handle;

    bool create(const bool blocking);
};

bool bdSocket::create(const bool blocking)
{
    BD_ASSERT_MSG(m_handle == -1, ".\\bdSocket\\bdSocket.cpp", 0x1e, "bdSocket::create(), already created.");
    m_handle = bdPlatformSocket::create(blocking);
    if (m_handle != -1 && setNonBlocking(false))
        return true;
    return false;
}

// ---------------------------------------------------------------- bdNATTraversalPacket::setHMAC

class bdNATTraversalPacket
{
public:
    char pad0[4];
    unsigned char m_hmac[10];

    void setHMAC(const unsigned char *hmac, const unsigned int length);
};

void bdNATTraversalPacket::setHMAC(const unsigned char *hmac, const unsigned int length)
{
    BD_ASSERT_MSG(length == 10, ".\\bdNAT\\bdPacket\\bdNATTraversalPacket.cpp", 0x87, "Trying to set HMAC of invalid length.");
    memcpy(m_hmac, hmac, 10);
}

// ---------------------------------------------------------------- bdDTLSAssociation

enum bdSocketStatus
{
    BD_SOCKET_IDLE,
    BD_SOCKET_PENDING,
    BD_SOCKET_CONNECTED,
    BD_SOCKET_LOST
};

class bdAddr;

class bdDTLSAssociation
{
public:
    char pad0[0x38];
    int m_state;

    bdSocketStatus getStatus();
    int sendData(const bdAddr &addr, const void *data, const unsigned int length);
    int sendTo(const bdAddr &addr, const void *data, const unsigned int length);
};

bdSocketStatus bdDTLSAssociation::getStatus()
{
    bdSocketStatus status = BD_SOCKET_LOST;
    switch (m_state)
    {
    case 0:
        status = BD_SOCKET_LOST;
        break;
    case 1:
    case 2:
        status = BD_SOCKET_PENDING;
        break;
    case 3:
        status = BD_SOCKET_CONNECTED;
        break;
    default:
        BD_LOG("dw/err/", ".\\bdDTLS\\bdDTLSAssociation.cpp", 0x69, "bdSocket/dtls", "Bad state!");
    }
    return status;
}

int bdDTLSAssociation::sendTo(const bdAddr &addr, const void *data, const unsigned int length)
{
    int sent = -1;
    switch (m_state)
    {
    case 0:
    case 1:
    case 2:
        BD_LOG("dw/warn/", ".\\bdDTLS\\bdDTLSAssociation.cpp", 0x7c, "bdSocket/dtls", "not connected. Cannot send.");
        break;
    case 3:
        sent = sendData(addr, data, length);
        break;
    }
    return sent;
}

// ---------------------------------------------------------------- bdHashTiger192::hash

int find_hash(const char *name);
int hash_memory(int hash, const unsigned char *in, unsigned long inlen, unsigned char *out, unsigned long *outlen);

class bdHashTiger192
{
public:
    bool hash(const unsigned char *data, const unsigned int length, unsigned char *result, unsigned int &resultSize);
};

bool bdHashTiger192::hash(const unsigned char *data, const unsigned int length, unsigned char *result, unsigned int &resultSize)
{
    unsigned long size = resultSize;
    if (hash_memory(find_hash("tiger"), data, length, result, &size))
    {
        BD_LOG("dw/err/", ".\\bdCrypto\\bdHashTiger192.cpp", 0x21, "hashtiger192", "Unable to create hash.");
        return false;
    }
    resultSize = size;
    return true;
}

bool (bdUnicastConnection::*keep_dw_uc0)() = &bdUnicastConnection::connect;
bool (bdSocket::*keep_dw_so0)(const bool) = &bdSocket::create;
void (bdNATTraversalPacket::*keep_dw_nt0)(const unsigned char *, const unsigned int) = &bdNATTraversalPacket::setHMAC;
bdSocketStatus (bdDTLSAssociation::*keep_dw_dt0)() = &bdDTLSAssociation::getStatus;
int (bdDTLSAssociation::*keep_dw_dt1)(const bdAddr &, const void *, const unsigned int) = &bdDTLSAssociation::sendTo;
bool (bdHashTiger192::*keep_dw_ti0)(const unsigned char *, const unsigned int, unsigned char *, unsigned int &) = &bdHashTiger192::hash;
bdConnection::Status (bdUnicastConnection::*keep_dw_uc1)() const = &bdUnicastConnection::getStatus;
bool (bdUnicastConnection::*keep_dw_uc2)(bdReference<bdChunk> &) = &bdUnicastConnection::handleShutdownComplete;
