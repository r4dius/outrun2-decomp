// flags: /O2 /Ob1 /GL /Gy
// DemonWare bdCrypto: Diffie-Hellman key helpers over LibTomCrypt.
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

#define BD_LOG1(channel, file, line, sub, fmt, a)                                                     \
    {                                                                                                  \
        bdLogMessage m;                                                                                \
        FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, channel), sub, fmt, a);                       \
    }

const char *error_to_string(int err);

// ---------------------------------------------------------------- bdDHKey

struct dh_key
{
    int m_data[4];
};

int FUN_5713c0(dh_key *privateKey, dh_key *publicKey, unsigned char *out, unsigned long *outlen); // dh_shared_secret
int FUN_5710a0(unsigned char *out, unsigned long *outlen, int type, dh_key *key);                  // dh_export

class bdDHKey
{
public:
    bool m_valid;
    dh_key m_key;

    bool generateSecret(bdDHKey &otherKey, unsigned char secret[]);
    bool exportKey(unsigned char *buffer, unsigned int &length);
};

bool bdDHKey::generateSecret(bdDHKey &otherKey, unsigned char secret[])
{
    unsigned long length = 0x82;
    int err = FUN_5713c0(&m_key, &otherKey.m_key, secret, &length);
    if (err)
    {
        BD_LOG1("dw/warn/", ".\\bdCrypto\\bdDHKey.cpp", 0x5f, "dhkey", "Unable to generate secret key. Error: %s",
                error_to_string(err));
        return false;
    }
    if (length < 0x82)
        memset(secret + length, 0, 0x82 - length);
    BD_ASSERT_MSG(length <= 0x82, ".\\bdCrypto\\bdDHKey.cpp", 0x6b, "bdDHKey::generateSecret, shared secret wrong size.");
    return true;
}

bool bdDHKey::exportKey(unsigned char *buffer, unsigned int &length)
{
    unsigned long len = length;
    if (FUN_5710a0(buffer, &len, 1, &m_key))
    {
        BD_ASSERT_MSG(false, ".\\bdCrypto\\bdDHKey.cpp", 0x77, "bdDHKey::export, unable to export public key.");
        return false;
    }
    length = len;
    if (length < 0x8c)
        memset(buffer + length, 0, 0x8c - length);
    BD_ASSERT_MSG(length <= 0x8c, ".\\bdCrypto\\bdDHKey.cpp", 0x83, "bdDHKey::exportKey, wrong length!");
    length = 0x8c;
    return true;
}

bool (bdDHKey::*keep_dw_dk0)(bdDHKey &, unsigned char[]) = &bdDHKey::generateSecret;
bool (bdDHKey::*keep_dw_dk1)(unsigned char *, unsigned int &) = &bdDHKey::exportKey;
