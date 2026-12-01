// flags: /O2 /Ob1 /GL /Gy
// DemonWare: security key map, stream connection stubs, factory, HMAC and DH key wrappers.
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

#define BD_LOG1(channel, file, line, sub, fmt, a)                                                     \
    {                                                                                                  \
        bdLogMessage m;                                                                                \
        FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, channel), sub, fmt, a);                       \
    }

// ---------------------------------------------------------------- bdSecurityKeyMap

class bdSecurityID;

class bdSecurityKey
{
public:
    unsigned char m_data[16];
};

class bdSecurityKeyMap
{
public:
    class Map
    {
    public:
        bdSecurityKey *get(const bdSecurityID &id);
    };
    Map m_map;

    bool get(const bdSecurityID &id, bdSecurityKey &key);
    bool contains(const bdSecurityID &id);
};

bool bdSecurityKeyMap::get(const bdSecurityID &id, bdSecurityKey &key)
{
    bool ok = false;
    bdSecurityKey *k = m_map.get(id);
    if (k)
    {
        key = *k;
        ok = true;
    }
    else
        BD_LOG("dw/info/", ".\\bdSocket\\bdSecurityKey.cpp", 0x69, "bdCore/bdSocket/bdSecurity", "bdSecurityID not present");
    return ok;
}

bool bdSecurityKeyMap::contains(const bdSecurityID &id)
{
    if (!m_map.get(id))
        BD_LOG("dw/info/", ".\\bdSocket\\bdSecurityKey.cpp", 0x76, "bdCore/bdSocket/bdSecurity", "bdSecurityID not present.");
    return m_map.get(id) != 0;
}

// ---------------------------------------------------------------- bdStreamConnection

class bdStreamConnection
{
public:
    bool receive(unsigned char *data, const unsigned int size);
    unsigned int getDataToSend(unsigned char *const data, const unsigned int size);
};

bool bdStreamConnection::receive(unsigned char *data, const unsigned int size)
{
    BD_ASSERT_MSG(false, ".\\bdStreamConnection.cpp", 0x55, "Should never be called.");
    return false;
}

unsigned int bdStreamConnection::getDataToSend(unsigned char *const data, const unsigned int size)
{
    BD_ASSERT_MSG(false, ".\\bdStreamConnection.cpp", 0x1b7, "Should never be called.");
    return 0;
}

// ---------------------------------------------------------------- bdFactory

template <class T>
class bdCreatorBase
{
public:
    virtual ~bdCreatorBase();
    virtual T *create();
};

class bdLobbyMessage;

template <class T>
class bdFactory
{
public:
    class Map
    {
    public:
        bool put(const unsigned int &id, bdCreatorBase<T> *const &creator);
        bdCreatorBase<T> **get(const unsigned int &id) const;
    };
    int m_pad0;
    Map m_creators;

    void registerClass(const unsigned int id, bdCreatorBase<T> *creator);
    T *create(const unsigned int id) const;
};

template <class T>
void bdFactory<T>::registerClass(const unsigned int id, bdCreatorBase<T> *creator)
{
    if (!m_creators.put(id, creator))
        BD_LOG("dw/warn/", "../bdCore/bdUtilities/bdFactory.inl", 0x43, "factory", "Creator already registered for object type.");
}

template <class T>
T *bdFactory<T>::create(const unsigned int id) const
{
    bdCreatorBase<T> **c = m_creators.get(id);
    if (c)
        return (*c)->create();
    BD_LOG("dw/warn/", "../bdCore/bdUtilities/bdFactory.inl", 0x36, "factory", "No creator registered for object type.");
    return 0;
}

// ---------------------------------------------------------------- bdHMacSHA1 / bdDHKey (LibTomCrypt)

struct hmac_state;
struct dh_key;
int hmac_process(hmac_state *hmac, const unsigned char *in, unsigned long inlen);
int hmac_done(hmac_state *hmac, unsigned char *out, unsigned long *outlen);
int dh_import(const unsigned char *in, unsigned long inlen, dh_key *key);
const char *error_to_string(int err);

class bdHMacSHA1
{
public:
    char pad0[8];
    char m_state[1];

    bool process(const unsigned char *const data, const unsigned int length);
    bool getData(unsigned char *out, unsigned int &length);
};

bool bdHMacSHA1::process(const unsigned char *const data, const unsigned int length)
{
    int err = hmac_process((hmac_state *)m_state, data, length);
    if (err)
    {
        BD_LOG1("dw/err/", ".\\bdCrypto\\bdHMacSHA1.cpp", 0x2b, "hmacsha1", "Error processing hmac: %s", error_to_string(err));
        return false;
    }
    return true;
}

bool bdHMacSHA1::getData(unsigned char *out, unsigned int &length)
{
    unsigned long len = length;
    int err = hmac_done((hmac_state *)m_state, out, &len);
    if (err)
    {
        BD_LOG1("dw/err/", ".\\bdCrypto\\bdHMacSHA1.cpp", 0x37, "hmacsha1", "Error getting hmac done data : %s", error_to_string(err));
        return false;
    }
    length = len;
    return true;
}

class bdDHKey
{
public:
    bool m_valid;
    char pad1[3];
    char m_key[1];

    bool importKey(const unsigned char *const data, unsigned int length);
};

bool bdDHKey::importKey(const unsigned char *const data, unsigned int length)
{
    if (dh_import(data, length, (dh_key *)m_key))
    {
        BD_LOG("dw/warn/", ".\\bdCrypto\\bdDHKey.cpp", 0x4f, "dhkey", "Unable to import public key.");
        return false;
    }
    m_valid = true;
    return true;
}

bool (bdSecurityKeyMap::*keep_dw_k0)(const bdSecurityID &, bdSecurityKey &) = &bdSecurityKeyMap::get;
bool (bdSecurityKeyMap::*keep_dw_k1)(const bdSecurityID &) = &bdSecurityKeyMap::contains;
bool (bdStreamConnection::*keep_dw_sc0)(unsigned char *, const unsigned int) = &bdStreamConnection::receive;
unsigned int (bdStreamConnection::*keep_dw_sc1)(unsigned char *const, const unsigned int) = &bdStreamConnection::getDataToSend;
void (bdFactory<bdLobbyMessage>::*keep_dw_fa0)(const unsigned int, bdCreatorBase<bdLobbyMessage> *) = &bdFactory<bdLobbyMessage>::registerClass;
bdLobbyMessage *(bdFactory<bdLobbyMessage>::*keep_dw_fa1)(const unsigned int) const = &bdFactory<bdLobbyMessage>::create;
bool (bdHMacSHA1::*keep_dw_hm0)(const unsigned char *const, const unsigned int) = &bdHMacSHA1::process;
bool (bdHMacSHA1::*keep_dw_hm1)(unsigned char *, unsigned int &) = &bdHMacSHA1::getData;
bool (bdDHKey::*keep_dw_dh0)(const unsigned char *const, unsigned int) = &bdDHKey::importKey;
