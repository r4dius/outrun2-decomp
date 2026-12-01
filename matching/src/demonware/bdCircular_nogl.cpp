// flags: /O2 /Ob1 /Gy
// DemonWare bdCircularBuffer<unsigned char>::appendBuffer / removeBuffer: copy in at most two blocks
// through bdBytePacker, restoring the read / write pointers when a copy fails.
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

unsigned char FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                         const void *data, const unsigned int dataSize);
unsigned char FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, void *data, const unsigned int dataSize);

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
    void protectBlock(unsigned int n);
    void freeBlock(unsigned int n);
    bool appendBuffer(const T *const data, const unsigned int length);
    bool removeBuffer(T *const data, const unsigned int length);
};

#define BD_CIRC_INL "../bdCore/bdContainers/bdCircularBuffer.inl"

template <>
bool bdCircularBuffer<unsigned char>::appendBuffer(const unsigned char *const data, const unsigned int length)
{
    unsigned int written = 0;
    unsigned char *const oldRead = m_read;
    unsigned char *const oldWrite = m_write;
    const unsigned int first = length < getFreeBlockSize() ? length : getFreeBlockSize();
    unsigned char *dst = m_write;
    bool ok = FUN_525ad0(dst, getFreeBlockSize(), 0, written, data, first) != 0;
    BD_ASSERT_MSG(ok, BD_CIRC_INL, 0xa8, "Operation should never fail.");
    protectBlock(written);
    if (written < length)
    {
        unsigned char *dst2 = m_write;
        unsigned int second = written;
        ok = ok && FUN_525ad0(dst2, getFreeBlockSize(), 0, second, data + written, length - written);
        if (ok)
            protectBlock(second);
    }
    if (!ok)
    {
        m_read = oldRead;
        m_write = oldWrite;
    }
    return ok;
}

template <>
bool bdCircularBuffer<unsigned char>::removeBuffer(unsigned char *const data, const unsigned int length)
{
    unsigned int read = 0;
    unsigned char *const oldRead = m_read;
    unsigned char *const oldWrite = m_write;
    const unsigned int first = length < getUsedBlockSize() ? length : getUsedBlockSize();
    unsigned char *src = m_read;
    bool ok = FUN_525b30(src, getUsedBlockSize(), 0, read, data, first) != 0;
    BD_ASSERT_MSG(ok, BD_CIRC_INL, 0xd2, "Operation should never fail.");
    freeBlock(read);
    if (read < length)
    {
        unsigned char *src2 = m_read;
        unsigned int second = read;
        ok = ok && FUN_525b30(src2, getUsedBlockSize(), 0, second, data + read, length - read);
        if (ok)
            freeBlock(second);
    }
    if (!ok)
    {
        m_read = oldRead;
        m_write = oldWrite;
    }
    return ok;
}

bool (bdCircularBuffer<unsigned char>::*keep_dw_cb0)(const unsigned char *const, const unsigned int) =
    &bdCircularBuffer<unsigned char>::appendBuffer;
bool (bdCircularBuffer<unsigned char>::*keep_dw_cb1)(unsigned char *const, const unsigned int) =
    &bdCircularBuffer<unsigned char>::removeBuffer;
