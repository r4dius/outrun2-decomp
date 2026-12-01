// flags: /O2 /Ob1 /Gy
// DemonWare stream connection framing: is a whole length-prefixed message buffered (realigning the
// circular buffer when the message would not fit contiguously).
#include "matching.h"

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
};

unsigned char FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, void *data, const unsigned int dataSize);

template <class T>
inline bool getBasicType55ae10(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                               unsigned int &newOffset, T &value)
{
    return FUN_525b30(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) != 0;
}

struct bdStreamConnection_55ae10
{
    char pad0[0x64];
    bdCircularBuffer<unsigned char> *m_buffer;
    int m_68;
    unsigned short m_messageSize;

    bool FUN_55ae10();
};

bool bdStreamConnection_55ae10::FUN_55ae10()
{
    if (m_buffer->getUsedBlockSize() < 2 && m_buffer->getUsedBlockSize() + m_buffer->getFreeBlockSize() < 2)
        m_buffer->alignUsedBlock();
    if (m_buffer->getUsedBlockSize() >= 2)
    {
        unsigned int newOffset = 0;
        getBasicType55ae10(m_buffer->m_read, m_buffer->getUsedBlockSize(), 0, newOffset, m_messageSize);
    }
    if (m_messageSize > 0 && m_buffer->getUsedBlockSize() >= (unsigned int)m_messageSize + 2)
        return true;
    if (m_buffer->getUsedBlockSize() + m_buffer->getFreeBlockSize() < (unsigned int)m_messageSize + 2)
        m_buffer->alignUsedBlock();
    return false;
}
