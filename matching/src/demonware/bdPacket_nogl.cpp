// flags: /O2 /Ob1 /Gy
// DemonWare bdPacket::serialize: the verification tag, then every queued chunk (each one removed
// once written).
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

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

class bdChunk
{
public:
    virtual ~bdChunk();
    virtual void vf1();
    virtual unsigned int serialize(unsigned char *data, const unsigned int size);
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    ~bdReference();
    T *operator->() const
    {
        return m_ptr;
    }
};

template <class T>
class bdLinkedList
{
public:
    class Node : public bdMemory
    {
    public:
        T m_data;
        Node *m_next;
        Node *m_prev;
    };

    Node *m_head;
    Node *m_tail;
    unsigned int m_size;

    T &getHead();

    void removeHead()
    {
        Node *node = m_head;
        if (node)
        {
            m_head = node->m_next;
            if (node == m_tail)
                m_tail = node->m_prev;
            else
                node->m_next->m_prev = node->m_prev;
            delete node;
            m_size--;
        }
    }
};

class bdPacket
{
public:
    int m_0;
    bdLinkedList<bdReference<bdChunk> > m_chunks;
    char pad10[0x18 - 0x10];
    unsigned int m_vtag;

    unsigned int serialize(unsigned char *buffer, const unsigned int size);
};

unsigned int bdPacket::serialize(unsigned char *buffer, const unsigned int size)
{
    *(unsigned int *)buffer = m_vtag;
    unsigned int offset = 4;
    while (m_chunks.m_size)
    {
        bdReference<bdChunk> &chunk = m_chunks.getHead();
        offset += chunk->serialize(buffer + offset, size - offset);
        BD_ASSERT_MSG(size >= offset, ".\\bdPacket\\bdPacket.cpp", 0x3d, "bdPacket::serialize: Buffer overrun.");
        m_chunks.removeHead();
    }
    return offset;
}

// ---------------------------------------------------------------- data chunk header and payload

class bdPayload_563780
{
public:
    virtual void vf0();
    virtual unsigned short serialize(unsigned char *data, const unsigned int size);
};

class bdChunk_563780
{
public:
    unsigned int FUN_564d40(unsigned char *buffer, const unsigned int size);
    unsigned int FUN_563780(unsigned char *buffer, const unsigned int size);

    char pad0[0x10];
    unsigned int m_tsn;
    unsigned char m_flags;
    char pad15[0x1c - 0x15];
    bdPayload_563780 *m_payload;
};

unsigned int bdChunk_563780::FUN_563780(unsigned char *buffer, const unsigned int size)
{
    unsigned int offset = 0;
    if (m_payload && size >= 4)
    {
        offset = FUN_564d40(buffer, size);
        buffer[offset] = m_flags;
        ++offset;
        const unsigned int lengthOffset = offset;
        *(unsigned int *)(buffer + offset + 2) = m_tsn;
        offset += 2;
        offset += 4;
        const unsigned short length = m_payload->serialize(buffer + offset, size - offset);
        *(unsigned short *)(buffer + lengthOffset) = length;
        offset += length;
    }
    return offset;
}
