// flags: /O2 /Ob1 /Gy
// DemonWare helpers of about 100 bytes without a funcsig (connection state release, DTLS packet copy,
// reference map lookup, socket error check, byte field deserialisation), named by address.
#include "matching.h"
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------- free a connection block

struct bdBuffers_55a230
{
    void *m_a;
    void *m_b;
};

struct bdBlock_55a230
{
    int m_0;
    int m_4;
    bdBuffers_55a230 *m_buffers;
    int m_c[5];
};

void FUN_55a230(bdBlock_55a230 *p)
{
    if (p)
    {
        if (p->m_buffers)
        {
            if (p->m_buffers->m_a)
                free(p->m_buffers->m_a);
            if (p->m_buffers->m_b)
                free(p->m_buffers->m_b);
            free(p->m_buffers);
        }
        memset(p, 0, sizeof(*p));
        free(p);
    }
}

void *keep_dw_s11_0 = (void *)&FUN_55a230;

// ---------------------------------------------------------------- DTLS packet assignment

struct bdDTLSInitAck_56be60
{
    int m_vtable;
    unsigned char m_type;
    unsigned char m_version;
    unsigned short m_vtag;
    unsigned short m_counter;
    char pada[2];
    int m_c;
    int m_10;
    unsigned short m_14;
    unsigned short m_16;
    unsigned short m_18;
    unsigned short m_1a;
    unsigned short m_1c;
    char pad1e[2];
    int m_20;
    int m_24;

    bdDTLSInitAck_56be60 *FUN_56be60(const bdDTLSInitAck_56be60 &other);
};

bdDTLSInitAck_56be60 *bdDTLSInitAck_56be60::FUN_56be60(const bdDTLSInitAck_56be60 &other)
{
    m_type = other.m_type;
    m_version = other.m_version;
    m_vtag = other.m_vtag;
    m_counter = other.m_counter;
    m_c = other.m_c;
    m_10 = other.m_10;
    m_14 = other.m_14;
    m_16 = other.m_16;
    m_18 = other.m_18;
    m_1a = other.m_1a;
    m_1c = other.m_1c;
    m_20 = other.m_20;
    m_24 = other.m_24;
    return this;
}

bdDTLSInitAck_56be60 *(bdDTLSInitAck_56be60::*keep_dw_s11_1)(const bdDTLSInitAck_56be60 &) = &bdDTLSInitAck_56be60::FUN_56be60;

// ---------------------------------------------------------------- map of counted references keyed by an object hash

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

    bdReference &operator=(const bdReference &other)
    {
        if (&other != this)
        {
            T *p = m_ptr;
            if (p && --p->m_refCount == 0)
                delete m_ptr;
            m_ptr = other.m_ptr;
            if (m_ptr)
                ++m_ptr->m_refCount;
        }
        return *this;
    }
};

struct bdKeyObj_55ce60
{
    char pad0[0x20];
    unsigned int m_hash;
};

struct bdNode_55ce60
{
    bdReference<bdReferencable> m_value;
    bdKeyObj_55ce60 *m_key;
    bdNode_55ce60 *m_next;
};

struct bdMap_55ce60
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode_55ce60 **m_buckets;

    bool FUN_55ce60(bdKeyObj_55ce60 *const &key, bdReference<bdReferencable> &value) const;
};

bool bdMap_55ce60::FUN_55ce60(bdKeyObj_55ce60 *const &key, bdReference<bdReferencable> &value) const
{
    if (m_size)
    {
        const unsigned int hash = key->m_hash;
        bdNode_55ce60 *node = m_buckets[hash & (m_capacity - 1)];
        while (node)
        {
            if (hash == node->m_key->m_hash)
            {
                value = node->m_value;
                return true;
            }
            node = node->m_next;
        }
    }
    return false;
}

bool (bdMap_55ce60::*keep_dw_s11_2)(bdKeyObj_55ce60 *const &, bdReference<bdReferencable> &) const = &bdMap_55ce60::FUN_55ce60;

// ---------------------------------------------------------------- bdPlatformSocket: pending connection check

struct fd_set_566840
{
    unsigned int fd_count;
    unsigned int fd_array[64];
};

struct timeval_566840
{
    long tv_sec;
    long tv_usec;
};

extern "C" __declspec(dllimport) int __stdcall select(int nfds, fd_set_566840 *readfds, fd_set_566840 *writefds,
                                                      fd_set_566840 *exceptfds, const timeval_566840 *timeout);

bool FUN_566840(const unsigned int s)
{
    timeval_566840 timeout;
    fd_set_566840 except;
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;
    except.fd_count = 1;
    except.fd_array[0] = s;
    const int result = select(0, 0, 0, &except, &timeout);
    if (result > 0)
        return false;
    switch (result)
    {
    case 0:
    case 10004:
    case 10022:
    case 10036:
        return true;
    }
    return false;
}

void *keep_dw_s11_3 = (void *)&FUN_566840;

// ---------------------------------------------------------------- DTLS byte field deserialisation

unsigned char FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, void *data, const unsigned int dataSize);

struct bdDTLSPacket_56f860
{
    int m_vtable;
    unsigned char m_type;
    unsigned char m_version;
    unsigned short m_vtag;
    unsigned short m_counter;
    char pada[2];
    int m_c;

    unsigned char FUN_56f720(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
    bool FUN_56f860(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
};

bool bdDTLSPacket_56f860::FUN_56f860(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    unsigned char value = 0xff;
    bool ok = FUN_56f720(buffer, size, offset, newOffset) != 0;
    ok = ok && FUN_525b30(buffer, size, newOffset, newOffset, &value, 1);
    m_c = value;
    if (!ok)
        newOffset = offset;
    return ok;
}

bool (bdDTLSPacket_56f860::*keep_dw_s11_4)(const void *, const unsigned int, const unsigned int, unsigned int &) = &bdDTLSPacket_56f860::FUN_56f860;
