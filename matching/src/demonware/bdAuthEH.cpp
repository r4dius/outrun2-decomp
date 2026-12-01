// flags: /O2 /Ob1 /GL /Gy /GS /EHsc
// DemonWare bdAuthUtility: user / license ids and keys from a Tiger hash of a name.
#include "matching.h"
#include <string.h>

class bdLogMessage
{
public:
    int m_buffer[4];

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

// bdBytePacker::removeBuffer
bool FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                void *data, const unsigned int dataSize);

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

extern const char g_5ebc70[24];

class bdAuthUtility
{
public:
    static unsigned __int64 __cdecl getLicenseID(const char *licenseCode);
    static void __cdecl getLicenseKey(const char *licenseCode, char key[]);
    static void __cdecl getUserKey(const char *password, char key[]);
    static unsigned __int64 __cdecl getUserID(const char *userName);
};

unsigned __int64 __cdecl bdAuthUtility::getLicenseID(const char *licenseCode)
{
    if (!licenseCode)
        return 0;
    bdHashTiger192 tiger;
    unsigned char hash[24];
    unsigned int hashSize = sizeof(hash);
    const unsigned int length = strlen(licenseCode);
    BD_ASSERT_MSG(tiger.hash((const unsigned char *)licenseCode, length, hash, hashSize),
                  ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0x26, "Hash function failed.");
    unsigned __int64 id;
    unsigned int newOffset = 0;
    FUN_525b30(hash, hashSize, 0, newOffset, &id, sizeof(id));
    return id;
}

void __cdecl bdAuthUtility::getLicenseKey(const char *licenseCode, char key[])
{
    if (!licenseCode)
    {
        memcpy(key, g_5ebc70, 24);
        return;
    }
    bdHashTiger192 tiger;
    unsigned char hash[24];
    unsigned int hashSize = sizeof(hash);
    const unsigned int length = strlen(licenseCode);
    BD_ASSERT_MSG(tiger.hash((const unsigned char *)licenseCode, length, hash, hashSize),
                  ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0x3f, "Hash function failed.");
    memcpy(key, hash, 24);
}

void __cdecl bdAuthUtility::getUserKey(const char *password, char key[])
{
    bdHashTiger192 tiger;
    unsigned char hash[24];
    unsigned int hashSize = sizeof(hash);
    const unsigned int length = strlen(password);
    BD_ASSERT_MSG(tiger.hash((const unsigned char *)password, length, hash, hashSize),
                  ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0x4e, "Hash function failed.");
    memcpy(key, hash, 24);
}

unsigned __int64 __cdecl bdAuthUtility::getUserID(const char *userName)
{
    bdHashTiger192 tiger;
    unsigned char hash[24];
    unsigned int hashSize = sizeof(hash);
    const unsigned int length = strlen(userName);
    BD_ASSERT_MSG(tiger.hash((const unsigned char *)userName, length, hash, hashSize),
                  ".\\bdLobbyCommon\\bdAuthCommon.cpp", 0x5c, "Hash function failed.");
    unsigned __int64 id;
    unsigned int newOffset = 0;
    FUN_525b30(hash, hashSize, 0, newOffset, &id, sizeof(id));
    return id;
}

void *keep_dw_aut0 = (void *)&bdAuthUtility::getLicenseID;
void *keep_dw_aut1 = (void *)&bdAuthUtility::getLicenseKey;
void *keep_dw_aut2 = (void *)&bdAuthUtility::getUserKey;
void *keep_dw_aut3 = (void *)&bdAuthUtility::getUserID;
