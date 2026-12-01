// flags: /O2 /Ob1 /GL /Gy /GS
// DemonWare bdCrypto: 3DES (CBC) encryption and Diffie-Hellman key helpers over LibTomCrypt.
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

// ---------------------------------------------------------------- bdCypher3Des

struct symmetric_CBC
{
    unsigned char m_data[0x1128];
};

int FUN_572800(const char *name);                                                       // find_cipher
int FUN_572740(int cipher, const unsigned char *iv, const unsigned char *key, int keylen, int num_rounds,
               symmetric_CBC *cbc);                                                      // cbc_start
int FUN_572600(const unsigned char *pt, unsigned char *ct, unsigned long len, symmetric_CBC *cbc); // cbc_encrypt
int FUN_572880(const unsigned char *ct, unsigned char *pt, unsigned long len, symmetric_CBC *cbc); // cbc_decrypt

class bdCypher3Des
{
public:
    bool encrypt(const unsigned char *key, const unsigned int keyLength, const unsigned char *iv,
                 const unsigned char *plainText, unsigned char *cypherText, unsigned int &length);
    bool decrypt(const unsigned char *key, const unsigned int keyLength, const unsigned char *iv,
                 const unsigned char *cypherText, unsigned char *plainText, unsigned int &length);
};

bool bdCypher3Des::encrypt(const unsigned char *key, const unsigned int keyLength, const unsigned char *iv,
                           const unsigned char *plainText, unsigned char *cypherText, unsigned int &length)
{
    symmetric_CBC cbc;
    int err = FUN_572740(FUN_572800("3des"), iv, key, keyLength, 0, &cbc);
    if (err)
    {
        BD_LOG("dw/err/", ".\\bdCrypto\\bdCypher3Des.cpp", 0x32, "cypher3DES", "Error starting cipher.");
        BD_LOG1("dw/err/", ".\\bdCrypto\\bdCypher3Des.cpp", 0x33, "cypher3DES", "> %s", error_to_string(err));
        return false;
    }
    err = FUN_572600(plainText, cypherText, length, &cbc);
    if (err)
    {
        BD_LOG("dw/err/", ".\\bdCrypto\\bdCypher3Des.cpp", 0x40, "cypher3DES", "Error encrypting ");
        BD_LOG1("dw/err/", ".\\bdCrypto\\bdCypher3Des.cpp", 0x41, "cypher3DES", "> %s", error_to_string(err));
        return false;
    }
    return true;
}

bool bdCypher3Des::decrypt(const unsigned char *key, const unsigned int keyLength, const unsigned char *iv,
                           const unsigned char *cypherText, unsigned char *plainText, unsigned int &length)
{
    symmetric_CBC cbc;
    if (FUN_572740(FUN_572800("3des"), iv, key, keyLength, 0, &cbc))
    {
        BD_LOG("dw/err/", ".\\bdCrypto\\bdCypher3Des.cpp", 0x5d, "cypher3DES", "Error starting cipher.");
        return false;
    }
    if (FUN_572880(cypherText, plainText, length, &cbc))
    {
        BD_LOG("dw/err/", ".\\bdCrypto\\bdCypher3Des.cpp", 0x6b, "cypher3DES", "Error decrypting.");
        return false;
    }
    return true;
}

bool (bdCypher3Des::*keep_dw_c3_0)(const unsigned char *, const unsigned int, const unsigned char *, const unsigned char *,
                                   unsigned char *, unsigned int &) = &bdCypher3Des::encrypt;
bool (bdCypher3Des::*keep_dw_c3_1)(const unsigned char *, const unsigned int, const unsigned char *, const unsigned char *,
                                   unsigned char *, unsigned int &) = &bdCypher3Des::decrypt;

