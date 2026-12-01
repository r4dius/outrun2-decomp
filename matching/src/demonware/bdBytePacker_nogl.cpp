// flags: /O2 /Ob1 /Gy
// DemonWare bdBytePacker raw buffer append and read: bounds checked copies that advance the
// offset (a null buffer only counts the bytes).
#include "matching.h"
#include <string.h>

extern bool g_85dea4;

#define BD_ASSERT_EMPTY()                                                                              \
    do                                                                                                 \
    {                                                                                                  \
    } while (g_85dea4)

unsigned char FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                         const void *data, const unsigned int dataSize)
{
    newOffset = offset;
    if (offset >= bufferSize)
    {
        BD_ASSERT_EMPTY();
        return false;
    }
    if (bufferSize - offset < dataSize)
        return false;
    if (buffer)
        memcpy((char *)buffer + offset, data, dataSize);
    newOffset = offset + dataSize;
    return true;
}

unsigned char FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, void *data, const unsigned int dataSize)
{
    newOffset = offset;
    if (offset >= bufferSize)
    {
        BD_ASSERT_EMPTY();
        return false;
    }
    if (bufferSize - offset < dataSize)
        return false;
    if (buffer)
        memcpy(data, (const char *)buffer + offset, dataSize);
    newOffset = offset + dataSize;
    return true;
}
