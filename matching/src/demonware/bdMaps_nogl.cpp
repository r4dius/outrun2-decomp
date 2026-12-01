// flags: /O2 /Ob1 /Gy
// DemonWare hash maps: the lobby message factory map (get / put) and the security key map lookup.
#include "matching.h"
#include <string.h>

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

template <class T>
inline unsigned int bdHashKeyBytes(const T &key)
{
    const unsigned char *p = (const unsigned char *)&key;
    unsigned int hash = 0;
    for (unsigned int i = 0; i < sizeof(T); ++i)
        hash = hash * 31 + p[i];
    return hash;
}

// ---------------------------------------------------------------- bdFactory<bdLobbyMessage>::Map

class bdLobbyMessage;

template <class T>
class bdCreatorBase;

template <class T>
class bdFactory;

template <>
class bdFactory<bdLobbyMessage>
{
public:
    class Map
    {
    public:
        class Node : public bdMemory
        {
        public:
            bdCreatorBase<bdLobbyMessage> *m_value;
            unsigned int m_key;
            Node *m_next;

            Node(bdCreatorBase<bdLobbyMessage> *const &value, const unsigned int &key, Node *next)
                : m_value(value), m_key(key), m_next(next)
            {
            }
        };

        unsigned int m_size;
        unsigned int m_capacity;
        float m_loadFactor;
        unsigned int m_threshold;
        Node **m_buckets;

        bdCreatorBase<bdLobbyMessage> **get(const unsigned int &key) const;
        bool put(const unsigned int &key, bdCreatorBase<bdLobbyMessage> *const &value);
        void FUN_52ed00(const unsigned int capacity);
    };
};

bdCreatorBase<bdLobbyMessage> **bdFactory<bdLobbyMessage>::Map::get(const unsigned int &key) const
{
    if (m_size)
    {
        Node *node = m_buckets[bdHashKeyBytes(key) & (m_capacity - 1)];
        while (node)
        {
            if (key == node->m_key)
                return &node->m_value;
            node = node->m_next;
        }
    }
    return 0;
}

bool bdFactory<bdLobbyMessage>::Map::put(const unsigned int &key, bdCreatorBase<bdLobbyMessage> *const &value)
{
    const unsigned int hash = bdHashKeyBytes(key);
    unsigned int index = hash & (m_capacity - 1);
    for (Node *node = m_buckets[index]; node; node = node->m_next)
    {
        if (key == node->m_key)
            return false;
    }
    if (m_size + 1 > m_threshold)
    {
        FUN_52ed00(m_capacity * 2);
        index = hash & (m_capacity - 1);
    }
    ++m_size;
    m_buckets[index] = new Node(value, key, m_buckets[index]);
    return true;
}

// ---------------------------------------------------------------- bdSecurityKeyMap::Map::get

class bdSecurityID
{
public:
    unsigned char m_id[8];

    bool operator==(const bdSecurityID &other) const
    {
        return memcmp(m_id, other.m_id, sizeof(m_id)) == 0;
    }
};

class bdSecurityKey
{
public:
    unsigned char m_key[0x10];
};

class bdSecurityKeyMap
{
public:
    class Map
    {
    public:
        class Node
        {
        public:
            bdSecurityKey m_value;
            bdSecurityID m_key;
            Node *m_next;
        };

        unsigned int m_size;
        unsigned int m_capacity;
        float m_loadFactor;
        unsigned int m_threshold;
        Node **m_buckets;

        bdSecurityKey *get(const bdSecurityID &key);
    };
};

bdSecurityKey *bdSecurityKeyMap::Map::get(const bdSecurityID &key)
{
    if (!m_size)
        return 0;
    Node *node = m_buckets[bdHashKeyBytes(key) & (m_capacity - 1)];
    while (node)
    {
        if (key == node->m_key)
            return &node->m_value;
        node = node->m_next;
    }
    return 0;
}

// ---------------------------------------------------------------- hash map clear (plain nodes)

template <int NEXT>
struct bdPlainNode
{
    char m_pair[NEXT];
    bdPlainNode *m_next;

    static void operator delete(void *p)
    {
        bdMemory::operator delete(p);
    }
};

template <int NEXT>
struct bdPlainHashMap
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    bdPlainNode<NEXT> **m_map;

    __forceinline void clear()
    {
        for (unsigned int i = 0; i < m_capacity; ++i)
        {
            bdPlainNode<NEXT> *node = m_map[i];
            while (node)
            {
                bdPlainNode<NEXT> *current = node;
                node = node->m_next;
                delete current;
            }
            m_map[i] = 0;
        }
        m_size = 0;
    }
};

struct Map_52eab0 : bdPlainHashMap<8>
{
    void FUN_52eab0();
};

void Map_52eab0::FUN_52eab0()
{
    clear();
}

struct Map_52fcd0 : bdPlainHashMap<0x18>
{
    void FUN_52fcd0();
};

void Map_52fcd0::FUN_52fcd0()
{
    clear();
}

// ---------------------------------------------------------------- 4-byte key lookup

struct Node_5693a0
{
    char m_value[0x30];
    unsigned int m_key;
    Node_5693a0 *m_next;
};

inline unsigned int hashKey(const unsigned char *key)
{
    unsigned int hash = key[0];
    hash = hash * 31 + key[1];
    hash = hash * 31 + key[2];
    hash = hash * 31 + key[3];
    return hash;
}

struct Map_5693a0
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    Node_5693a0 **m_map;

    Node_5693a0 *FUN_5693a0(const unsigned char *key) const;
};

Node_5693a0 *Map_5693a0::FUN_5693a0(const unsigned char *key) const
{
    if (m_size)
    {
        unsigned int hash = 0;
        for (unsigned int i = 0; i < 4; ++i)
            hash = hash * 31 + key[i];
        const unsigned int index = hash & (m_capacity - 1);
        for (Node_5693a0 *node = m_map[index]; node; node = node->m_next)
        {
            if (*(const unsigned int *)key == node->m_key)
                return node;
        }
    }
    return 0;
}

// ---------------------------------------------------------------- hash map clear (nodes with a destructor)

#define BD_MAP_CLEAR(fn, dtor, nextOffset)                                                             \
    struct Node_##fn                                                                                   \
    {                                                                                                  \
        char m_pair[nextOffset];                                                                       \
        Node_##fn *m_next;                                                                             \
                                                                                                       \
        void dtor();                                                                                   \
    };                                                                                                 \
                                                                                                       \
    struct Map_##fn                                                                                    \
    {                                                                                                  \
        unsigned int m_size;                                                                           \
        unsigned int m_capacity;                                                                       \
        float m_loadFactor;                                                                            \
        unsigned int m_threshold;                                                                      \
        Node_##fn **m_map;                                                                             \
                                                                                                       \
        void fn();                                                                                     \
    };                                                                                                 \
                                                                                                       \
    void Map_##fn::fn()                                                                                \
    {                                                                                                  \
        for (unsigned int i = 0; i < m_capacity; ++i)                                                  \
        {                                                                                              \
            Node_##fn *node = m_map[i];                                                                \
            while (node)                                                                               \
            {                                                                                          \
                Node_##fn *current = node;                                                             \
                node = node->m_next;                                                                   \
                current->dtor();                                                                       \
                bdMemory::operator delete(current);                                                    \
            }                                                                                          \
            m_map[i] = 0;                                                                              \
        }                                                                                              \
        m_size = 0;                                                                                    \
    }

BD_MAP_CLEAR(FUN_531b50, FUN_5319d0, 0xc)
BD_MAP_CLEAR(FUN_567e20, FUN_567980, 0x8)
BD_MAP_CLEAR(FUN_568370, FUN_5358c0, 0xc)
BD_MAP_CLEAR(FUN_568940, FUN_567e80, 0x44)
BD_MAP_CLEAR(FUN_5689d0, FUN_568580, 0x10)
BD_MAP_CLEAR(FUN_569fc0, FUN_569f40, 0x34)
