// flags: /O2 /Ob1 /Gy /GS
// DemonWare bdIPDiscoveryClient::startDiscovery: send one discovery request packet to the server.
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

struct bdChunkHeader_535e60
{
    unsigned char m_type;
    char pad1;
    unsigned short m_length;

    bdChunkHeader_535e60();
    bool FUN_535e60(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const;
};

struct bdAddr_5356c0
{
    int m_0;
    int m_4;
};

class bdSocket_5356c0
{
public:
    virtual void vf0();
    virtual void vf1();
    virtual void vf2();
    virtual void vf3();
    virtual int sendTo(const bdAddr_5356c0 &addr, const void *data, const unsigned int length);
};

struct bdStopwatch
{
    void FUN_565af0();
    float getElapsedTimeInSeconds();
};

class bdIPDiscoveryClient
{
public:
    int m_0[2];
    bdSocket_5356c0 *m_socket;
    bdAddr_5356c0 m_server;
    char pad14[0x20 - 0x14];
    bdStopwatch m_timer;

    bool startDiscovery();
};

bool bdIPDiscoveryClient::startDiscovery()
{
    m_timer.FUN_565af0();
    bdChunkHeader_535e60 packet;
    unsigned char buffer[0x530];
    unsigned int size;
    BD_ASSERT_MSG(packet.FUN_535e60(buffer, sizeof(buffer), 0, size), ".\\bdNAT\\bdIPDiscoveryClient.cpp", 0x2b,
                  "Failed to serialize packet.");
    return m_socket->sendTo(m_server, buffer, size) == (int)size;
}

// ---------------------------------------------------------------- bdNATTypeDiscoveryClient::startDiscovery

struct C_535ba0
{
    unsigned char m_type;
    char pad1;
    unsigned short m_version;
    int m_test;

    C_535ba0(const int test);
    bool FUN_535bc0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const;
};

class bdSocketObj_534b50
{
public:
    virtual void vf0();
    virtual void vf1();
    virtual void vf2();
    virtual void vf3();
    virtual unsigned int sendTo(const bdAddr_5356c0 &addr, const void *data, const unsigned int length);
};

class bdNATTypeDiscoveryClient
{
public:
    int m_0[2];
    bdSocketObj_534b50 m_socket;
    int m_c;
    bdAddr_5356c0 m_server;
    bdAddr_5356c0 m_server2;
    char pad20[0x28 - 0x20];
    int m_natType;
    bool m_strict;
    int m_state;
    unsigned char m_retries;
    char pad35[3];
    bdStopwatch m_timer;

    bool startDiscovery();
    void sendForTest1();
    void sendForTest2();
    void sendForTest3();
};

bool bdNATTypeDiscoveryClient::startDiscovery()
{
    m_state = 1;
    m_timer.FUN_565af0();
    {
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40(".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", __FUNCSIG__, 0x63, "dw/info/"), "bdSocket/nat",
                   "Running test 1");
    }
    C_535ba0 packet(0);
    unsigned int size = 0;
    unsigned char buffer[0x530];
    BD_ASSERT_MSG(packet.FUN_535bc0(buffer, sizeof(buffer), 0, size), ".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", 0x68,
                  "Failed to serialize a packet.");
    if (m_socket.sendTo(m_server, buffer, size) == size)
        return true;
    return false;
}

void bdNATTypeDiscoveryClient::sendForTest1()
{
    if (m_timer.getElapsedTimeInSeconds() > 0.5f)
    {
        if (m_retries++ < 5)
        {
            m_timer.FUN_565af0();
            {
                bdLogMessage m;
                FUN_523fb0(m.FUN_523e40(".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", __FUNCSIG__, 0xc4, "dw/info/"), "bdSocket/nat", "Running test 1");
            }
            C_535ba0 packet(0);
            unsigned int size = 0;
            unsigned char buffer[0x530];
            BD_ASSERT_MSG(packet.FUN_535bc0(buffer, sizeof(buffer), 0, size), ".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", 0xca, "Failed to serialize a packet.");
            m_socket.sendTo(m_server, buffer, size);
        }
        else
        {
            bdLogMessage m;
            FUN_523fb0(m.FUN_523e40(".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", __FUNCSIG__, 0xcf, "dw/info/"), "bdSocket/nat", "Test 1 failed. Not online.");
            m_state = 4;
        }
    }
}

void bdNATTypeDiscoveryClient::sendForTest2()
{
    if (m_timer.getElapsedTimeInSeconds() > 0.5f)
    {
        if (m_retries++ < 5)
        {
            m_timer.FUN_565af0();
            {
                bdLogMessage m;
                FUN_523fb0(m.FUN_523e40(".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", __FUNCSIG__, 0xdc, "dw/info/"), "bdSocket/nat", "Running test 2");
            }
            C_535ba0 packet(3);
            unsigned int size = 0;
            unsigned char buffer[0x530];
            BD_ASSERT_MSG(packet.FUN_535bc0(buffer, sizeof(buffer), 0, size), ".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", 0xe2, "Failed to serialize a packet.");
            m_socket.sendTo(m_server, buffer, size);
        }
        else
        {
            bdLogMessage m;
            FUN_523fb0(m.FUN_523e40(".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", __FUNCSIG__, 0xe8, "dw/info/"), "bdSocket/nat", "Test 2 failed.");
            m_retries = 0;
            m_state = 3;
        }
    }
}

void bdNATTypeDiscoveryClient::sendForTest3()
{
    if (m_timer.getElapsedTimeInSeconds() > 0.5f)
    {
        if (m_retries++ < 5)
        {
            m_timer.FUN_565af0();
            {
                bdLogMessage m;
                FUN_523fb0(m.FUN_523e40(".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", __FUNCSIG__, 0xf6, "dw/info/"), "bdSocket/nat", "Running test 3");
            }
            C_535ba0 packet(2);
            unsigned int size = 0;
            unsigned char buffer[0x530];
            BD_ASSERT_MSG(packet.FUN_535bc0(buffer, sizeof(buffer), 0, size), ".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", 0xfc, "Failed to serialize a packet.");
            m_socket.sendTo(m_server2, buffer, size);
        }
        else
        {
            bdLogMessage m;
            FUN_523fb0(m.FUN_523e40(".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", __FUNCSIG__, 0x102, "dw/info/"), "bdSocket/nat", "Test 3 failed. Strict NAT.");
            m_strict = true;
            m_natType = 3;
            m_state = 4;
        }
    }
}
