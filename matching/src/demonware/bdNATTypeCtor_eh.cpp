// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare bdNATTypeDiscoveryClient constructor: create the discovery socket and bind it to a
// random port above 1024.
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);

struct I_524cf0
{
    unsigned int m_address;

    ~I_524cf0();
};

struct A_524e80
{
    I_524cf0 m_address;
    unsigned short m_port;

    A_524e80();
    A_524e80(const A_524e80 &other);
};

class bdAddr : public A_524e80
{
};

struct C_5653f0
{
    C_5653f0();
    virtual ~C_5653f0();
    virtual bool create(const bool blocking);
    virtual void vf2();
    virtual int bind(const unsigned short port);

    int m_handle;
};

struct Z_565b80
{
    __int64 m_start;
    __int64 m_elapsed;

    Z_565b80();
};

struct Random_5355d0
{
    static Random_5355d0 *FUN_5242d0();
    unsigned short FUN_525a30();
};

inline unsigned short randomPort5355d0()
{
    unsigned short port = Random_5355d0::FUN_5242d0()->FUN_525a30();
    if (port <= 0x400)
        port += 0x401;
    return port;
}

class bdNATTypeDiscoveryClient
{
public:
    bdNATTypeDiscoveryClient(const bdAddr &server);
    virtual ~bdNATTypeDiscoveryClient();

    C_5653f0 m_socket;
    A_524e80 m_server;
    A_524e80 m_mappedAddr1;
    A_524e80 m_mappedAddr2;
    int m_28;
    bool m_2c;
    int m_state;
    bool m_34;
    Z_565b80 m_timer;
};

bdNATTypeDiscoveryClient::bdNATTypeDiscoveryClient(const bdAddr &server)
    : m_server(server), m_2c(false), m_state(0), m_34(false)
{
    const bool created = m_socket.create(true);
    unsigned short port;
    do
    {
        port = randomPort5355d0();
    } while (created && !m_socket.bind(port));
    if (!created)
    {
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40(".\\bdNAT\\bdNATTypeDiscoveryClient.cpp", __FUNCSIG__, 0x56, "dw/warn/"), "bdSocket/nat",
                   "Failed to create socket");
    }
}
