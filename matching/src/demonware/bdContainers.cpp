// DemonWare bdCore containers (bdContainers/*.inl): the out-of-line instances the library uses.
#include "matching.h"
#include <string.h>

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

// ---------------------------------------------------------------- memory

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

// ---------------------------------------------------------------- element types

template <class T>
class bdReference
{
public:
    T *m_ptr;
};

class bdConnection;
class bdDataChunk;
class bdChunk;
class bdLobbyMessage;
class bdOutStream;
class bdLogSubscriber;
class bdStreamListener;
class bdDispatchInterceptor;
class bdConnectionListener;
class bdPacketInterceptor;

struct R_562260
{
    void *m_ptr;

    ~R_562260();
};

class bdAddr
{
public:
    int m_a;
    int m_b;

    ~bdAddr();
};

class bdInetAddr
{
public:
    unsigned int m_addr;
};

class bdString
{
public:
    char *m_buffer;
};

class bdUnicastConnection
{
public:
    class bdControlChunkStore
    {
    public:
        R_562260 m_a;
        int m_b;
    };
};

class bdSAckChunk
{
public:
    class bdGapAckBlock
    {
    public:
        unsigned short m_start;
        unsigned short m_end;
    };
};

class bdQoSProbe
{
public:
    struct bdQoSProbeEntryWrapper
    {
        char m_data[0x40];
    };
};

// ---------------------------------------------------------------- bdFastArray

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


// ---------------------------------------------------------------- bdArray

template <class T>
class bdArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    T &operator[](const unsigned int i);
    const T &operator[](const unsigned int i) const;
};

template <class T>
T &bdArray<T>::operator[](const unsigned int i)
{
    BD_ASSERT_MSG(i < m_size, "../bdCore/bdContainers/bdArray.inl", 0x68, "bdArray<T>::operator[], rangecheck failed");
    return m_data[i];
}

template <class T>
const T &bdArray<T>::operator[](const unsigned int i) const
{
    BD_ASSERT_MSG(i < m_size, "../bdCore/bdContainers/bdArray.inl", 0x70, "bdArray<T>::operator[], rangecheck failed");
    return m_data[i];
}

bdReference<bdLobbyMessage> &(bdArray<bdReference<bdLobbyMessage> >::*keep_dw_a0)(const unsigned int) =
    &bdArray<bdReference<bdLobbyMessage> >::operator[];
bdString &(bdArray<bdString>::*keep_dw_a1)(const unsigned int) = &bdArray<bdString>::operator[];
const bdString &(bdArray<bdString>::*keep_dw_a2)(const unsigned int) const = &bdArray<bdString>::operator[];
const bdInetAddr &(bdArray<bdInetAddr>::*keep_dw_a3)(const unsigned int) const = &bdArray<bdInetAddr>::operator[];
const bdAddr &(bdArray<bdAddr>::*keep_dw_a4)(const unsigned int) const = &bdArray<bdAddr>::operator[];
bdReference<bdOutStream> &(bdArray<bdReference<bdOutStream> >::*keep_dw_a5)(const unsigned int) =
    &bdArray<bdReference<bdOutStream> >::operator[];

// ---------------------------------------------------------------- bdLinkedList / bdQueue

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

    T &getHead();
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
void bdLinkedList<T>::removeAt(void *&pos)
{
    Node *node = (Node *)pos;
    if (node)
    {
        pos = node->m_next;
        if (node == m_head)
            m_head = m_head->m_next;
        else
            node->m_prev->m_next = node->m_next;
        if (node == m_tail)
        {
            m_tail = node->m_prev;
            delete node;
            m_size--;
        }
        else
        {
            node->m_next->m_prev = node->m_prev;
            delete node;
            m_size--;
        }
    }
}

template <class T>
T &bdLinkedList<T>::getHead()
{
    BD_ASSERT_MSG(m_head, "../bdCore/bdContainers/bdLinkedList.inl", 0x37, "bdLinkedList::GetHead, list is empty so has no head.");
    return m_head->m_data;
}

template <class T>
class bdQueue
{
public:
    bdLinkedList<T> m_list;

    T &peek();
    void dequeue();
};

template <class T>
void bdQueue<T>::dequeue()
{
    BD_ASSERT_MSG(m_list.m_size > 0, "../bdCore/bdContainers/bdQueue.inl", 0x14, "bdQueue::dequeue, queue empty, can't dequeue.");
    void *pos = m_list.m_head;
    m_list.removeAt(pos);
}

template <class T>
T &bdQueue<T>::peek()
{
    BD_ASSERT_MSG(m_list.m_size > 0, "../bdCore/bdContainers/bdQueue.inl", 0x1b, "bdQueue::dequeue, queue empty, can't peek.");
    return m_list.getHead();
}

// member addresses keep the plain __thiscall form (with no visible caller LTCG would pass this and the index in registers)
unsigned char &(bdFastArray<unsigned char >::*keep_dw_f0)(const unsigned int) = &bdFastArray<unsigned char >::operator[];
bdLogSubscriber * &(bdFastArray<bdLogSubscriber * >::*keep_dw_f1)(const unsigned int) = &bdFastArray<bdLogSubscriber * >::operator[];
bdStreamListener * &(bdFastArray<bdStreamListener * >::*keep_dw_f2)(const unsigned int) = &bdFastArray<bdStreamListener * >::operator[];
bdDispatchInterceptor * &(bdFastArray<bdDispatchInterceptor * >::*keep_dw_f3)(const unsigned int) = &bdFastArray<bdDispatchInterceptor * >::operator[];
bdConnectionListener * &(bdFastArray<bdConnectionListener * >::*keep_dw_f4)(const unsigned int) = &bdFastArray<bdConnectionListener * >::operator[];
bdPacketInterceptor * &(bdFastArray<bdPacketInterceptor * >::*keep_dw_f5)(const unsigned int) = &bdFastArray<bdPacketInterceptor * >::operator[];
bdQoSProbe::bdQoSProbeEntryWrapper &(bdFastArray<bdQoSProbe::bdQoSProbeEntryWrapper >::*keep_dw_f6)(const unsigned int) = &bdFastArray<bdQoSProbe::bdQoSProbeEntryWrapper >::operator[];
bdReference<bdConnection> &(bdLinkedList<bdReference<bdConnection> >::*keep_dw_l0)() = &bdLinkedList<bdReference<bdConnection> >::getHead;
bdUnicastConnection::bdControlChunkStore &(bdLinkedList<bdUnicastConnection::bdControlChunkStore >::*keep_dw_l1)() = &bdLinkedList<bdUnicastConnection::bdControlChunkStore >::getHead;
bdSAckChunk::bdGapAckBlock &(bdLinkedList<bdSAckChunk::bdGapAckBlock >::*keep_dw_l2)() = &bdLinkedList<bdSAckChunk::bdGapAckBlock >::getHead;
bdReference<bdDataChunk> &(bdLinkedList<bdReference<bdDataChunk> >::*keep_dw_l3)() = &bdLinkedList<bdReference<bdDataChunk> >::getHead;
bdReference<bdChunk> &(bdLinkedList<bdReference<bdChunk> >::*keep_dw_l4)() = &bdLinkedList<bdReference<bdChunk> >::getHead;
bdAddr &(bdLinkedList<bdAddr >::*keep_dw_l5)() = &bdLinkedList<bdAddr >::getHead;
unsigned int &(bdLinkedList<unsigned int >::*keep_dw_l6)() = &bdLinkedList<unsigned int >::getHead;
bdReference<bdConnection> &(bdQueue<bdReference<bdConnection> >::*keep_dw_q0)() = &bdQueue<bdReference<bdConnection> >::peek;
bdUnicastConnection::bdControlChunkStore &(bdQueue<bdUnicastConnection::bdControlChunkStore >::*keep_dw_q1)() = &bdQueue<bdUnicastConnection::bdControlChunkStore >::peek;
bdReference<bdDataChunk> &(bdQueue<bdReference<bdDataChunk> >::*keep_dw_q2)() = &bdQueue<bdReference<bdDataChunk> >::peek;
bdAddr &(bdQueue<bdAddr >::*keep_dw_q3)() = &bdQueue<bdAddr >::peek;
unsigned int &(bdQueue<unsigned int >::*keep_dw_q4)() = &bdQueue<unsigned int >::peek;
void (bdLinkedList<unsigned int>::*keep_dw_i0)(void *const, const unsigned int &) = &bdLinkedList<unsigned int>::insertAfter;
void (bdLinkedList<bdAddr>::*keep_dw_i1)(void *const, const bdAddr &) = &bdLinkedList<bdAddr>::insertAfter;
void (bdLinkedList<bdSAckChunk::bdGapAckBlock>::*keep_dw_i2)(void *const, const bdSAckChunk::bdGapAckBlock &) = &bdLinkedList<bdSAckChunk::bdGapAckBlock>::insertAfter;
void (bdLinkedList<bdUnicastConnection::bdControlChunkStore>::*keep_dw_i3)(void *const, const bdUnicastConnection::bdControlChunkStore &) = &bdLinkedList<bdUnicastConnection::bdControlChunkStore>::insertAfter;
void (bdQueue<unsigned int>::*keep_dw_d0)() = &bdQueue<unsigned int>::dequeue;
void (bdQueue<bdAddr>::*keep_dw_d1)() = &bdQueue<bdAddr>::dequeue;
void (bdQueue<bdUnicastConnection::bdControlChunkStore>::*keep_dw_d2)() = &bdQueue<bdUnicastConnection::bdControlChunkStore>::dequeue;
void (bdLinkedList<unsigned int>::*keep_dw_r0)(void *&) = &bdLinkedList<unsigned int>::removeAt;
void (bdLinkedList<bdAddr>::*keep_dw_r1)(void *&) = &bdLinkedList<bdAddr>::removeAt;
void (bdLinkedList<bdUnicastConnection::bdControlChunkStore>::*keep_dw_r2)(void *&) =
    &bdLinkedList<bdUnicastConnection::bdControlChunkStore>::removeAt;

// ---------------------------------------------------------------- bdCircularBuffer

template <class T>
class bdCircularBuffer
{
public:
    bool m_wrap;
    unsigned int m_capacity;
    T *m_begin;
    T *m_end;
    T *m_read;
    T *m_write;

    unsigned int getFreeBlockSize();
    unsigned int getUsedBlockSize();
    void alignUsedBlock();
    void protectBlock(unsigned int n);
    void freeBlock(unsigned int n);
};

#define BD_CIRC_INL "../bdCore/bdContainers/bdCircularBuffer.inl"

template <class T>
unsigned int bdCircularBuffer<T>::getFreeBlockSize()
{
    if (m_write >= m_read)
        return m_end - m_write;
    BD_ASSERT_MSG(m_wrap, BD_CIRC_INL, 0x3c, "Buffer seems wrapped, but not allowed.");
    return m_read - m_write - 1;
}

template <class T>
unsigned int bdCircularBuffer<T>::getUsedBlockSize()
{
    if (m_write >= m_read)
        return m_write - m_read;
    BD_ASSERT_MSG(m_wrap, BD_CIRC_INL, 0x69, "Buffer seems wrapped, but not allowed.");
    return m_end - m_read;
}

template <class T>
void bdCircularBuffer<T>::alignUsedBlock()
{
    BD_ASSERT_MSG(!m_wrap, BD_CIRC_INL, 0x79, "Aligning not implemented on wrappable buffers.");
    memcpy(m_begin, m_read, getUsedBlockSize());
    T *old = m_read;
    m_read = m_begin;
    m_write -= old - m_begin;
}

template <class T>
void bdCircularBuffer<T>::protectBlock(unsigned int n)
{
    BD_ASSERT_MSG(n <= getFreeBlockSize(), BD_CIRC_INL, 0x44, "Tried to put more data than allowed.");
    m_write += n;
    if (m_wrap)
    {
        if (m_write == m_end && m_read > m_begin)
            m_write = m_begin;
        if (m_read == m_end)
            m_read = m_begin;
    }
}

template <class T>
void bdCircularBuffer<T>::freeBlock(unsigned int n)
{
    BD_ASSERT_MSG(n <= getUsedBlockSize(), BD_CIRC_INL, 0x71, "Tried to remove more data than available.");
    m_read += n;
    if (m_wrap)
    {
        if (m_write == m_end && m_read > m_begin)
            m_write = m_begin;
        if (m_read == m_end)
            m_read = m_begin;
    }
}

unsigned int (bdCircularBuffer<unsigned char>::*keep_dw_c0)() = &bdCircularBuffer<unsigned char>::getFreeBlockSize;
unsigned int (bdCircularBuffer<unsigned char>::*keep_dw_c1)() = &bdCircularBuffer<unsigned char>::getUsedBlockSize;
void (bdCircularBuffer<unsigned char>::*keep_dw_c2)() = &bdCircularBuffer<unsigned char>::alignUsedBlock;
void (bdCircularBuffer<unsigned char>::*keep_dw_c3)(unsigned int) = &bdCircularBuffer<unsigned char>::protectBlock;
void (bdCircularBuffer<unsigned char>::*keep_dw_c4)(unsigned int) = &bdCircularBuffer<unsigned char>::freeBlock;
