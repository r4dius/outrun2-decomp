// flags: /O2 /Ob1 /GL /Gy /EHsc
// DemonWare bdCrypto constructors (LibTomCrypt registration inside an unwind frame).
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);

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
struct ltc_hash_descriptor;
struct ltc_cipher_descriptor;
int register_hash(const ltc_hash_descriptor *hash);
int find_hash(const char *name);
int FUN_5729f0(const ltc_cipher_descriptor *cipher); // register_cipher
extern const ltc_cipher_descriptor g_60d780;          // des3_desc
extern const ltc_hash_descriptor g_616348;            // sha1_desc

// ---------------------------------------------------------------- bdCypher3Des::bdCypher3Des

class bdCypher
{
public:
    virtual ~bdCypher() {}
};

class bdCypher3Des : public bdCypher
{
public:
    bdCypher3Des();
    virtual ~bdCypher3Des();
};

bdCypher3Des::bdCypher3Des()
{
    if (FUN_5729f0(&g_60d780) == -1)
        BD_LOG("dw/err/", ".\\bdCrypto\\bdCypher3Des.cpp", 0x16, "cypher3DES", "Error registering cipher.");
}

// ---------------------------------------------------------------- bdHMacSHA1::bdHMacSHA1

struct hmac_state
{
    int m_data[4];
};

int FUN_573ca0(hmac_state *hmac, int hash, const unsigned char *key, unsigned long keylen); // hmac_init

class bdHMac
{
public:
    virtual ~bdHMac() {}
};

class bdHMacSHA1 : public bdHMac
{
public:
    bdHMacSHA1(const unsigned char *const key, const unsigned int keyLength);
    virtual ~bdHMacSHA1();

    int m_pad4;
    hmac_state m_state;
};

bdHMacSHA1::bdHMacSHA1(const unsigned char *const key, const unsigned int keyLength)
{
    if (register_hash(&g_616348) == -1)
        BD_LOG("dw/err/", ".\\bdCrypto\\bdHMacSHA1.cpp", 0x15, "hmacsha1", "Error registering SHA1");
    int err = FUN_573ca0(&m_state, find_hash("sha1"), key, keyLength);
    if (err)
        BD_LOG1("dw/err/", ".\\bdCrypto\\bdHMacSHA1.cpp", 0x1d, "hmacsha1", "Error setting up hmac: %s", error_to_string(err));
}
