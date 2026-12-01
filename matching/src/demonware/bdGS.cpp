// flags: /O2 /Ob1 /Gy /GS
// DemonWare methods with stack buffers (security cookie): bit buffer type checks, address hashing.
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

#define BD_LOG2(channel, file, line, sub, fmt, a, b)                                                  \
    {                                                                                                  \
        bdLogMessage m;                                                                                \
        FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, channel), sub, fmt, a, b);                    \
    }

unsigned char FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                         const void *data, const unsigned int dataSize);

template <class T>
inline bool appendBasicType(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                            const T value)
{
    return FUN_525ad0(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) != 0;
}

// ---------------------------------------------------------------- bdBitBuffer::readDataType

enum bdBitBufferDataType
{
    BD_BB_NO_TYPE
};

void FUN_523410(const unsigned int type, char *name, const unsigned int size); // bdBitBuffer::typeToString

class bdBitBuffer
{
public:
    char pad0[0x21];
    bool m_typeCheck;

    bool readRangedUInt32(unsigned int &value, const unsigned int begin, const unsigned int end, const bool typeCheck);
    bool readDataType(const bdBitBufferDataType expectedType);
};

bool bdBitBuffer::readDataType(const bdBitBufferDataType expectedType)
{
    bool ok = true;
    if (m_typeCheck == true)
    {
        unsigned int type = 0;
        ok = readRangedUInt32(type, 0, 0x1f, false);
        if (ok)
        {
            ok = type == (unsigned int)expectedType;
            if (!ok)
            {
                char expectedName[40];
                char readName[40];
                FUN_523410(expectedType, expectedName, sizeof(expectedName));
                FUN_523410(type, readName, sizeof(readName));
                BD_LOG2("dw/err/", ".\\bdContainers\\bdBitBuffer.cpp", 0x1fc, "bdCore/bitBuffer", "Expected: %s , read: %s ",
                        expectedName, readName);
            }
        }
    }
    return ok;
}

bool (bdBitBuffer::*keep_dw_gs0)(const bdBitBufferDataType) = &bdBitBuffer::readDataType;

// ---------------------------------------------------------------- bdAddr::getHash

class bdInetAddr
{
public:
    unsigned int m_addr;

    bool FUN_524e20(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
};

class bdAddr
{
public:
    bdInetAddr m_address;
    unsigned short m_port;

    bool serialize(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
    {
        newOffset = offset;
        if (m_address.FUN_524e20(buffer, size, offset, newOffset) &&
            appendBasicType<unsigned short>(buffer, size, newOffset, newOffset, m_port))
            return true;
        newOffset = offset;
        return false;
    }

    unsigned int getHash() const;
};

unsigned int bdAddr::getHash() const
{
    unsigned int hash = 0;
    unsigned char buffer[0x530];
    unsigned int size;
    BD_ASSERT_MSG(serialize(buffer, sizeof(buffer), 0, size), ".\\bdSocket\\bdAddr.cpp", 0x80, "Failed to serialize.");
    for (unsigned int i = 0; i < size; i++)
        hash = hash * 31 + buffer[i];
    return hash;
}

unsigned int (bdAddr::*keep_dw_gs1)() const = &bdAddr::getHash;
