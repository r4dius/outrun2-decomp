// DemonWare bdArray helpers.
#include "matching.h"

class bdAddr
{
public:
    int m_a;
    int m_b;
};

class bdInetAddr
{
public:
    unsigned int m_addr;
};

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *);
extern bool g_85dea4;

#define FILE_BDARRAY "Z:\\OR2PLUS\\Net\\DW\\WIN32\\bdCore/bdContainers/bdArray.inl"

template <class T>
class bdArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    T &operator[](const unsigned int i);
};

template <class T>
T &bdArray<T>::operator[](const unsigned int i)
{
    do
    {
        if (!(i < m_size))
        {
            bdLogMessage msg;
            FUN_523fb0(msg.FUN_523e40(FILE_BDARRAY, __FUNCSIG__, 0x68, "dw/err"),
                "", "bdArray<T>::operator[], rangecheck failed");
        }
    } while (g_85dea4);
    return m_data[i];
}

bdAddr &(bdArray<bdAddr>::*keep_bdArray_bdAddr_index)(const unsigned int) = &bdArray<bdAddr>::operator[];
bdInetAddr &(bdArray<bdInetAddr>::*keep_bdArray_bdInetAddr_index)(const unsigned int) = &bdArray<bdInetAddr>::operator[];

// bdArray<bdGetFriendsResult::bdFriend> (80-byte elements) as the lobby code sees it (m2/m4b_gseh.cpp)
struct Item_434000
{
    char data[0x50];
};

struct Vec_434000
{
    Item_434000 *data;
    int f8;
    int count;
};

// bdArray<bdGetFriendsResult::bdFriend>::operator[] (bdArray.inl), out of line
Item_434000 *FUN_434e60(Vec_434000 *v, unsigned int i)
{
    do
    {
        if (!(i < (unsigned int)v->count))
        {
            bdLogMessage msg;
            FUN_523fb0(msg.FUN_523e40("Z:\\OR2PLUS\\Net\\DW\\WIN32\\bdCore/bdContainers/bdArray.inl",
                           "class bdGetFriendsResult::bdFriend &__thiscall bdArray<class bdGetFriendsResult::bdFriend>::operator [](const unsigned int)",
                           0x68, "dw/err"),
                "", "bdArray<T>::operator[], rangecheck failed");
        }
    } while (g_85dea4);
    return &v->data[i];
}
