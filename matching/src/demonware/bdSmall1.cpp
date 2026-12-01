// flags: /O2 /Ob1 /Gy
// Small DemonWare methods without a funcsig (bdMemory, bdString, bdSecurityID, bdInetAddr, bdAddr,
// bdBytePacker, bdRandom, references), named by address.
#include "matching.h"
#include <stdlib.h>
#include <string.h>

extern "C" __declspec(dllimport) void __stdcall DebugBreak();
extern bool g_85dea4;

// ---------------------------------------------------------------- bdMemory

extern void *(__cdecl *g_85de8c)(unsigned int);
extern void(__cdecl *g_85de90)(void *);
extern void *(__cdecl *g_85de94)(void *, unsigned int);

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
    static void *__cdecl FUN_523210(void *p, unsigned int size);
};

void *bdMemory::operator new(unsigned int size)
{
    void *p = 0;
    if (g_85de8c)
    {
        p = g_85de8c(size);
        if (!p)
            DebugBreak();
    }
    return p;
}

void bdMemory::operator delete(void *p)
{
    if (g_85de90)
        g_85de90(p);
}

void *__cdecl bdMemory::FUN_523210(void *p, unsigned int size)
{
    void *r = 0;
    if (g_85de94)
    {
        r = g_85de94(p, size);
        if (!r)
            DebugBreak();
    }
    return r;
}

void *keep_dw_sm_mem0 = (void *)&bdMemory::operator new;
void *keep_dw_sm_mem1 = (void *)&bdMemory::operator delete;
void *keep_dw_sm_mem2 = (void *)&bdMemory::FUN_523210;

// ---------------------------------------------------------------- misc (5222xx)

extern int g_85de60;

struct S_522270
{
    void FUN_522270(int v);
};

void S_522270::FUN_522270(int v)
{
    g_85de60 = v;
}

struct S_522280
{
    int m_0;
    int m_4;
    int m_8;
    void *m_c;
    int m_10;

    void FUN_522280();
    S_522280 *FUN_522430();
};

void S_522280::FUN_522280()
{
    m_0 = 0;
    m_4 = 0;
    m_10 = 0;
    m_8 = 0;
    if (m_c)
    {
        free(m_c);
        m_c = 0;
    }
}

S_522280 *S_522280::FUN_522430()
{
    m_c = 0;
    m_0 = 0;
    m_4 = 0;
    m_10 = 0;
    m_8 = 0;
    return this;
}

struct V3_522340
{
    int a;
    int b;
    int c;
};

struct S_522340
{
    char pad0[0x14];
    V3_522340 m_14;

    void FUN_522340(const V3_522340 &v);
};

void S_522340::FUN_522340(const V3_522340 &v)
{
    m_14 = v;
}

struct E_522db0
{
    char pad0[0x30];
    int m_30;
    int m_34;
};

struct S_522db0
{
    char pad0[0x10];
    short m_count;
    char pad12[6];
    E_522db0 *m_items;
};

int FUN_522db0(S_522db0 *s)
{
    int sum = 0;
    E_522db0 *items = s->m_items;
    for (int i = 0; i < s->m_count; i++)
        sum += items[i].m_30;
    return sum;
}

void (S_522270::*keep_dw_sm0)(int) = &S_522270::FUN_522270;
void (S_522280::*keep_dw_sm1)() = &S_522280::FUN_522280;
S_522280 *(S_522280::*keep_dw_sm2)() = &S_522280::FUN_522430;
void (S_522340::*keep_dw_sm3)(const V3_522340 &) = &S_522340::FUN_522340;
void *keep_dw_sm4 = (void *)&FUN_522db0;

// ---------------------------------------------------------------- bdReferencable

class bdReferencable
{
public:
    virtual ~bdReferencable();
    int m_refCount;
};

void __stdcall FUN_5230d0(bdReferencable *p)
{
    if (p && --p->m_refCount == 0)
        delete p;
}

void *keep_dw_sm5 = (void *)&FUN_5230d0;



// ---------------------------------------------------------------- bdBitBuffer

class bdBitBuffer
{
public:
    char pad0[0x21];
    bool m_typeCheck;

    bool FUN_523580(const int type);
    bool FUN_523300(void *bits, const unsigned int numBits);
    void FUN_523bd0(const unsigned int value, const unsigned int begin, const unsigned int end, const bool typeCheck);

    bool FUN_523690(unsigned int &v);
    void FUN_523cd0(const int type);
};

bool bdBitBuffer::FUN_523690(unsigned int &v)
{
    if (FUN_523580(8) && FUN_523300(&v, 32))
        return true;
    return false;
}

void bdBitBuffer::FUN_523cd0(const int type)
{
    if (m_typeCheck == true)
        FUN_523bd0(type, 0, 0x1f, false);
}

bool (bdBitBuffer::*keep_dw_sm8)(unsigned int &) = &bdBitBuffer::FUN_523690;
void (bdBitBuffer::*keep_dw_sm9)(const int) = &bdBitBuffer::FUN_523cd0;

// ---------------------------------------------------------------- bdString

class bdString
{
public:
    struct Header
    {
        int m_refCount;
        unsigned int m_length;
        unsigned int m_capacity;
    };
    char *m_buffer;

    Header *header() const
    {
        return (Header *)m_buffer - 1;
    }

    bdString *FUN_523cf0(const bdString &other);
    unsigned int FUN_523d50() const;
    void FUN_523df0();
    bdString &FUN_523e10(const bdString &other);
};

bdString *bdString::FUN_523cf0(const bdString &other)
{
    m_buffer = other.m_buffer;
    ++header()->m_refCount;
    return this;
}

unsigned int bdString::FUN_523d50() const
{
    return header()->m_length;
}

void bdString::FUN_523df0()
{
    Header *h = header();
    if (--h->m_refCount == 0)
        bdMemory::operator delete(h);
}

bdString &bdString::FUN_523e10(const bdString &other)
{
    if (m_buffer != other.m_buffer)
    {
        Header *h = header();
        if (--h->m_refCount == 0)
            bdMemory::operator delete(h);
        m_buffer = other.m_buffer;
        ++header()->m_refCount;
    }
    return *this;
}

struct S_525490
{
    int m_0;
    bdString m_name;

    void FUN_525490();
};

void S_525490::FUN_525490()
{
    m_name.FUN_523df0();
}

bdString *(bdString::*keep_dw_sm10)(const bdString &) = &bdString::FUN_523cf0;
unsigned int (bdString::*keep_dw_sm11)() const = &bdString::FUN_523d50;
void (bdString::*keep_dw_sm12)() = &bdString::FUN_523df0;
bdString &(bdString::*keep_dw_sm13)(const bdString &) = &bdString::FUN_523e10;
void (S_525490::*keep_dw_sm14)() = &S_525490::FUN_525490;

// ---------------------------------------------------------------- bdSecurityID / bdSecurityKey

class bdSecurityID
{
public:
    unsigned char m_id[8];

    bdSecurityID *FUN_5240c0();
    bdSecurityID *FUN_5240d0(const bdSecurityID &other);
    bool FUN_524100(const bdSecurityID &other) const;
};

bdSecurityID *bdSecurityID::FUN_5240c0()
{
    memset(m_id, 1, sizeof(m_id));
    return this;
}

bdSecurityID *bdSecurityID::FUN_5240d0(const bdSecurityID &other)
{
    memset(m_id, 1, sizeof(m_id));
    memcpy(m_id, other.m_id, sizeof(m_id));
    return this;
}

bool bdSecurityID::FUN_524100(const bdSecurityID &other) const
{
    return memcmp(m_id, other.m_id, sizeof(m_id)) == 0;
}

class bdSecurityKey
{
public:
    unsigned char m_key[16];

    bdSecurityKey *FUN_524120();
};

bdSecurityKey *bdSecurityKey::FUN_524120()
{
    memset(m_key, 1, sizeof(m_key));
    return this;
}

extern void *g_85deb8;

void FUN_5241d0()
{
    if (g_85deb8)
    {
        bdMemory::operator delete(g_85deb8);
        g_85deb8 = 0;
    }
}

bdSecurityID *(bdSecurityID::*keep_dw_sm15)() = &bdSecurityID::FUN_5240c0;
bdSecurityID *(bdSecurityID::*keep_dw_sm16)(const bdSecurityID &) = &bdSecurityID::FUN_5240d0;
bool (bdSecurityID::*keep_dw_sm17)(const bdSecurityID &) const = &bdSecurityID::FUN_524100;
bdSecurityKey *(bdSecurityKey::*keep_dw_sm18)() = &bdSecurityKey::FUN_524120;
void *keep_dw_sm19 = (void *)&FUN_5241d0;

// ---------------------------------------------------------------- bdInetAddr / bdAddr

class bdInAddr
{
public:
    unsigned int m_addr;

    bdInAddr *FUN_534a20();
    unsigned int FUN_534a30(char *buffer, const unsigned int size) const;
};

class bdInetAddr
{
public:
    bdInAddr m_addr;

    bdInetAddr *FUN_524cd0();
    void FUN_524cf0();
    bdInetAddr *FUN_524d00(const bdInetAddr &other);
    bdInetAddr *FUN_524d20(const bdInetAddr &other);
    void FUN_524d30(const bdInetAddr &other);
    bool FUN_524d40(const bdInetAddr &other) const;
    bool FUN_524d50() const;
    unsigned int FUN_524d70(char *buffer, const unsigned int size) const;
    bdInetAddr *FUN_524e00(const unsigned int addr);
    bool FUN_524e20(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    bool FUN_524e50(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
};

bool FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                const void *data, const unsigned int dataSize);
bool FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                void *data, const unsigned int dataSize);

bdInetAddr *bdInetAddr::FUN_524cd0()
{
    m_addr.FUN_534a20();
    m_addr.m_addr = 0xff00ff00;
    return this;
}

void bdInetAddr::FUN_524cf0()
{
    m_addr.m_addr = 0xdeadbeef;
}

bdInetAddr *bdInetAddr::FUN_524d00(const bdInetAddr &other)
{
    m_addr.FUN_534a20();
    m_addr.m_addr = other.m_addr.m_addr;
    return this;
}

bdInetAddr *bdInetAddr::FUN_524d20(const bdInetAddr &other)
{
    m_addr.m_addr = other.m_addr.m_addr;
    return this;
}

bool bdInetAddr::FUN_524d40(const bdInetAddr &other) const
{
    return m_addr.m_addr == other.m_addr.m_addr;
}

bool bdInetAddr::FUN_524d50() const
{
    bdInAddr none;
    none.FUN_534a20();
    none.m_addr = 0xff00ff00;
    if (m_addr.m_addr == none.m_addr)
        return false;
    return true;
}

unsigned int bdInetAddr::FUN_524d70(char *buffer, const unsigned int size) const
{
    unsigned int length = 0;
    if (FUN_524d50())
        length = m_addr.FUN_534a30(buffer, size);
    return length;
}

bdInetAddr *bdInetAddr::FUN_524e00(const unsigned int addr)
{
    m_addr.FUN_534a20();
    m_addr.m_addr = addr;
    return this;
}

bool bdInetAddr::FUN_524e20(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    unsigned int addr = m_addr.m_addr;
    return FUN_525ad0(buffer, size, offset, newOffset, &addr, sizeof(addr));
}

bool bdInetAddr::FUN_524e50(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    return FUN_525b30(buffer, size, offset, newOffset, this, 4);
}

class bdAddr
{
public:
    bdInetAddr m_address;
    unsigned short m_port;

    bdAddr *FUN_524e80();
    bdAddr *FUN_524ea0(const bdAddr &other);
    bdAddr *FUN_524ec0(const bdInetAddr &address, const unsigned short port);
    void FUN_524ee0(const bdInetAddr &address, const unsigned short port);
    bool FUN_524f00(const bdAddr &other) const;
    unsigned short FUN_524f30() const;
};

bdAddr *bdAddr::FUN_524e80()
{
    m_address.FUN_524cd0();
    m_port = 0;
    return this;
}

bdAddr *bdAddr::FUN_524ea0(const bdAddr &other)
{
    m_address.FUN_524d00(other.m_address);
    m_port = other.m_port;
    return this;
}

bdAddr *bdAddr::FUN_524ec0(const bdInetAddr &address, const unsigned short port)
{
    m_address.FUN_524d00(address);
    m_port = port;
    return this;
}

void bdAddr::FUN_524ee0(const bdInetAddr &address, const unsigned short port)
{
    m_address.FUN_524d30(address);
    m_port = port;
}

bool bdAddr::FUN_524f00(const bdAddr &other) const
{
    return m_port == other.m_port && m_address.FUN_524d40(other.m_address);
}

unsigned short bdAddr::FUN_524f30() const
{
    return m_port;
}

bdInetAddr *(bdInetAddr::*keep_dw_ia0)() = &bdInetAddr::FUN_524cd0;
void (bdInetAddr::*keep_dw_ia1)() = &bdInetAddr::FUN_524cf0;
bdInetAddr *(bdInetAddr::*keep_dw_ia2)(const bdInetAddr &) = &bdInetAddr::FUN_524d00;
bdInetAddr *(bdInetAddr::*keep_dw_ia3)(const bdInetAddr &) = &bdInetAddr::FUN_524d20;
bool (bdInetAddr::*keep_dw_ia5)(const bdInetAddr &) const = &bdInetAddr::FUN_524d40;
bool (bdInetAddr::*keep_dw_ia6)() const = &bdInetAddr::FUN_524d50;
unsigned int (bdInetAddr::*keep_dw_ia7)(char *, const unsigned int) const = &bdInetAddr::FUN_524d70;
bdInetAddr *(bdInetAddr::*keep_dw_ia8)(const unsigned int) = &bdInetAddr::FUN_524e00;
bool (bdInetAddr::*keep_dw_ia9)(void *, const unsigned int, const unsigned int, unsigned int &) const = &bdInetAddr::FUN_524e20;
bool (bdInetAddr::*keep_dw_ia10)(const void *, const unsigned int, const unsigned int, unsigned int &) = &bdInetAddr::FUN_524e50;
bdAddr *(bdAddr::*keep_dw_ad0)() = &bdAddr::FUN_524e80;
bdAddr *(bdAddr::*keep_dw_ad1)(const bdAddr &) = &bdAddr::FUN_524ea0;
bdAddr *(bdAddr::*keep_dw_ad2)(const bdInetAddr &, const unsigned short) = &bdAddr::FUN_524ec0;
void (bdAddr::*keep_dw_ad3)(const bdInetAddr &, const unsigned short) = &bdAddr::FUN_524ee0;
bool (bdAddr::*keep_dw_ad4)(const bdAddr &) const = &bdAddr::FUN_524f00;
unsigned short (bdAddr::*keep_dw_ad5)() const = &bdAddr::FUN_524f30;

// ---------------------------------------------------------------- bdArray<bdAddr>

template <class T>
class bdArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    const T &operator[](const unsigned int i) const;
};

class bdAddrArray
{
public:
    bdAddr *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_524770(const unsigned int n);
    void FUN_5243f0(bdAddr *at, const bdAddr &value);
    void FUN_5247e0(const bdAddr &value);
};

void bdAddrArray::FUN_5247e0(const bdAddr &value)
{
    if (m_size == m_capacity)
        FUN_524770(1);
    FUN_5243f0(&m_data[m_size], value);
    m_size++;
}

class bdCommonAddr
{
public:
    char pad0[8];
    bdArray<bdAddr> m_localAddrs;

    void *FUN_524380();
    const bdAddr &FUN_524600(const unsigned int i) const;
};

void *bdCommonAddr::FUN_524380()
{
    return &m_localAddrs;
}

const bdAddr &bdCommonAddr::FUN_524600(const unsigned int i) const
{
    return m_localAddrs[i];
}

void (bdAddrArray::*keep_dw_aa0)(const bdAddr &) = &bdAddrArray::FUN_5247e0;
void *(bdCommonAddr::*keep_dw_ca0)() = &bdCommonAddr::FUN_524380;
const bdAddr &(bdCommonAddr::*keep_dw_ca1)(const unsigned int) const = &bdCommonAddr::FUN_524600;

// ---------------------------------------------------------------- bdHashMap clear + free

struct S_525840
{
    char pad0[0x10];
    void *m_buckets;

    void FUN_5257e0();
    void FUN_525840();
};

void S_525840::FUN_525840()
{
    FUN_5257e0();
    bdMemory::operator delete(m_buckets);
}

void (S_525840::*keep_dw_hm0)() = &S_525840::FUN_525840;

// ---------------------------------------------------------------- bdRandom

void FUN_534a70(void *buffer, const unsigned int size);

class bdRandom
{
public:
    void FUN_525a10(void *buffer, const unsigned int size);
    unsigned int FUN_525a30();
};

void bdRandom::FUN_525a10(void *buffer, const unsigned int size)
{
    FUN_534a70(buffer, size);
}

unsigned int bdRandom::FUN_525a30()
{
    unsigned char bytes[4];
    FUN_534a70(bytes, 4);
    unsigned int result = 0;
    for (unsigned int i = 0; i < 4; ++i)
    {
        result |= bytes[i];
        result <<= 8;
    }
    return result;
}

void (bdRandom::*keep_dw_rn0)(void *, const unsigned int) = &bdRandom::FUN_525a10;
unsigned int (bdRandom::*keep_dw_rn1)() = &bdRandom::FUN_525a30;

// ---------------------------------------------------------------- bdBytePacker::rewindBuffer

bool FUN_525aa0(const void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                const unsigned int rewind)
{
    newOffset = offset;
    if (offset >= bufferSize)
    {
        do
        {
        } while (g_85dea4);
        return false;
    }
    if (offset < rewind)
        return false;
    newOffset = offset - rewind;
    return true;
}

void *keep_dw_bp0 = (void *)&FUN_525aa0;

// ---------------------------------------------------------------- bool / zeroing helpers

struct S_525f30
{
    int m_0;
    int m_4;
    bool m_8;

    bool FUN_525f30() const;
    S_525f30 *FUN_525f40();
};

bool S_525f30::FUN_525f30() const
{
    return m_8;
}

S_525f30 *S_525f30::FUN_525f40()
{
    m_0 = 0;
    m_4 = 0;
    m_8 = false;
    return this;
}

bool (S_525f30::*keep_dw_z0)() const = &S_525f30::FUN_525f30;
S_525f30 *(S_525f30::*keep_dw_z1)() = &S_525f30::FUN_525f40;

// ---------------------------------------------------------------- 526200 wrappers

struct S_526200
{
    void FUN_526200(const int a, const int b, const int c);
    void FUN_5262e0(const int a, const int b);
    void FUN_526300(const int a, const int b);
    void FUN_526320(const int b);
};

void S_526200::FUN_5262e0(const int a, const int b)
{
    FUN_526200(a, b, 1);
}

void S_526200::FUN_526300(const int a, const int b)
{
    FUN_526200(a, b, 2);
}

void S_526200::FUN_526320(const int b)
{
    FUN_526200(0, b, 5);
}

void (S_526200::*keep_dw_w0)(const int, const int) = &S_526200::FUN_5262e0;
void (S_526200::*keep_dw_w1)(const int, const int) = &S_526200::FUN_526300;
void (S_526200::*keep_dw_w2)(const int) = &S_526200::FUN_526320;
