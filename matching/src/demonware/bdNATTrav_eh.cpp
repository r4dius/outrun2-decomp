// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare NAT traversal client construction: server list, data map, keep-alive timer, a first
// keep-alive and a random session id.
#include "matching.h"

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

class bdAddr
{
public:
    unsigned int m_address;
    unsigned short m_port;
};

template <class T>
class bdArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    bdArray(const bdArray &a);
    ~bdArray();

    void FUN_433a40(T *dst, const T *src, const unsigned int n);
};

template <class T>
inline T *bdAllocate56a0c0(const unsigned int n)
{
    return (T *)bdMemory::operator new(n * sizeof(T));
}

template <class T>
inline bdArray<T>::bdArray(const bdArray &a) : m_capacity(a.m_capacity), m_size(a.m_size)
{
    T *data = (T *)bdMemory::operator new(a.m_capacity * sizeof(T));
    FUN_433a40(data, a.m_data, a.m_size);
    m_data = data;
}

struct Listener_56a0c0
{
    int m_value;

    Listener_56a0c0(const int value) : m_value(value)
    {
    }
};

class bdHashingClass;

template <class K, class V, class H>
class bdHashMap
{
public:
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    void *m_map;
    unsigned int m_14;

    bdHashMap(const unsigned int capacity = 4, const float loadFactor = 0.75f)
    {
        createMap(capacity, loadFactor);
    }
    ~bdHashMap();
    void createMap(const unsigned int capacity, const float loadFactor);
};

struct C_56eda0
{
    C_56eda0();
    virtual ~C_56eda0();
};

struct Z_565b80
{
    __int64 m_start;
    __int64 m_elapsed;

    Z_565b80();
};

struct Random_5242d0
{
    static Random_5242d0 *FUN_5242d0();
    void FUN_525a10(void *buffer, const unsigned int size);
};

class bdNATTravClient : public C_56eda0
{
public:
    class bdNATTravClientData;

    bdNATTravClient(const bdArray<bdAddr> &servers, const int socket, const int listener);
    virtual ~bdNATTravClient();

    bool sendKeepAlive();

    Listener_56a0c0 m_listener;
    bdArray<bdAddr> m_servers;
    int m_socket;
    bdHashMap<unsigned int, bdNATTravClientData, bdHashingClass> m_clients;
    Z_565b80 m_keepAlive;
    unsigned char m_id[0x82];
};

bdNATTravClient::bdNATTravClient(const bdArray<bdAddr> &servers, const int socket, const int listener)
    : m_listener(listener), m_servers(servers), m_socket(socket)
{
    sendKeepAlive();
    Random_5242d0::FUN_5242d0()->FUN_525a10(m_id, sizeof(m_id));
}
