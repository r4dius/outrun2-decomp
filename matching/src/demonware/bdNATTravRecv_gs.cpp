// flags: /O2 /Ob1 /Gy /GS /EHsc
// DemonWare NAT traversal client packet intake: hand valid traversal packets (types 10 to 19) to
// receiveFrom.
#include "matching.h"

struct I_524cf0
{
    unsigned int m_address;

    ~I_524cf0();
};

struct A_524e80
{
    I_524cf0 m_address;
    unsigned short m_port;
};

struct C_56f240
{
    C_56f240();

    bool FUN_56f440(const void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset);
    unsigned char FUN_56f200() const;

    unsigned char m_type;
    char pad1;
    unsigned short m_version;
    unsigned char m_4[10];
    char padE[2];
    unsigned int m_value;
    A_524e80 m_a;
    A_524e80 m_b;
};

class bdNATTravClient
{
public:
    void receiveFrom(A_524e80 &addr, C_56f240 &packet);
    bool FUN_56b140(const int socket, A_524e80 addr, const void *data, const unsigned int size);
};

bool bdNATTravClient::FUN_56b140(const int socket, A_524e80 addr, const void *data, const unsigned int size)
{
    bool handled = false;
    C_56f240 packet;
    unsigned int newOffset;
    if (packet.FUN_56f440(data, size, 0, newOffset) && packet.FUN_56f200() >= 10 && packet.FUN_56f200() <= 0x13)
    {
        receiveFrom(addr, packet);
        handled = true;
    }
    return handled;
}
