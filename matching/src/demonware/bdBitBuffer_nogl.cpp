// flags: /O2 /Ob1 /Gy
// DemonWare bdBitBuffer ranged integer writing (type checked header, then the offset in as few
// bits as the range needs).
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

class bdBitOperations
{
public:
    static unsigned int __cdecl highBitNumber(unsigned int x);
};

class bdBitBuffer
{
public:
    char pad0[0x21];
    bool m_typeChecked;

    void FUN_5236e0(const void *bits, const unsigned int numBits);
    void writeRangedUInt32(const unsigned int value, const unsigned int begin, const unsigned int end,
                           const bool typeChecked);

    void writeDataType(const unsigned int type)
    {
        if (m_typeChecked == true)
            writeRangedUInt32(type, 0, 0x1f, false);
    }

    void writeUInt32(const unsigned int value)
    {
        writeDataType(8);
        FUN_5236e0(&value, 32);
    }
};

void bdBitBuffer::writeRangedUInt32(const unsigned int value, const unsigned int begin, const unsigned int end,
                                    const bool typeChecked)
{
    BD_ASSERT_MSG(end >= begin, ".\\bdContainers\\bdBitBuffer.cpp", 0x52,
                  "bdBitBuffer::writeRangedUInt, end of range is less than the begining");
    if (typeChecked && m_typeChecked == true)
    {
        writeDataType(0xc);
        if (m_typeChecked == true)
        {
            writeUInt32(begin);
            writeUInt32(end);
        }
    }
    const unsigned int range = end - begin;
    unsigned int bits = 0;
    if (range)
        bits = bdBitOperations::highBitNumber(range) + 1;
    unsigned int v = value > end ? end : (value < begin ? begin : value);
    v -= begin;
    FUN_5236e0(&v, bits);
}

void (bdBitBuffer::*keep_dw_bb0)(const unsigned int, const unsigned int, const unsigned int, const bool) =
    &bdBitBuffer::writeRangedUInt32;
