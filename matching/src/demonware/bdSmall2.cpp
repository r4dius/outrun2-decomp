// flags: /O2 /Ob1 /Gy
// More small DemonWare methods without a funcsig (references, task result fields, arrays,
// red-black tree rotations, NAT discovery state, platform time and random), named by address.
#include "matching.h"
#include <stdlib.h>
#include <string.h>

extern "C" __declspec(dllimport) int __stdcall CryptGenRandom(unsigned long prov, unsigned long len, unsigned char *buffer);
extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64 *count);
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long ms);
extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount();

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

inline void *operator new(unsigned int, void *where)
{
    return where;
}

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

    bdReference(const bdReference &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    ~bdReference()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

// ---------------------------------------------------------------- reference assignment

struct bdRefPtr_526a50
{
    bdReferencable *m_ptr;

    void FUN_526a50(bdReferencable *p);
};

void bdRefPtr_526a50::FUN_526a50(bdReferencable *p)
{
    bdReferencable *q = m_ptr;
    if (q && --q->m_refCount == 0)
        delete m_ptr;
    m_ptr = p;
    if (m_ptr)
        ++m_ptr->m_refCount;
}

void (bdRefPtr_526a50::*keep_dw_s2_0)(bdReferencable *) = &bdRefPtr_526a50::FUN_526a50;

// ---------------------------------------------------------------- listener stubs taking a reference by value

struct bdListener_5272f0
{
    bool FUN_5272f0(const int id, bdReference<bdReferencable> ref);
    bool FUN_527e00(bdReference<bdReferencable> ref);
};

bool bdListener_5272f0::FUN_5272f0(const int id, bdReference<bdReferencable> ref)
{
    return true;
}

bool bdListener_5272f0::FUN_527e00(bdReference<bdReferencable> ref)
{
    return false;
}

bool (bdListener_5272f0::*keep_dw_s2_1)(const int, bdReference<bdReferencable>) = &bdListener_5272f0::FUN_5272f0;
bool (bdListener_5272f0::*keep_dw_s2_2)(bdReference<bdReferencable>) = &bdListener_5272f0::FUN_527e00;

// ---------------------------------------------------------------- task result fields

struct Pair_527490
{
    int a;
    int b;
};

struct Quad_5274b0
{
    int a;
    int b;
    int c;
    int d;
};

struct S_527490
{
    int m_0;
    Pair_527490 m_4;
    Quad_5274b0 m_c;
    char m_1c[4];
    bool m_20;
    bool m_21;
    bool m_22;
    bool m_23;

    void FUN_527490(const Pair_527490 &v);
    void FUN_5274b0(const Quad_5274b0 &v);
    bool FUN_5274d0() const;
    void FUN_5274e0(const bool v);
    bool FUN_5274f0() const;
    void FUN_527500(const bool v);
    bool FUN_527510() const;
    void FUN_527520(const bool v);
    void FUN_527530(const bool v);
    bool FUN_527540() const;
};

void S_527490::FUN_527490(const Pair_527490 &v)
{
    m_4 = v;
}

void S_527490::FUN_5274b0(const Quad_5274b0 &v)
{
    m_c = v;
}

bool S_527490::FUN_5274d0() const
{
    return m_20;
}

void S_527490::FUN_5274e0(const bool v)
{
    m_20 = v;
}

bool S_527490::FUN_5274f0() const
{
    return m_22;
}

void S_527490::FUN_527500(const bool v)
{
    m_22 = v;
}

bool S_527490::FUN_527510() const
{
    return m_21;
}

void S_527490::FUN_527520(const bool v)
{
    m_21 = v;
}

void S_527490::FUN_527530(const bool v)
{
    m_23 = v;
}

bool S_527490::FUN_527540() const
{
    return m_23;
}

void (S_527490::*keep_dw_s2_3)(const Pair_527490 &) = &S_527490::FUN_527490;
void (S_527490::*keep_dw_s2_4)(const Quad_5274b0 &) = &S_527490::FUN_5274b0;
bool (S_527490::*keep_dw_s2_5)() const = &S_527490::FUN_5274d0;
void (S_527490::*keep_dw_s2_6)(const bool) = &S_527490::FUN_5274e0;
bool (S_527490::*keep_dw_s2_7)() const = &S_527490::FUN_5274f0;
void (S_527490::*keep_dw_s2_8)(const bool) = &S_527490::FUN_527500;
bool (S_527490::*keep_dw_s2_9)() const = &S_527490::FUN_527510;
void (S_527490::*keep_dw_s2_10)(const bool) = &S_527490::FUN_527520;
void (S_527490::*keep_dw_s2_11)(const bool) = &S_527490::FUN_527530;
bool (S_527490::*keep_dw_s2_12)() const = &S_527490::FUN_527540;

// ---------------------------------------------------------------- misc setters

struct S_527b90
{
    char pad0[0x10];
    unsigned __int64 m_10;

    void FUN_527b90(const unsigned __int64 v);
};

void S_527b90::FUN_527b90(const unsigned __int64 v)
{
    if (m_10 != v)
        m_10 = v;
}

void (S_527b90::*keep_dw_s2_19)(const unsigned __int64) = &S_527b90::FUN_527b90;

extern void *g_85decc;

void FUN_528150()
{
    if (g_85decc)
    {
        delete (bdReferencable *)g_85decc;
        g_85decc = 0;
    }
}

void *keep_dw_s2_20 = (void *)&FUN_528150;

struct bdRefArray_5281f0
{
    void FUN_5281f0(bdReference<bdReferencable> *dst, const bdReference<bdReferencable> *src, const unsigned int n);
};

void bdRefArray_5281f0::FUN_5281f0(bdReference<bdReferencable> *dst, const bdReference<bdReferencable> *src,
                                    const unsigned int n)
{
    for (unsigned int i = 0; i < n; ++i)
        new (&dst[i]) bdReference<bdReferencable>(src[i]);
}

void (bdRefArray_5281f0::*keep_dw_s2_21)(bdReference<bdReferencable> *, const bdReference<bdReferencable> *,
                                         const unsigned int) = &bdRefArray_5281f0::FUN_5281f0;

// ---------------------------------------------------------------- arrays

struct RefObj_437a00;

struct bdRefArrayHolder_52a210
{
    RefObj_437a00 **m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_437a00(RefObj_437a00 **objs, unsigned int count);
    void FUN_52a210();

    void clear()
    {
        FUN_437a00(m_data, m_size);
        bdMemory::operator delete(m_data);
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
    }
};

void bdRefArrayHolder_52a210::FUN_52a210()
{
    FUN_437a00(m_data, m_size);
    bdMemory::operator delete(m_data);
    m_data = 0;
    m_size = 0;
    m_capacity = 0;
}

struct S_52a7d0
{
    char pad0[8];
    bdRefArrayHolder_52a210 m_8;

    void FUN_52a7d0();
};

void S_52a7d0::FUN_52a7d0()
{
    m_8.clear();
}

struct S_52aa20_inner
{
    bool FUN_52a9b0(const int v);
};

struct S_52aa20
{
    char pad0[8];
    S_52aa20_inner m_8;

    bool FUN_52aa20(const int v);
};

bool S_52aa20::FUN_52aa20(const int v)
{
    return m_8.FUN_52a9b0(v);
}

struct bdPodArray_530410
{
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;
};

struct S_530410
{
    char pad0[8];
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_530410();
};

void S_530410::FUN_530410()
{
    bdMemory::operator delete(m_data);
    m_data = 0;
    m_size = 0;
    m_capacity = 0;
}

struct S_530450
{
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_530450();
};

void S_530450::FUN_530450()
{
    bdMemory::operator delete(m_data);
    m_data = 0;
    m_size = 0;
    m_capacity = 0;
}

void (bdRefArrayHolder_52a210::*keep_dw_s2_22)() = &bdRefArrayHolder_52a210::FUN_52a210;
void (S_52a7d0::*keep_dw_s2_23)() = &S_52a7d0::FUN_52a7d0;
bool (S_52aa20::*keep_dw_s2_24)(const int) = &S_52aa20::FUN_52aa20;
void (S_530410::*keep_dw_s2_25)() = &S_530410::FUN_530410;
void (S_530450::*keep_dw_s2_26)() = &S_530450::FUN_530450;

// hash map destructors: clear, then free the bucket array
struct S_52edd0
{
    char pad0[0x10];
    void *m_buckets;

    void FUN_52eab0();
    void FUN_52edd0();
    void FUN_52fcd0();
    void FUN_530430();
    void FUN_531b50();
    void FUN_531ef0();
};

void S_52edd0::FUN_52edd0()
{
    FUN_52eab0();
    bdMemory::operator delete(m_buckets);
}

void S_52edd0::FUN_530430()
{
    FUN_52fcd0();
    bdMemory::operator delete(m_buckets);
}

void S_52edd0::FUN_531ef0()
{
    FUN_531b50();
    bdMemory::operator delete(m_buckets);
}

void (S_52edd0::*keep_dw_s2_27)() = &S_52edd0::FUN_52edd0;
void (S_52edd0::*keep_dw_s2_28)() = &S_52edd0::FUN_530430;
void (S_52edd0::*keep_dw_s2_29)() = &S_52edd0::FUN_531ef0;

// tiny constructors (task managers keep the remote task manager)
struct S_52aba0
{
    int m_0;
    int m_4;

    S_52aba0 *FUN_52aba0(const int a);
    S_52aba0 *FUN_52b200(const int a);
    S_52aba0 *FUN_52e2b0(const int a);
};

S_52aba0 *S_52aba0::FUN_52aba0(const int a)
{
    m_4 = a;
    return this;
}

S_52aba0 *S_52aba0::FUN_52b200(const int a)
{
    m_0 = a;
    m_4 = 0;
    return this;
}

S_52aba0 *S_52aba0::FUN_52e2b0(const int a)
{
    m_0 = 0;
    m_4 = a;
    return this;
}

S_52aba0 *(S_52aba0::*keep_dw_s2_30)(const int) = &S_52aba0::FUN_52aba0;
S_52aba0 *(S_52aba0::*keep_dw_s2_31)(const int) = &S_52aba0::FUN_52b200;
S_52aba0 *(S_52aba0::*keep_dw_s2_32)(const int) = &S_52aba0::FUN_52e2b0;

struct S_52c290
{
    char pad0[0x4c];
    int m_4c;
    char pad50[0xa8 - 0x50];
    int m_a8;
    int m_ac;
    int m_b0;
    bool m_b4;

    void FUN_52c290(const int a, const int b);
    int FUN_52c360() const;
};

void S_52c290::FUN_52c290(const int a, const int b)
{
    m_b0 = a;
    m_a8 = b;
    m_b4 = false;
}

int S_52c290::FUN_52c360() const
{
    return m_4c;
}

void (S_52c290::*keep_dw_s2_33)(const int, const int) = &S_52c290::FUN_52c290;
int (S_52c290::*keep_dw_s2_34)() const = &S_52c290::FUN_52c360;

// ---------------------------------------------------------------- bdRedBlackTree rotations

struct bdRBNode
{
    int m_key;
    bdRBNode *m_left;
    bdRBNode *m_right;
};

struct bdRBTree
{
    bdRBNode *m_root;

    void FUN_52fc10(bdRBNode *&node);
    void FUN_52fc40(bdRBNode *&node);
};

void bdRBTree::FUN_52fc10(bdRBNode *&node)
{
    bdRBNode *child = node->m_left;
    node->m_left = child->m_right;
    child->m_right = node;
    if (node == m_root)
        m_root = child;
    node = child;
}

void bdRBTree::FUN_52fc40(bdRBNode *&node)
{
    bdRBNode *child = node->m_right;
    node->m_right = child->m_left;
    child->m_left = node;
    if (node == m_root)
        m_root = child;
    node = child;
}

void (bdRBTree::*keep_dw_s2_35)(bdRBNode *&) = &bdRBTree::FUN_52fc10;
void (bdRBTree::*keep_dw_s2_36)(bdRBNode *&) = &bdRBTree::FUN_52fc40;

// ---------------------------------------------------------------- flags

struct S_5319b0
{
    char pad0[0x38];
    bool m_38;

    void FUN_5319b0(const int unused);
    void FUN_5319c0(const int unused);
};

void S_5319b0::FUN_5319b0(const int unused)
{
    m_38 = false;
}

void S_5319b0::FUN_5319c0(const int unused)
{
    m_38 = true;
}

void (S_5319b0::*keep_dw_s2_37)(const int) = &S_5319b0::FUN_5319b0;
void (S_5319b0::*keep_dw_s2_38)(const int) = &S_5319b0::FUN_5319c0;

// ---------------------------------------------------------------- bdFastArray<T *>

struct bdPtrArray_534090
{
    void **m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    bdPtrArray_534090 *FUN_534080();
    void FUN_567c10(const unsigned int n);
    void FUN_534090(void *const value);

    void pushBack(void *const value)
    {
        if (m_size == m_capacity)
            FUN_567c10(1);
        m_data[m_size] = value;
        m_size++;
    }
};

bdPtrArray_534090 *bdPtrArray_534090::FUN_534080()
{
    m_data = 0;
    m_capacity = 0;
    m_size = 0;
    return this;
}

void bdPtrArray_534090::FUN_534090(void *const value)
{
    if (m_size == m_capacity)
        FUN_567c10(1);
    m_data[m_size] = value;
    m_size++;
}

struct S_55aab0_inner
{
    bool FUN_5340c0(void *const value);
};

struct S_55aab0
{
    char pad0[0x50];
    bdPtrArray_534090 m_50;
    char pad5c[4];
    int m_60;

    void FUN_55aab0(void *const value);
    bool FUN_55abe0(void *const value);
    int FUN_55a930() const;
    int FUN_55a960();
    void FUN_55a970();
    void FUN_55a980();
};

void S_55aab0::FUN_55aab0(void *const value)
{
    m_50.pushBack(value);
}

bool S_55aab0::FUN_55abe0(void *const value)
{
    return ((S_55aab0_inner *)&m_50)->FUN_5340c0(value);
}

int S_55aab0::FUN_55a930() const
{
    return m_60;
}

int S_55aab0::FUN_55a960()
{
    return m_60 = 1;
}

void S_55aab0::FUN_55a970()
{
    m_60 = 3;
}

void S_55aab0::FUN_55a980()
{
    m_60 = 4;
}

bdPtrArray_534090 *(bdPtrArray_534090::*keep_dw_s2_39)() = &bdPtrArray_534090::FUN_534080;
void (bdPtrArray_534090::*keep_dw_s2_40)(void *const) = &bdPtrArray_534090::FUN_534090;
void (S_55aab0::*keep_dw_s2_41)(void *const) = &S_55aab0::FUN_55aab0;
bool (S_55aab0::*keep_dw_s2_42)(void *const) = &S_55aab0::FUN_55abe0;
int (S_55aab0::*keep_dw_s2_43)() const = &S_55aab0::FUN_55a930;
int (S_55aab0::*keep_dw_s2_44)() = &S_55aab0::FUN_55a960;
void (S_55aab0::*keep_dw_s2_45)() = &S_55aab0::FUN_55a970;
void (S_55aab0::*keep_dw_s2_46)() = &S_55aab0::FUN_55a980;

// ---------------------------------------------------------------- bdGetHostByName

unsigned int FUN_5349b0(const char *name, void *addrs, const unsigned int maxAddrs);

class bdInetAddr4
{
public:
    unsigned int m_addr;

    bdInetAddr4(const bdInetAddr4 &other) : m_addr(other.m_addr)
    {
    }
};

struct bdGetHostByName_534240
{
    char pad0[0x18];
    int m_status;
    char pad1c[0x24 - 0x1c];
    bdInetAddr4 m_addrs[4];
    unsigned int m_numAddrs;

    bdInetAddr4 FUN_534240(const unsigned int i) const;
    int FUN_534260(const char *name);
};

bdInetAddr4 bdGetHostByName_534240::FUN_534240(const unsigned int i) const
{
    return m_addrs[i];
}

int bdGetHostByName_534240::FUN_534260(const char *name)
{
    m_numAddrs = FUN_5349b0(name, m_addrs, 4);
    m_status = m_numAddrs > 0 ? 0 : 2;
    return 0;
}

bdInetAddr4 (bdGetHostByName_534240::*keep_dw_s2_47)(const unsigned int) const = &bdGetHostByName_534240::FUN_534240;
int (bdGetHostByName_534240::*keep_dw_s2_48)(const char *) = &bdGetHostByName_534240::FUN_534260;

// ---------------------------------------------------------------- bdAddrHandle-like (reference + flag)

class bdCommonAddr : public bdReferencable
{
public:
    bool FUN_524580(const bdCommonAddr &other) const;
};

struct S_5343c0
{
    bdCommonAddr *m_addr;
    bool m_4;

    bool FUN_5343c0(const S_5343c0 &other) const;
    S_5343c0 *FUN_5343f0(bdReference<bdCommonAddr> addr, const bool flag);
};

bool S_5343c0::FUN_5343c0(const S_5343c0 &other) const
{
    if (m_addr->FUN_524580(*other.m_addr) && m_4 == other.m_4)
        return true;
    return false;
}

S_5343c0 *S_5343c0::FUN_5343f0(bdReference<bdCommonAddr> addr, const bool flag)
{
    m_addr = addr.m_ptr;
    if (m_addr)
        ++m_addr->m_refCount;
    m_4 = flag;
    return this;
}

bool (S_5343c0::*keep_dw_s2_49)(const S_5343c0 &) const = &S_5343c0::FUN_5343c0;
S_5343c0 *(S_5343c0::*keep_dw_s2_50)(bdReference<bdCommonAddr>, const bool) = &S_5343c0::FUN_5343f0;

struct S_5344c0
{
    char pad0[0xd];
    bool m_d;
    bool m_e;
    char padf;
    bool m_10;
    bool m_11;

    bool FUN_5344c0() const;
    bool FUN_5344d0() const;
    bool FUN_5344e0() const;
    bool FUN_5344f0() const;
};

bool S_5344c0::FUN_5344c0() const
{
    return m_d;
}

bool S_5344c0::FUN_5344d0() const
{
    return m_e;
}

bool S_5344c0::FUN_5344e0() const
{
    return m_10;
}

bool S_5344c0::FUN_5344f0() const
{
    return m_11;
}

bool (S_5344c0::*keep_dw_s2_51)() const = &S_5344c0::FUN_5344c0;
bool (S_5344c0::*keep_dw_s2_52)() const = &S_5344c0::FUN_5344d0;
bool (S_5344c0::*keep_dw_s2_53)() const = &S_5344c0::FUN_5344e0;
bool (S_5344c0::*keep_dw_s2_54)() const = &S_5344c0::FUN_5344f0;

// ---------------------------------------------------------------- bdPlatform (in_addr, random, timing)

class bdInAddr
{
public:
    unsigned int m_addr;

    bdInAddr *FUN_534a20();
};

bdInAddr *bdInAddr::FUN_534a20()
{
    m_addr = 0xff00ff00;
    return this;
}

bdInAddr *(bdInAddr::*keep_dw_s2_55)() = &bdInAddr::FUN_534a20;

extern unsigned long g_85ded8;

void FUN_534a70(void *buffer, const unsigned int size)
{
    CryptGenRandom(g_85ded8, size, (unsigned char *)buffer);
}

unsigned __int64 FUN_534a90()
{
    __int64 count;
    QueryPerformanceCounter(&count);
    return count;
}

void FUN_534af0(const unsigned int ms)
{
    Sleep(ms);
}

unsigned long FUN_534b00()
{
    return GetTickCount();
}

unsigned __int64 FUN_534b10(const unsigned int start, const unsigned int end)
{
    unsigned __int64 e = end;
    if (e < start)
        e += 0xffffffff;
    return (e - start) / 1000;
}

void *keep_dw_s2_56 = (void *)&FUN_534a70;
void *keep_dw_s2_57 = (void *)&FUN_534a90;
void *keep_dw_s2_58 = (void *)&FUN_534af0;
void *keep_dw_s2_59 = (void *)&FUN_534b00;
void *keep_dw_s2_60 = (void *)&FUN_534b10;

// ---------------------------------------------------------------- NAT type / IP discovery state

struct bdNATTypeDiscoveryClient_534c40
{
    char pad0[0x2c];
    bool m_2c;
    char pad2d[3];
    int m_state;

    bool FUN_534c40() const;
    bool FUN_534c50() const;
};

bool bdNATTypeDiscoveryClient_534c40::FUN_534c40() const
{
    return m_state != 4;
}

bool bdNATTypeDiscoveryClient_534c40::FUN_534c50() const
{
    return m_2c;
}

struct bdIPDiscoveryClient_535770
{
    char pad0[0x1c];
    bool m_1c;
    unsigned char m_1d;

    bool FUN_535770() const;
    bool FUN_535790() const;
};

bool bdIPDiscoveryClient_535770::FUN_535770() const
{
    return !m_1c && m_1d < 5;
}

bool bdIPDiscoveryClient_535770::FUN_535790() const
{
    return m_1c;
}

bool (bdNATTypeDiscoveryClient_534c40::*keep_dw_s2_61)() const = &bdNATTypeDiscoveryClient_534c40::FUN_534c40;
bool (bdNATTypeDiscoveryClient_534c40::*keep_dw_s2_62)() const = &bdNATTypeDiscoveryClient_534c40::FUN_534c50;
bool (bdIPDiscoveryClient_535770::*keep_dw_s2_63)() const = &bdIPDiscoveryClient_535770::FUN_535770;
bool (bdIPDiscoveryClient_535770::*keep_dw_s2_64)() const = &bdIPDiscoveryClient_535770::FUN_535790;

// ---------------------------------------------------------------- packets

class bdInetAddr
{
public:
    unsigned int m_addr;

    void FUN_524cf0();
};

class bdAddr
{
public:
    bdInetAddr m_address;
    unsigned short m_port;

    bdAddr *FUN_524e80();
};

struct bdNATTypeDiscoveryPacket
{
    unsigned char m_type;
    unsigned short m_protocolVersion;
    unsigned int m_testType;

    bdNATTypeDiscoveryPacket *FUN_535ba0(const unsigned int testType);
};

bdNATTypeDiscoveryPacket *bdNATTypeDiscoveryPacket::FUN_535ba0(const unsigned int testType)
{
    m_type = 0x14;
    m_protocolVersion = 1;
    m_testType = testType;
    return this;
}

struct bdIPDiscoveryPacket
{
    unsigned char m_type;
    unsigned short m_protocolVersion;

    bdIPDiscoveryPacket *FUN_535e50();
};

bdIPDiscoveryPacket *bdIPDiscoveryPacket::FUN_535e50()
{
    m_type = 0x1e;
    m_protocolVersion = 1;
    return this;
}

struct bdPacketReply_535cd0
{
    int m_0;
    bdAddr m_4;
    int m_c;

    void *FUN_535cd0();
    void *FUN_535ef0();
    bdPacketReply_535cd0 *FUN_535f00();
    void FUN_5358c0();
};

void *bdPacketReply_535cd0::FUN_535cd0()
{
    return &m_c;
}

void *bdPacketReply_535cd0::FUN_535ef0()
{
    return &m_4;
}

bdPacketReply_535cd0 *bdPacketReply_535cd0::FUN_535f00()
{
    m_4.FUN_524e80();
    return this;
}

void bdPacketReply_535cd0::FUN_5358c0()
{
    m_4.m_address.FUN_524cf0();
}

bdNATTypeDiscoveryPacket *(bdNATTypeDiscoveryPacket::*keep_dw_s2_65)(const unsigned int) = &bdNATTypeDiscoveryPacket::FUN_535ba0;
bdIPDiscoveryPacket *(bdIPDiscoveryPacket::*keep_dw_s2_66)() = &bdIPDiscoveryPacket::FUN_535e50;
void *(bdPacketReply_535cd0::*keep_dw_s2_67)() = &bdPacketReply_535cd0::FUN_535cd0;
void *(bdPacketReply_535cd0::*keep_dw_s2_68)() = &bdPacketReply_535cd0::FUN_535ef0;
bdPacketReply_535cd0 *(bdPacketReply_535cd0::*keep_dw_s2_69)() = &bdPacketReply_535cd0::FUN_535f00;
void (bdPacketReply_535cd0::*keep_dw_s2_70)() = &bdPacketReply_535cd0::FUN_5358c0;

// ---------------------------------------------------------------- zeroed free

void FUN_55a210(void *p)
{
    if (p)
    {
        memset(p, 0, 0x60);
        free(p);
    }
}

void *keep_dw_s2_71 = (void *)&FUN_55a210;
