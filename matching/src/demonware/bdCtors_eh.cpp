// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare constructors and destructors with unwind states (members holding addresses and
// counted references).
#include "matching.h"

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

    bdReference() : m_ptr(0)
    {
    }
    bdReference(const bdReference &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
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

struct I_524cf0
{
    unsigned int m_addr;

    ~I_524cf0();
};

struct A_524e80
{
    I_524cf0 m_address;
    unsigned short m_port;

    A_524e80();
    A_524e80(const A_524e80 &other);

    unsigned int FUN_525050() const;
    bool FUN_524f00(const A_524e80 &other) const;
};

// ---------------------------------------------------------------- reference + address

struct C_56df10
{
    C_56df10();
    ~C_56df10();

    bdReference<bdReferencable> m_ref;
    A_524e80 m_addr;
};

C_56df10::C_56df10()
{
}

C_56df10::~C_56df10()
{
}

// ---------------------------------------------------------------- two addresses

struct C_535ce0
{
    C_535ce0();
    ~C_535ce0();

    int m_0;
    A_524e80 m_a;
    A_524e80 m_b;
};

C_535ce0::C_535ce0()
{
}

C_535ce0::~C_535ce0()
{
}

struct C_56f240
{
    C_56f240();
    C_56f240(const unsigned char &type, const int value, const A_524e80 &a, const A_524e80 &b);
    ~C_56f240()
    {
    }

    unsigned char m_type;
    char pad1;
    unsigned short m_version;
    char pad4[0x10 - 4];
    int m_value;
    A_524e80 m_a;
    A_524e80 m_b;
};

C_56f240::C_56f240()
{
}

#pragma inline_depth(0)

void matching_dtor_dw_56f240(C_56f240 *p)
{
    p->C_56f240::~C_56f240();
}

#pragma inline_depth()

C_56f240::C_56f240(const unsigned char &type, const int value, const A_524e80 &a, const A_524e80 &b)
    : m_type(type), m_version(2), m_value(value), m_a(a), m_b(b)
{
}

// ---------------------------------------------------------------- reference + timer + flags

struct M_5664b0
{
    unsigned int m_start;

    M_5664b0();
    void FUN_566480();
};

struct C_5617d0
{
    C_5617d0();
    C_5617d0(bdReference<bdReferencable> ref);

    bdReference<bdReferencable> m_ref;
    M_5664b0 m_timer;
    bool m_8;
    bool m_9;
    bool m_a;
};

C_5617d0::C_5617d0(bdReference<bdReferencable> ref) : m_ref(ref), m_8(false), m_9(false), m_a(false)
{
}

C_5617d0::C_5617d0() : m_8(false), m_9(false), m_a(false)
{
}

void *matching_new_dw_56df10()
{
    return new C_56df10;
}

void *matching_new_dw_535ce0()
{
    return new C_535ce0;
}

void matching_delete_dw_535ce0(C_535ce0 *p)
{
    p->~C_535ce0();
}

void *matching_new_dw_56f240()
{
    return new C_56f240;
}

void *matching_new_dw_5617d0()
{
    return new C_5617d0;
}

void matching_delete_dw_56f240(C_56f240 *p)
{
    p->~C_56f240();
}

// ---------------------------------------------------------------- destructors with address members

struct D_5358d0
{
    virtual ~D_5358d0();
    static void operator delete(void *p);

    int m_4;
    int m_8;
    A_524e80 m_a;
    A_524e80 m_b;
};

D_5358d0::~D_5358d0()
{
}

struct D_564d20
{
    D_564d20(const int type);
    virtual ~D_564d20();
    static void operator delete(void *p);

    int m_refCount;
    int m_type;
    int m_c;
};

struct bdBlockList_564f30
{
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    void FUN_564db0();
    ~bdBlockList_564f30()
    {
        FUN_564db0();
    }
};

struct D_5651b0 : D_564d20
{
    virtual ~D_5651b0();
    static void operator delete(void *p);

    int m_10;
    unsigned short m_14;
    bdBlockList_564f30 m_blocks;
};

D_5651b0::~D_5651b0()
{
}

// ---------------------------------------------------------------- byte buffer object

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

struct C_627ff8
{
    C_627ff8() : m_refCount(0)
    {
    }
    virtual ~C_627ff8();
    static void operator delete(void *p);

    int m_refCount;
};

struct C_52f380 : C_627ff8
{
    C_52f380(const unsigned int size);
    virtual ~C_52f380();
    static void operator delete(void *p);

    unsigned int m_size;
    void *m_data;
};

C_52f380::C_52f380(const unsigned int size) : m_size(size), m_data(bdMemory::operator new(size))
{
}

void *matching_new_dw_52f380(unsigned int size)
{
    return new C_52f380(size);
}

// ---------------------------------------------------------------- task result creator with an inline constructor

struct D_52f080 : C_627ff8
{
    D_52f080(const unsigned char type);
    virtual ~D_52f080();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    unsigned char m_type;
    char pad9[0x20 - 9];
};

struct T_529ab0 : D_52f080
{
    T_529ab0() : D_52f080(0x1d)
    {
    }
    virtual ~T_529ab0();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    int m_20;
    int m_24;
};

struct bdCreator_529a50
{
    void *FUN_529a50();
};

void *bdCreator_529a50::FUN_529a50()
{
    return new T_529ab0;
}

void *(bdCreator_529a50::*keep_dw_ce0)() = &bdCreator_529a50::FUN_529a50;

// ---------------------------------------------------------------- hand a counted reference over, then drop it

template <class T>
class bdRefCounted
{
public:
    T *m_ptr;

    bdRefCounted(const bdRefCounted &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    ~bdRefCounted()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct S_564b70
{
    void FUN_564b70(bdRefCounted<bdReferencable> ref);
};

struct S_562350
{
    char pad0[0x218];
    bdRefCounted<bdReferencable> m_218;

    void FUN_562350(S_564b70 *target);
};

void S_562350::FUN_562350(S_564b70 *target)
{
    if (m_218.m_ptr)
    {
        target->FUN_564b70(m_218);
        bdReferencable *p = m_218.m_ptr;
        if (p && --p->m_refCount == 0)
            delete m_218.m_ptr;
        m_218.m_ptr = 0;
    }
}

void (S_562350::*keep_dw_ce1)(S_564b70 *) = &S_562350::FUN_562350;

// ---------------------------------------------------------------- reliable receive window

struct R_562260
{
    void *m_ptr;

    R_562260();
    ~R_562260();
};

class bdSequenceNumber
{
public:
    bdSequenceNumber(const int value);

    int m_value;
};

struct C_562260
{
    C_562260();

    bdSequenceNumber m_0;
    bdSequenceNumber m_4;
    bdSequenceNumber m_8;
    R_562260 m_window[128];
    bool m_20c;
    unsigned int m_210;
    int m_214;
    int m_218;
};

C_562260::C_562260() : m_0(-1), m_4(-1), m_8(-1)
{
    m_20c = false;
    m_214 = 0;
    m_210 = 0x5dc;
    m_218 = 0;
}

void *matching_new_dw_562260()
{
    return new C_562260;
}

// ---------------------------------------------------------------- byte buffer object destructor

struct D_529d50 : C_627ff8
{
    virtual ~D_529d50();
    static void operator delete(void *p);

    unsigned int m_size;
    void *m_data;
};

D_529d50::~D_529d50()
{
    if (m_data)
        bdMemory::operator delete(m_data);
}

// ---------------------------------------------------------------- thread owner destructor

struct C_565b90
{
    C_565b90();
    virtual ~C_565b90();
    static void operator delete(void *p);

    bool m_4;
};

struct bdThread_534170
{
    void FUN_565cd0();
    void FUN_565d00();
};

struct E_534a20
{
    int m_0;

    E_534a20();
};

struct Thread_565c10 : bdMemory
{
    Thread_565c10(void *arg, int priority, unsigned int stackSize);

    int m_data[6];
};

struct Z_565b80
{
    __int64 m_start;
    __int64 m_elapsed;

    Z_565b80();
    void FUN_565b20();
};

struct D_534340 : C_565b90
{
    D_534340();
    virtual ~D_534340();
    static void operator delete(void *p);

    Z_565b80 m_timer;
    int m_18;
    bdThread_534170 *m_thread;
    int m_20;
    E_534a20 m_sockets[4];
    int m_34;
};

D_534340::D_534340() : m_20(0), m_34(0)
{
    m_timer.FUN_565b20();
    m_thread = (bdThread_534170 *)new Thread_565c10(this, 0, 0);
}

D_534340::~D_534340()
{
    m_thread->FUN_565cd0();
    m_thread->FUN_565d00();
}

// ---------------------------------------------------------------- task result holding a reference

struct B_529d70 : D_52f080
{
    virtual ~B_529d70()
    {
    }
    static void operator delete(void *p);

    char pad20[0xc0 - 0x20];
};

struct D_529da0 : B_529d70
{
    virtual ~D_529da0();
    static void operator delete(void *p);

    R_562260 m_ref;
};

D_529da0::~D_529da0()
{
}

// ---------------------------------------------------------------- queue a counted reference

struct bdDataChunkList_5634f0
{
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    void FUN_562ac0(void *const pos, const bdRefCounted<bdReferencable> &data);
};

struct bdReliableSendWindow_5634f0
{
    char pad0[8];
    bdDataChunkList_5634f0 m_list;

    void FUN_5634f0(bdRefCounted<bdReferencable> chunk);
};

void bdReliableSendWindow_5634f0::FUN_5634f0(bdRefCounted<bdReferencable> chunk)
{
    m_list.FUN_562ac0(m_list.m_tail, chunk);
}

void (bdReliableSendWindow_5634f0::*keep_dw_ce2)(bdRefCounted<bdReferencable>) = &bdReliableSendWindow_5634f0::FUN_5634f0;

// ---------------------------------------------------------------- chunk with a security id

struct Addr_5240c0
{
    Addr_5240c0();

    unsigned char m_id[8];
};

struct RefZ_563610
{
    void *m_ptr;

    RefZ_563610() : m_ptr(0)
    {
    }
};

struct C_563610 : D_564d20
{
    C_563610();
    C_563610(const int a, const int b);
    virtual ~C_563610();
    static void operator delete(void *p);

    int m_10;
    int m_14;
    Addr_5240c0 m_id;
    int m_20;
    RefZ_563610 m_24;
    int m_28;
};

C_563610::C_563610() : D_564d20(3), m_10(0), m_14(0), m_20(0), m_28(0)
{
}

C_563610::C_563610(const int a, const int b) : D_564d20(3), m_10(a), m_14(0), m_28(b)
{
}

void matching_delete_dw_56df10(C_56df10 *p)
{
    p->~C_56df10();
}

// ---------------------------------------------------------------- reference + reference holder destructor

struct C_5319d0
{
    ~C_5319d0();

    bdReference<bdReferencable> m_ref;
    R_562260 m_other;
};

C_5319d0::~C_5319d0()
{
}

void matching_delete_dw_5319d0(C_5319d0 *p)
{
    p->~C_5319d0();
}

// ---------------------------------------------------------------- bdCommonAddr-like constructor

struct bdAddrArray_524810
{
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    bdAddrArray_524810() : m_data(0), m_capacity(0), m_size(0)
    {
    }
    ~bdAddrArray_524810();
};

struct C_524810 : C_627ff8
{
    C_524810();
    virtual ~C_524810();
    static void operator delete(void *p);

    bdAddrArray_524810 m_localAddrs;
    A_524e80 m_publicAddr;
    int m_1c;
    bool m_20;
    int m_24;
};

C_524810::C_524810() : m_1c(0), m_20(false), m_24(1)
{
}

void *matching_new_dw_524810()
{
    return new C_524810;
}

// ---------------------------------------------------------------- connection with two references and statistics

struct S_55e430
{
    S_55e430();

    int m_data[16];
};

struct C_55aae0 : C_627ff8
{
    C_55aae0();
    C_55aae0(bdReference<bdReferencable> ref);
    virtual ~C_55aae0();
    static void operator delete(void *p);

    bdReference<bdReferencable> m_8;
    bdReference<bdReferencable> m_c;
    S_55e430 m_stats;
    int m_50;
    int m_54;
    int m_58;
    int m_5c;
    int m_60;
};

C_55aae0::C_55aae0() : m_50(0), m_54(0), m_58(0), m_5c(0), m_60(0)
{
}

C_55aae0::C_55aae0(bdReference<bdReferencable> ref) : m_8(ref), m_50(0), m_54(0), m_58(0), m_5c(0), m_60(0)
{
}

void *matching_new_dw_55aae0()
{
    return new C_55aae0;
}

// ---------------------------------------------------------------- task result owning a buffer

struct D_52f960
{
    virtual ~D_52f960();
    static void operator delete(void *p);
};

struct D_52c2b0 : D_52f960
{
    virtual ~D_52c2b0();
    static void operator delete(void *p);

    char pad4[0xb0 - 4];
    void *m_buffer;
    bool m_ownsBuffer;
};

D_52c2b0::~D_52c2b0()
{
    if (m_ownsBuffer && m_buffer)
        bdMemory::operator delete(m_buffer);
}

// ---------------------------------------------------------------- pass a counted reference on by value

struct S_528180
{
    bool FUN_52f0a0(bdRefCounted<bdReferencable> ref);
    bool FUN_528180(bdRefCounted<bdReferencable> ref);
};

bool S_528180::FUN_528180(bdRefCounted<bdReferencable> ref)
{
    return FUN_52f0a0(ref);
}

bool (S_528180::*keep_dw_ce3)(bdRefCounted<bdReferencable>) = &S_528180::FUN_528180;

// ---------------------------------------------------------------- bdCryptoUtils 3DES helpers

class bdCypher3Des
{
public:
    bdCypher3Des();
    virtual ~bdCypher3Des();
    bool encrypt(const unsigned char *key, const unsigned int keyLength, const unsigned char *iv,
                 const unsigned char *plainText, unsigned char *cypherText, unsigned int &length);
    bool decrypt(const unsigned char *key, const unsigned int keyLength, const unsigned char *iv,
                 const unsigned char *cypherText, unsigned char *plainText, unsigned int &length);
};

void FUN_5652e0(const unsigned char *key, const unsigned char *iv, const unsigned char *in, unsigned char *out,
                const unsigned int length)
{
    bdCypher3Des cypher;
    unsigned int size = length;
    cypher.encrypt(key, 0x18, iv, in, out, size);
}

void FUN_565360(const unsigned char *key, const unsigned char *iv, const unsigned char *in, unsigned char *out,
                const unsigned int length)
{
    bdCypher3Des cypher;
    unsigned int size = length;
    cypher.decrypt(key, 0x18, iv, in, out, size);
}

void *keep_dw_ce4 = (void *)&FUN_5652e0;
void *keep_dw_ce5 = (void *)&FUN_565360;

// ---------------------------------------------------------------- bind to a port on any address

struct I_565e90
{
    unsigned int m_addr;

    ~I_565e90();
    static I_565e90 FUN_524da0();
};

struct A_565e90
{
    I_565e90 m_address;
    unsigned short m_port;

    A_565e90(const I_565e90 &address, const unsigned short port);
};

struct bdSocket_565e90
{
    virtual void v0();
    virtual void v1();
    virtual int bind(const A_565e90 &addr);

    int FUN_565e90(const unsigned short port);
};

int bdSocket_565e90::FUN_565e90(const unsigned short port)
{
    A_565e90 addr(I_565e90::FUN_524da0(), port);
    return bind(addr);
}

int (bdSocket_565e90::*keep_dw_ce6)(const unsigned short) = &bdSocket_565e90::FUN_565e90;

// ---------------------------------------------------------------- chunk destructors releasing a reference

class bdRefObj
{
public:
    virtual ~bdRefObj();
    int m_refCount;

    int releaseRef()
    {
        return --m_refCount;
    }
};

template <class T>
class bdRefR
{
public:
    T *m_ptr;

    bdRefR() : m_ptr(0)
    {
    }
    ~bdRefR()
    {
        T *p = m_ptr;
        if (p && p->releaseRef() == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct D_563350 : D_564d20
{
    virtual ~D_563350();
    static void operator delete(void *p);

    bdRefR<bdRefObj> m_data;
};

D_563350::~D_563350()
{
}

struct D_563760 : D_564d20
{
    virtual ~D_563760();
    static void operator delete(void *p);

    char pad10[0x24 - 0x10];
    bdRefR<bdRefObj> m_data;
};

D_563760::~D_563760()
{
}

struct Q_564c60
{
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    ~Q_564c60();
};

struct D_564c60
{
    virtual ~D_564c60();
    static void operator delete(void *p);

    Q_564c60 m_chunks;
    int m_10;
    bdRefR<bdRefObj> m_data;
};

D_564c60::~D_564c60()
{
}

// ---------------------------------------------------------------- array + reference holder destructor

struct C_568580
{
    ~C_568580();

    struct Array
    {
        void *m_data;
        unsigned int m_capacity;
        unsigned int m_size;

        ~Array()
        {
            bdMemory::operator delete(m_data);
            m_data = 0;
            m_size = 0;
            m_capacity = 0;
        }
    } m_array;
    bdRefR<bdRefObj> m_ref;
};

C_568580::~C_568580()
{
}

void matching_delete_dw_568580(C_568580 *p)
{
    p->~C_568580();
}

// ---------------------------------------------------------------- task result creators with an inline constructor

struct T_529d70 : D_52f080
{
    T_529d70();
    virtual ~T_529d70();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    char pad20[0xc0 - 0x20];
};

struct D_529da0x : T_529d70
{
    D_529da0x()
    {
    }
    virtual ~D_529da0x();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    bdRefR<bdRefObj> m_ref;
    int m_c4;
};

struct T_52a050 : D_52f080
{
    T_52a050();
    virtual ~T_52a050();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    char pad20[0xc0 - 0x20];
};

struct D_52a050x : T_52a050
{
    D_52a050x()
    {
    }
    virtual ~D_52a050x();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    bdRefR<bdRefObj> m_ref;
    int m_c4;
};

struct bdCreator_529b50
{
    void *FUN_529b50();
    void *FUN_529e20();
};

void *bdCreator_529b50::FUN_529b50()
{
    return new D_529da0x;
}

void *bdCreator_529b50::FUN_529e20()
{
    return new D_52a050x;
}

void *(bdCreator_529b50::*keep_dw_ce7)() = &bdCreator_529b50::FUN_529b50;
void *(bdCreator_529b50::*keep_dw_ce8)() = &bdCreator_529b50::FUN_529e20;

// ---------------------------------------------------------------- chunks built around a counted reference

struct C_562e10 : D_564d20
{
    C_562e10(bdRefCounted<bdReferencable> data, const int value);
    virtual ~C_562e10();
    static void operator delete(void *p);

    bdRefCounted<bdReferencable> m_data;
    int m_14;
    unsigned short m_18;
};

C_562e10::C_562e10(bdRefCounted<bdReferencable> data, const int value) : D_564d20(2), m_data(data), m_14(value), m_18(0)
{
}

struct C_563ed0 : D_564d20
{
    C_563ed0(bdRefCounted<bdReferencable> data);
    virtual ~C_563ed0();
    static void operator delete(void *p);

    int m_10;
    int m_14;
    bdRefCounted<bdReferencable> m_data;
};

C_563ed0::C_563ed0(bdRefCounted<bdReferencable> data) : D_564d20(0xd), m_10(0), m_14(0), m_data(data)
{
}

// ---------------------------------------------------------------- task result holding a reference after a name pair

struct B_52f3e0 : D_52f080
{
    virtual ~B_52f3e0()
    {
    }
    static void operator delete(void *p);

    char pad20[0x78 - 0x20];
};

struct C_52f400 : B_52f3e0
{
    virtual ~C_52f400();
    static void operator delete(void *p);

    bdRefR<bdRefObj> m_ref;
};

C_52f400::~C_52f400()
{
}

// ---------------------------------------------------------------- remote task array with a reply buffer

struct E_52ea10
{
    E_52ea10();
    ~E_52ea10();

    int m_0;
    bdReference<bdReferencable> m_4;
    bool m_8;
};

struct D_52ea10
{
    D_52ea10(bdRefCounted<bdReferencable> buffer);
    virtual ~D_52ea10();
    static void operator delete(void *p);

    E_52ea10 m_tasks[10];
    bdRefR<bdRefObj> m_buffer;
};

D_52ea10::D_52ea10(bdRefCounted<bdReferencable> buffer)
{
    m_buffer.m_ptr = (bdRefObj *)buffer.m_ptr;
    if (m_buffer.m_ptr)
        ++m_buffer.m_ptr->m_refCount;
}

D_52ea10::~D_52ea10()
{
}

// ---------------------------------------------------------------- user info: id read from a bit buffer

class bdBitBuffer : public bdReferencable
{
public:
    bool FUN_523580(const int type);
    bool FUN_523300(void *bits, const unsigned int numBits);
};

struct bdUserInfo_527e60
{
    int m_vtable;
    unsigned int m_id;

    bool FUN_527e60(const unsigned int size, bdRefCounted<bdBitBuffer> buffer);
};

bool bdUserInfo_527e60::FUN_527e60(const unsigned int size, bdRefCounted<bdBitBuffer> buffer)
{
    bool ok;
    if (buffer.m_ptr->FUN_523580(8) && buffer.m_ptr->FUN_523300(&m_id, 32))
        ok = true;
    else
        ok = false;
    return ok;
}

bool (bdUserInfo_527e60::*keep_dw_ce9)(const unsigned int, bdRefCounted<bdBitBuffer>) = &bdUserInfo_527e60::FUN_527e60;

// ---------------------------------------------------------------- cookie with a shared random secret

struct bdRandom_563d90
{
    void FUN_525a10(void *buffer, const unsigned int size);
};

bdRandom_563d90 *FUN_5242d0();
extern unsigned char g_85eb80[20];
extern bool g_85eb94;

struct C_563d90 : C_627ff8
{
    C_563d90(const int a, const int b, const int c, const int d);
    virtual ~C_563d90();
    static void operator delete(void *p);

    int m_8;
    int m_c;
    int m_10;
    int m_14;
};

C_563d90::C_563d90(const int a, const int b, const int c, const int d) : m_8(a), m_c(b), m_10(c), m_14(d)
{
    if (!g_85eb94)
    {
        FUN_5242d0()->FUN_525a10(g_85eb80, sizeof(g_85eb80));
        g_85eb94 = true;
    }
}

// ---------------------------------------------------------------- hand a reference to two virtual handlers

struct bdHandler_5230f0
{
    virtual void v0();
    virtual void onFirst(bdRefCounted<bdReferencable> ref);
    virtual void v2();
    virtual void onSecond(bdRefCounted<bdReferencable> ref);

    void FUN_5230f0(bdRefCounted<bdReferencable> ref);
};

void bdHandler_5230f0::FUN_5230f0(bdRefCounted<bdReferencable> ref)
{
    onSecond(ref);
    onFirst(ref);
}

void (bdHandler_5230f0::*keep_dw_ce10)(bdRefCounted<bdReferencable>) = &bdHandler_5230f0::FUN_5230f0;

// ---------------------------------------------------------------- remote task manager: dispatch a reply

class bdMessage_52ea30 : public bdReferencable
{
public:
    unsigned char FUN_525f30() const;
};

struct bdRemoteTaskManager_52ea30
{
    void FUN_52e8a0(bdRefCounted<bdMessage_52ea30> message);
    bool FUN_52ea30(bdRefCounted<bdMessage_52ea30> message);
};

bool bdRemoteTaskManager_52ea30::FUN_52ea30(bdRefCounted<bdMessage_52ea30> message)
{
    bool handled = true;
    switch (message.m_ptr->FUN_525f30())
    {
    case 1:
        FUN_52e8a0(message);
        break;
    default:
        handled = false;
    }
    return handled;
}

bool (bdRemoteTaskManager_52ea30::*keep_dw_ce11)(bdRefCounted<bdMessage_52ea30>) = &bdRemoteTaskManager_52ea30::FUN_52ea30;

// ---------------------------------------------------------------- array + counter + timer + zeroed block

struct Arr_569770
{
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    Arr_569770() : m_data(0), m_capacity(0), m_size(0)
    {
    }
    ~Arr_569770();
};

struct Count_569770
{
    unsigned int m_c;

    ~Count_569770();
};



struct C_569770
{
    C_569770();

    Arr_569770 m_array;
    Count_569770 m_counter;
    unsigned int m_count;
    int m_14;
    M_5664b0 m_timer;
    bool m_1c;
    Z_565b80 m_20;
};

C_569770::C_569770() : m_count(0), m_1c(false)
{
}

// ---------------------------------------------------------------- reference + ids + address + started stopwatch

struct Addr_524120
{
    Addr_524120();

    unsigned char m_id[16];
};

struct C_56dea0
{
    C_56dea0();
    C_56dea0(const C_56dea0 &other);

    bdReference<bdReferencable> m_ref;
    Addr_5240c0 m_4;
    Addr_524120 m_c;
    int m_1c;
    A_524e80 m_addr;
    int m_28;
    Z_565b80 m_timer;
};

C_56dea0::C_56dea0(const C_56dea0 &other)
    : m_ref(other.m_ref), m_4(other.m_4), m_c(other.m_c), m_1c(other.m_1c), m_addr(other.m_addr), m_28(other.m_28),
      m_timer(other.m_timer)
{
}

C_56dea0::C_56dea0() : m_1c(0), m_28(0)
{
    m_timer.FUN_565b20();
}

C_56dea0 &(C_56dea0::*keep_dw_ce_assign0)(const C_56dea0 &) = &C_56dea0::operator=;

// ---------------------------------------------------------------- reliable send window

struct C_5618a0
{
    C_5618a0();

    bdSequenceNumber m_0;
    bdSequenceNumber m_4;
    float m_8;
    unsigned char m_c;
    C_5617d0 m_10[0x80];
    int m_610;
    int m_614;
    int m_618;
    int m_61c;
    int m_620;
    M_5664b0 m_624;
};

C_5618a0::C_5618a0()
    : m_0(-1), m_4(0), m_610(0x5dc), m_614(0), m_618(0), m_61c(0x5dc), m_620(0xa60)
{
    m_8 = 0.3f;
    m_c = 3;
    m_624.FUN_566480();
}

// ---------------------------------------------------------------- two references, counters and a stopwatch (assignment)

struct C_569470
{
    int m_0;
    bdReference<bdReferencable> m_4;
    bdReference<bdReferencable> m_8;
    int m_c;
    int m_10;
    int m_14;
    int m_18;
    bool m_1c;
    Z_565b80 m_timer;
};

C_569470 &(C_569470::*keep_dw_ce_assign1)(const C_569470 &) = &C_569470::operator=;

// ---------------------------------------------------------------- put with an address key

struct bdAssociation_567ce0;

struct bdNode_567ce0 : bdMemory
{
    bdAssociation_567ce0 *m_value;
    A_524e80 m_key;
    bdNode_567ce0 *m_next;

    bdNode_567ce0(bdAssociation_567ce0 *const &value, const A_524e80 &key, bdNode_567ce0 *next)
        : m_value(value), m_key(key), m_next(next)
    {
    }
};

struct bdMap_567ce0
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    bdNode_567ce0 **m_map;

    void FUN_568450(const unsigned int capacity);
    bool FUN_567ce0(const A_524e80 &key, bdAssociation_567ce0 *const &value);
};

bool bdMap_567ce0::FUN_567ce0(const A_524e80 &key, bdAssociation_567ce0 *const &value)
{
    const unsigned int hash = key.FUN_525050();
    unsigned int index = hash & (m_capacity - 1);
    for (bdNode_567ce0 *node = m_map[index]; node; node = node->m_next)
    {
        if (key.FUN_524f00(node->m_key))
            return false;
    }
    if (m_size + 1 > m_threshold)
    {
        FUN_568450(m_capacity * 2);
        index = hash & (m_capacity - 1);
    }
    ++m_size;
    m_map[index] = new bdNode_567ce0(value, key, m_map[index]);
    return true;
}

// ---------------------------------------------------------------- put with a 4-byte key and a 64-byte value

struct bdNode_56e080 : bdMemory
{
    C_56dea0 m_value;
    unsigned int m_key;
    bdNode_56e080 *m_next;

    bdNode_56e080(const C_56dea0 &value, const unsigned int &key, bdNode_56e080 *next)
        : m_value(value), m_key(key), m_next(next)
    {
    }
};

struct bdMap_56e080
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    bdNode_56e080 **m_map;

    void FUN_56e180(const unsigned int capacity);
    bool FUN_56e080(const unsigned int &key, const C_56dea0 &value);
};

bool bdMap_56e080::FUN_56e080(const unsigned int &key, const C_56dea0 &value)
{
    const unsigned char *p = (const unsigned char *)&key;
    unsigned int hash = 0;
    for (unsigned int i = 0; i < 4; ++i)
        hash = hash * 31 + p[i];
    unsigned int index = hash & (m_capacity - 1);
    for (bdNode_56e080 *node = m_map[index]; node; node = node->m_next)
    {
        if (key == node->m_key)
            return false;
    }
    if (m_size + 1 > m_threshold)
    {
        FUN_56e180(m_capacity * 2);
        index = hash & (m_capacity - 1);
    }
    ++m_size;
    m_map[index] = new bdNode_56e080(value, key, m_map[index]);
    return true;
}
