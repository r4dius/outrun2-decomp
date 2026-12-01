// flags: /O2 /Ob1 /GL /Gy
// DemonWare bdCore bdHashMap (bdContainers/bdHashMap.inl). The library is built without /arch:SSE.
#include "matching.h"
#include <string.h>

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *);

class bdMemory
{
public:
    static void *allocate(unsigned int size);
};

unsigned int FUN_5253d0(unsigned int n);

#define BD_LOG_WARN(file, line, sub, msg)                                                              \
    {                                                                                                  \
        bdLogMessage m;                                                                                \
        FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, "dw/warn/"), sub, msg);                       \
    }

template <class K, class V, class H>
class bdHashMap
{
public:
    struct Node;

    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    Node **m_map;

    void createMap(const unsigned int initialCapacity, const float loadFactor);
};

template <class K, class V, class H>
void bdHashMap<K, V, H>::createMap(const unsigned int initialCapacity, const float loadFactor)
{
    if (loadFactor <= 0.0f || loadFactor > 1.0f)
    {
        BD_LOG_WARN("../bdCore/bdContainers/bdHashMap.inl", 0x1dc, "hashmap", "Illegal loadFactor. Using default value.");
        m_loadFactor = 0.75f;
    }
    m_size = 0;
    unsigned int capacity = FUN_5253d0(initialCapacity);
    m_capacity = capacity;
    m_loadFactor = loadFactor;
    m_threshold = (unsigned int)((float)capacity * loadFactor);
    m_map = (Node **)bdMemory::allocate(capacity * sizeof(Node *));
    memset(m_map, 0, m_capacity * sizeof(Node *));
}

// ---------------------------------------------------------------- the instances

template <class T>
class bdReference;
template <class T>
class bdFastArray;
template <class T>
class bdCreatorBase;
class bdString;
class bdLogChannel;
class bdHashingClass;
class bdLobbyMessage;
class bdSecurityID;
class bdSecurityKey;
class bdStreamId;
class bdInStream;
class bdStreamIdHash;
class bdAddrHandleHashmapWrapper;
class bdConnection;
class bdAddrHandle;
class bdAddr;
class bdDTLSAssociation;
class bdAddrHash;
class bdCommonAddr;
class bdAddressMapImpl
{
public:
    class bdCommonAddrRefWrapper;
};
class bdNATTravClient
{
public:
    class bdNATTravClientData;
};
class bdQoSProbe
{
public:
    struct bdQoSProbeEntryWrapper;
};


typedef bdHashMap<bdString, bdLogChannel *, bdHashingClass> HM0;
typedef bdHashMap<unsigned int, bdCreatorBase<bdLobbyMessage> *, bdHashingClass> HM1;
typedef bdHashMap<bdSecurityID, bdSecurityKey, bdHashingClass> HM2;
typedef bdHashMap<bdStreamId, bdReference<bdInStream>, bdStreamIdHash> HM3;
typedef bdHashMap<bdAddrHandleHashmapWrapper, bdReference<bdConnection>, bdAddrHandleHashmapWrapper> HM4;
typedef bdHashMap<bdAddressMapImpl::bdCommonAddrRefWrapper, bdReference<bdAddrHandle>, bdAddressMapImpl::bdCommonAddrRefWrapper> HM5;
typedef bdHashMap<bdAddr, bdDTLSAssociation *, bdAddrHash> HM6;
typedef bdHashMap<bdReference<bdCommonAddr>, bdReference<bdAddrHandle>, bdHashingClass> HM7;
typedef bdHashMap<unsigned int, bdNATTravClient::bdNATTravClientData, bdHashingClass> HM8;
typedef bdHashMap<bdReference<bdCommonAddr>, bdFastArray<bdQoSProbe::bdQoSProbeEntryWrapper>, bdHashingClass> HM9;
typedef bdHashMap<unsigned int, bdQoSProbe::bdQoSProbeEntryWrapper, bdHashingClass> HM10;

void (HM0::*keep_dw_h0)(const unsigned int, const float) = &HM0::createMap;
void (HM1::*keep_dw_h1)(const unsigned int, const float) = &HM1::createMap;
void (HM2::*keep_dw_h2)(const unsigned int, const float) = &HM2::createMap;
void (HM3::*keep_dw_h3)(const unsigned int, const float) = &HM3::createMap;
void (HM4::*keep_dw_h4)(const unsigned int, const float) = &HM4::createMap;
void (HM5::*keep_dw_h5)(const unsigned int, const float) = &HM5::createMap;
void (HM6::*keep_dw_h6)(const unsigned int, const float) = &HM6::createMap;
void (HM7::*keep_dw_h7)(const unsigned int, const float) = &HM7::createMap;
void (HM8::*keep_dw_h8)(const unsigned int, const float) = &HM8::createMap;
void (HM9::*keep_dw_h9)(const unsigned int, const float) = &HM9::createMap;
void (HM10::*keep_dw_h10)(const unsigned int, const float) = &HM10::createMap;
