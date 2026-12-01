// flags: /O2 /Ob1 /Gy /GS
// DemonWare platform socket bind: an IPv4 address and port, closing the socket when bind fails.
#include "matching.h"
#include <string.h>

struct in_addr_5345c0
{
    unsigned int s_addr;
};

struct sockaddr_in_5345c0
{
    short sin_family;
    unsigned short sin_port;
    in_addr_5345c0 sin_addr;
    char sin_zero[8];
};

extern "C" __declspec(dllimport) unsigned short __stdcall htons(unsigned short hostshort);
extern "C" __declspec(dllimport) int __stdcall bind(unsigned int s, const sockaddr_in_5345c0 *name, int namelen);
extern "C" __declspec(dllimport) int __stdcall closesocket(unsigned int s);
extern "C" __declspec(dllimport) int __stdcall listen(unsigned int s, int backlog);

struct bdInetAddr_5345c0
{
    in_addr_5345c0 m_addr;
};

int FUN_5345c0(int *handle, const bdInetAddr_5345c0 &addr, const unsigned short port)
{
    if (*handle == -1)
        return -10;
    sockaddr_in_5345c0 sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = 2;
    sa.sin_addr = addr.m_addr;
    sa.sin_port = htons(port);
    if (bind(*handle, &sa, sizeof(sa)) == -1)
    {
        closesocket(*handle);
        return -1;
    }
    return 1;
}

int FUN_5668b0(int *handle, const bdInetAddr_5345c0 &addr, const unsigned short port)
{
    if (*handle == -1)
        return -10;
    sockaddr_in_5345c0 sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = 2;
    sa.sin_addr = addr.m_addr;
    sa.sin_port = htons(port);
    if (bind(*handle, &sa, sizeof(sa)) == -1)
    {
        closesocket(*handle);
        return -1;
    }
    listen(*handle, 0x7fffffff);
    return 1;
}
