// flags: /O2 /Ob1 /GL /Gy
// DemonWare lobby common: auth plain/cypher text serialisation, remote task headers.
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

// bdBytePacker::appendBuffer
unsigned char FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                const void *data, const unsigned int dataSize);

template <class T>
inline bool appendBasicType(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                            const T value)
{
    return FUN_525ad0(buffer, bufferSize, offset, newOffset, &value, sizeof(T));
}

// ---------------------------------------------------------------- bdAuth plain / cypher texts

class bdAuthCreateAccountPlainText
{
public:
    unsigned __int64 m_userID;

    void serialize(void *data, const unsigned int size) const;
};

class bdAuthCreateAccountCypherText
{
public:
    unsigned int m_magicNumber;
    char m_accountName[64];
    unsigned char m_userKey[24];

    void serialize(void *data, const unsigned int size) const;
};

class bdAuthChangeUserKeyPlainText
{
public:
    unsigned __int64 m_userID;

    void serialize(void *data, const unsigned int size) const;
};

class bdAuthChangeUserKeyCypherText
{
public:
    unsigned int m_magicNumber;
    unsigned char m_userKey[24];

    void serialize(void *data, const unsigned int size) const;
};

class bdAuthDeleteAccountPlainText
{
public:
    unsigned __int64 m_userID;

    void serialize(void *data, const unsigned int size) const;
};

class bdAuthDeleteAccountCypherText
{
public:
    unsigned int m_magicNumber;

    void serialize(void *data, const unsigned int size) const;
};

class bdAuthUserToServicePlainText
{
public:
    unsigned __int64 m_userID;

    void serialize(void *data, const unsigned int size) const;
};

void bdAuthCreateAccountPlainText::serialize(void *data, const unsigned int size) const
{
    unsigned int newOffset = 0;
    memset(data, 0, size);
    bool ok = appendBasicType<unsigned __int64>(data, size, newOffset, newOffset, m_userID);
    BD_ASSERT_MSG(ok, ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0x6b, "Failed to serialize.");
}

void bdAuthCreateAccountCypherText::serialize(void *data, const unsigned int size) const
{
    unsigned int newOffset = 0;
    memset(data, 0, size);
    bool ok = appendBasicType<unsigned int>(data, size, newOffset, newOffset, m_magicNumber) &&
              FUN_525ad0(data, size, newOffset, newOffset, m_accountName, sizeof(m_accountName)) &&
              FUN_525ad0(data, size, newOffset, newOffset, m_userKey, sizeof(m_userKey));
    BD_ASSERT_MSG(ok, ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0x82, "Failed to serialize.");
}

void bdAuthChangeUserKeyPlainText::serialize(void *data, const unsigned int size) const
{
    unsigned int newOffset = 0;
    memset(data, 0, size);
    bool ok = appendBasicType<unsigned __int64>(data, size, newOffset, newOffset, m_userID);
    BD_ASSERT_MSG(ok, ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0x99, "Failed to serialize.");
}

void bdAuthChangeUserKeyCypherText::serialize(void *data, const unsigned int size) const
{
    unsigned int newOffset = 0;
    memset(data, 0, size);
    bool ok = appendBasicType<unsigned int>(data, size, newOffset, newOffset, m_magicNumber) &&
              FUN_525ad0(data, size, newOffset, newOffset, m_userKey, sizeof(m_userKey));
    BD_ASSERT_MSG(ok, ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0xae, "Failed to serialize.");
}

void bdAuthDeleteAccountPlainText::serialize(void *data, const unsigned int size) const
{
    unsigned int newOffset = 0;
    memset(data, 0, size);
    bool ok = appendBasicType<unsigned __int64>(data, size, newOffset, newOffset, m_userID);
    BD_ASSERT_MSG(ok, ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0xee, "Failed to serialize.");
}

void bdAuthDeleteAccountCypherText::serialize(void *data, const unsigned int size) const
{
    unsigned int newOffset = 0;
    memset(data, 0, size);
    bool ok = appendBasicType<unsigned int>(data, size, newOffset, newOffset, m_magicNumber);
    BD_ASSERT_MSG(ok, ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0x101, "Failed to serialize.");
}

void bdAuthUserToServicePlainText::serialize(void *data, const unsigned int size) const
{
    unsigned int newOffset = 0;
    memset(data, 0, size);
    bool ok = appendBasicType<unsigned __int64>(data, size, newOffset, newOffset, m_userID);
    BD_ASSERT_MSG(ok, ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0x13f, "Failed to serialize.");
}

void (bdAuthCreateAccountPlainText::*keep_dw_au0)(void *, const unsigned int) const = &bdAuthCreateAccountPlainText::serialize;
void (bdAuthCreateAccountCypherText::*keep_dw_au1)(void *, const unsigned int) const = &bdAuthCreateAccountCypherText::serialize;
void (bdAuthChangeUserKeyPlainText::*keep_dw_au2)(void *, const unsigned int) const = &bdAuthChangeUserKeyPlainText::serialize;
void (bdAuthChangeUserKeyCypherText::*keep_dw_au3)(void *, const unsigned int) const = &bdAuthChangeUserKeyCypherText::serialize;
void (bdAuthDeleteAccountPlainText::*keep_dw_au4)(void *, const unsigned int) const = &bdAuthDeleteAccountPlainText::serialize;
void (bdAuthDeleteAccountCypherText::*keep_dw_au5)(void *, const unsigned int) const = &bdAuthDeleteAccountCypherText::serialize;
void (bdAuthUserToServicePlainText::*keep_dw_au6)(void *, const unsigned int) const = &bdAuthUserToServicePlainText::serialize;

// ---------------------------------------------------------------- bdRemoteTaskManager::writeTaskHeader

enum bdBitBufferDataType
{
    BD_BB_NO_TYPE,
    BD_BB_BOOL_TYPE,
    BD_BB_SIGNED_CHAR8_TYPE,
    BD_BB_UNSIGNED_CHAR8_TYPE
};

class bdBitBuffer
{
public:
    void FUN_523cd0(const bdBitBufferDataType type);
    void FUN_5236e0(const void *bits, const unsigned int numBits);

    void writeUByte8(const unsigned char b)
    {
        FUN_523cd0(BD_BB_UNSIGNED_CHAR8_TYPE);
        FUN_5236e0(&b, 8);
    }
};

class bdRemoteTaskManager
{
public:
    static void __cdecl writeTaskHeader(bdBitBuffer &buffer, const unsigned int serviceID, const unsigned char taskID);
};

void __cdecl bdRemoteTaskManager::writeTaskHeader(bdBitBuffer &buffer, const unsigned int serviceID, const unsigned char taskID)
{
    BD_ASSERT_MSG(serviceID == static_cast<unsigned char>(serviceID), ".\\bdRemoteTaskManager\\bdRemoteTaskManager.cpp", 0xcf,
                  "bdRemoteTaskManager::writeTaskHeader, index is too big.");
    buffer.writeUByte8(static_cast<unsigned char>(serviceID));
    buffer.writeUByte8(taskID);
}

void *keep_dw_rt0 = (void *)&bdRemoteTaskManager::writeTaskHeader;
