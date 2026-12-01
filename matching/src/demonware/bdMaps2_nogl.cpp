// flags: /O2 /Ob1 /Gy
// DemonWare lobby message factory map growth: a larger zeroed bucket table, every node re-put.
#include "matching.h"
#include <string.h>

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

unsigned int FUN_5253d0(const unsigned int n);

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
        };

        unsigned int m_size;
        unsigned int m_capacity;
        float m_loadFactor;
        unsigned int m_threshold;
        Node **m_buckets;

        bool put(const unsigned int &key, bdCreatorBase<bdLobbyMessage> *const &value);
        void FUN_52ed00(const unsigned int capacity);
    };
};

void bdFactory<bdLobbyMessage>::Map::FUN_52ed00(const unsigned int capacity)
{
    Node **oldBuckets = m_buckets;
    const unsigned int oldCapacity = m_capacity;
    const unsigned int newCapacity = FUN_5253d0(capacity);
    if (newCapacity > m_capacity)
    {
        m_capacity = newCapacity;
        m_threshold = (unsigned int)((float)newCapacity * m_loadFactor);
        m_buckets = (Node **)bdMemory::operator new(newCapacity * sizeof(Node *));
        m_size = 0;
        memset(m_buckets, 0, m_capacity * sizeof(Node *));
        for (unsigned int i = 0; i < oldCapacity; ++i)
        {
            Node *node = oldBuckets[i];
            while (node)
            {
                put(node->m_key, node->m_value);
                Node *current = node;
                node = node->m_next;
                delete current;
            }
        }
        bdMemory::operator delete(oldBuckets);
    }
}

// ---------------------------------------------------------------- growth of maps whose nodes have a destructor

#define BD_MAP_RESIZE(fn, put, dtor, keyOffset, nextOffset)                                            \
    struct Value_##fn                                                                                  \
    {                                                                                                  \
        char m_data[keyOffset];                                                                        \
    };                                                                                                 \
    struct Key_##fn                                                                                    \
    {                                                                                                  \
        char m_data[nextOffset - keyOffset];                                                           \
    };                                                                                                 \
    struct Node_##fn                                                                                   \
    {                                                                                                  \
        Value_##fn m_value;                                                                            \
        Key_##fn m_key;                                                                                \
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
        bool put(const Key_##fn &key, const Value_##fn &value);                                        \
        void fn(const unsigned int capacity);                                                          \
    };                                                                                                 \
                                                                                                       \
    void Map_##fn::fn(const unsigned int capacity)                                                     \
    {                                                                                                  \
        Node_##fn **oldMap = m_map;                                                                    \
        const unsigned int oldCapacity = m_capacity;                                                   \
        const unsigned int newCapacity = FUN_5253d0(capacity);                                         \
        if (newCapacity > m_capacity)                                                                  \
        {                                                                                              \
            m_capacity = newCapacity;                                                                  \
            m_threshold = (unsigned int)((float)newCapacity * m_loadFactor);                           \
            m_map = (Node_##fn **)bdMemory::operator new(newCapacity * sizeof(Node_##fn *));           \
            m_size = 0;                                                                                \
            memset(m_map, 0, m_capacity * sizeof(Node_##fn *));                                        \
            for (unsigned int i = 0; i < oldCapacity; ++i)                                             \
            {                                                                                          \
                Node_##fn *node = oldMap[i];                                                           \
                while (node)                                                                           \
                {                                                                                      \
                    put(node->m_key, node->m_value);                                                   \
                    Node_##fn *current = node;                                                         \
                    node = node->m_next;                                                               \
                    current->dtor();                                                                   \
                    bdMemory::operator delete(current);                                                \
                }                                                                                      \
            }                                                                                          \
            bdMemory::operator delete(oldMap);                                                         \
        }                                                                                              \
    }

BD_MAP_RESIZE(FUN_55d0c0, FUN_55d010, FUN_55cab0, 4, 8)
BD_MAP_RESIZE(FUN_567240, FUN_567150, FUN_55cab0, 4, 8)
BD_MAP_RESIZE(FUN_568450, FUN_567ce0, FUN_5358c0, 4, 0xc)
BD_MAP_RESIZE(FUN_532df0, FUN_532d20, FUN_5319d0, 4, 0xc)
BD_MAP_RESIZE(FUN_56e180, FUN_56e080, FUN_567e80, 0x40, 0x44)
