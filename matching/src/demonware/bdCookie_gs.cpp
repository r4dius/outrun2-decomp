// flags: /O2 /Ob1 /Gy /GS /EHsc
// DemonWare DTLS cookie: the connection fields followed by their HMAC-SHA1 under the secret key.
#include "matching.h"

class bdHMacSHA1
{
public:
    bdHMacSHA1(const unsigned char *const key, const unsigned int keyLength);
    virtual ~bdHMacSHA1();

    bool process(const unsigned char *const data, const unsigned int length);
    bool getData(unsigned char *data, unsigned int &size);

    unsigned char m_state[0x234];
};

extern unsigned char g_85eb80[];

struct bdCookieFields_563b70
{
    unsigned char m_mac[0x14];
    unsigned int m_14;
    unsigned int m_18;
    unsigned int m_1c;
    unsigned int m_20;
    unsigned int m_24;
};

struct C_563b70
{
    int m_0[2];
    unsigned int m_8;
    unsigned int m_c;
    unsigned int m_10;
    unsigned int m_14;

    unsigned int FUN_563b70(bdCookieFields_563b70 *cookie, const unsigned int cookieSize);
};

unsigned int C_563b70::FUN_563b70(bdCookieFields_563b70 *cookie, const unsigned int cookieSize)
{
    cookie->m_14 = 0;
    cookie->m_18 = m_8;
    cookie->m_1c = m_c;
    cookie->m_20 = m_14;
    cookie->m_24 = m_10;
    bdHMacSHA1 hmac(g_85eb80, 0x14);
    hmac.process((const unsigned char *)&cookie->m_14, 0x14);
    unsigned int size = 0x14;
    hmac.getData(cookie->m_mac, size);
    return 0x28;
}
