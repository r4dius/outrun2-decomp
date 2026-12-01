// flags: /O2 /Ob1 /GL /Gy /EHsc
// DemonWare methods with unwind code: by-value bdReference parameters, constructors.
#include "matching.h"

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

class bdReferencable
{
public:
    virtual ~bdReferencable();
    int m_refCount;
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    ~bdReference()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

class bdConnection : public bdReferencable
{
};

// ---------------------------------------------------------------- bdLobbyServiceImpl::onDisconnect

class bdLobbyServiceImpl
{
public:
    void onDisconnect(bdReference<bdConnection> connection);
};

void bdLobbyServiceImpl::onDisconnect(bdReference<bdConnection> connection)
{
    BD_LOG("dw/info/", ".\\bdLobbyService.cpp", 0x171, "lobbyservice", "Disconnected from MatchMaking Service.");
}

// ---------------------------------------------------------------- bdHashTiger192::bdHashTiger192

struct ltc_hash_descriptor;
int register_hash(const ltc_hash_descriptor *hash);
extern const ltc_hash_descriptor g_5ed498;

class bdHash
{
public:
    virtual ~bdHash() {}
};

class bdHashTiger192 : public bdHash
{
public:
    bdHashTiger192();
    virtual ~bdHashTiger192();
    bool hash(const unsigned char *data, const unsigned int length, unsigned char *result, unsigned int &resultSize);
};

bdHashTiger192::bdHashTiger192()
{
    if (register_hash(&g_5ed498) == -1)
        BD_LOG("dw/err/", ".\\bdCrypto\\bdHashTiger192.cpp", 0x13, "hashtiger192", "Unable to register hash.");
}

void (bdLobbyServiceImpl::*keep_dw_ls0)(bdReference<bdConnection>) = &bdLobbyServiceImpl::onDisconnect;

void *matching_new_525c30()
{
    return new bdHashTiger192;
}

class bdCryptoUtils
{
public:
    static void __cdecl calculateInitialVector(const unsigned int seed, unsigned char *iv);
};

void __cdecl bdCryptoUtils::calculateInitialVector(const unsigned int seed, unsigned char *iv)
{
    bdHashTiger192 tiger;
    unsigned int size = 0x18;
    BD_ASSERT_MSG(tiger.hash((const unsigned char *)&seed, 4, iv, size), ".\\bdCrypto\\bdCryptoUtils.cpp", 0x1a, "Hash function failed.");
}

void *keep_dw_cu0 = (void *)&bdCryptoUtils::calculateInitialVector;
