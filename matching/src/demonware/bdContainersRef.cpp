// flags: /O2 /Ob1 /GL /Gy
// DemonWare bdCore containers holding counted references (bdReference copy adds a reference).
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *);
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

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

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

    bdReference(const bdReference &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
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

class bdDataChunk : public bdReferencable
{
};

class bdChunk : public bdReferencable
{
};

template <class T>
class bdLinkedList
{
public:
    struct Node : bdMemory
    {
        T m_data;
        Node *m_next;
        Node *m_prev;

        Node(const T &data) : m_data(data) {}
    };
    Node *m_head;
    Node *m_tail;
    unsigned int m_size;

    void insertAfter(void *const pos, const T &data);
    void removeAt(void *&pos);
};

template <class T>
void bdLinkedList<T>::insertAfter(void *const pos, const T &data)
{
    Node *node = new Node(data);
    Node *at = (Node *)pos;
    if (at)
    {
        node->m_next = at->m_next;
        node->m_prev = at;
        if (at->m_next)
        {
            at->m_next->m_prev = node;
            at->m_next = node;
        }
        else
        {
            BD_ASSERT_MSG(at == m_tail, "../bdCore/bdContainers/bdLinkedList.inl", 0x16b, "bdLinkedList::insertAfter, node has no next entry, but is not the tail.");
            m_tail = node;
            at->m_next = node;
        }
    }
    else
    {
        node->m_next = 0;
        node->m_prev = m_tail;
        if (m_tail)
        {
            m_tail->m_next = node;
            m_tail = node;
        }
        else
        {
            m_head = node;
            m_tail = node;
        }
    }
    m_size++;
}

template <class T>
class bdQueue
{
public:
    bdLinkedList<T> m_list;

    void dequeue();
};

template <class T>
void bdQueue<T>::dequeue()
{
    BD_ASSERT_MSG(m_list.m_size > 0, "../bdCore/bdContainers/bdQueue.inl", 0x14, "bdQueue::dequeue, queue empty, can't dequeue.");
    void *pos = m_list.m_head;
    m_list.removeAt(pos);
}

void (bdLinkedList<bdReference<bdConnection> >::*keep_dw_ri0)(void *const, const bdReference<bdConnection> &) =
    &bdLinkedList<bdReference<bdConnection> >::insertAfter;
void (bdLinkedList<bdReference<bdDataChunk> >::*keep_dw_ri1)(void *const, const bdReference<bdDataChunk> &) =
    &bdLinkedList<bdReference<bdDataChunk> >::insertAfter;
void (bdLinkedList<bdReference<bdChunk> >::*keep_dw_ri2)(void *const, const bdReference<bdChunk> &) =
    &bdLinkedList<bdReference<bdChunk> >::insertAfter;
void (bdQueue<bdReference<bdConnection> >::*keep_dw_rq0)() = &bdQueue<bdReference<bdConnection> >::dequeue;
void (bdQueue<bdReference<bdDataChunk> >::*keep_dw_rq1)() = &bdQueue<bdReference<bdDataChunk> >::dequeue;

// ---------------------------------------------------------------- bdFastArray of tree nodes

template <class T>
class bdLessThan
{
};

template <class K, class C>
class bdRedBlackTree
{
public:
    class Node
    {
    public:
        K m_key;
    };
};

template <class T>
class bdFastArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    T &operator[](const unsigned int i);
};

template <class T>
T &bdFastArray<T>::operator[](const unsigned int i)
{
    BD_ASSERT_MSG(i < m_size, "../bdCore/bdContainers/bdFastArray.inl", 0x50, "bdFastArray<T>::operator[], rangecheck failed");
    return m_data[i];
}

typedef bdRedBlackTree<bdReference<bdConnection>, bdLessThan<bdReference<bdConnection> > >::Node *bdConnectionTreeNodePtr;
bdConnectionTreeNodePtr &(bdFastArray<bdConnectionTreeNodePtr>::*keep_dw_rf0)(const unsigned int) =
    &bdFastArray<bdConnectionTreeNodePtr>::operator[];
