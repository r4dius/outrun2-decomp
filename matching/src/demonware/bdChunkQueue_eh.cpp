// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare chunk queue append: a chunk is queued only while the queued bytes stay under the limit.
#include "matching.h"

class bdChunk
{
public:
    virtual ~bdChunk();
    virtual void vf1();
    virtual void vf2();
    virtual void vf3();
    virtual unsigned int getSerializedSize();

    int releaseRef()
    {
        return --m_refCount;
    }

    int m_refCount;
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    bdReference(const bdReference &other);
    ~bdReference()
    {
        T *p = m_ptr;
        if (p && p->releaseRef() == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
    T *operator->() const
    {
        return m_ptr;
    }
};

template <class T>
class bdLinkedList
{
public:
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    void insertAfter(void *const pos, const T &data);
};

struct bdChunkQueue_564b70
{
    int m_0;
    bdLinkedList<bdReference<bdChunk> > m_chunks;
    char pad10[0x1c - 0x10];
    unsigned int m_maxSize;
    unsigned int m_size;

    bool FUN_564b70(bdReference<bdChunk> chunk);
};

bool bdChunkQueue_564b70::FUN_564b70(bdReference<bdChunk> chunk)
{
    bool ok = false;
    if (chunk->getSerializedSize() + m_size < m_maxSize)
    {
        m_chunks.insertAfter(m_chunks.m_tail, chunk);
        m_size += chunk->getSerializedSize();
        ok = true;
    }
    return ok;
}
