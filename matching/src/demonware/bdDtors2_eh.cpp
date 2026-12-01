// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare hash map destructors: clear the nodes, free the bucket table, then release the held
// reference member.
#include "matching.h"
#include <string.h>

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

struct C_627ff8
{
    virtual ~C_627ff8();

    int m_refCount;
};

template <class T>
class bdReferenceD
{
public:
    T *m_ptr;

    ~bdReferenceD()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct M_55db00
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    void *m_map;
    bdReferenceD<C_627ff8> m_14;

    void FUN_55d8b0();
    ~M_55db00();
};

M_55db00::~M_55db00()
{
    FUN_55d8b0();
    void *map = m_map;
    bdMemory::operator delete(map);
}

// ---------------------------------------------------------------- reference pair node

struct C_627ff8r
{
    virtual ~C_627ff8r();

    int releaseRef()
    {
        return --m_refCount;
    }

    int m_refCount;
};

template <class T>
class bdReferenceR
{
public:
    T *m_ptr;

    bdReferenceR(const bdReferenceR &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }

    ~bdReferenceR()
    {
        T *p = m_ptr;
        if (p && p->releaseRef() == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct Node_567980
{
    bdReferenceD<C_627ff8> m_key;
    bdReferenceR<C_627ff8r> m_value;

    ~Node_567980();
};

Node_567980::~Node_567980()
{
}

// ---------------------------------------------------------------- size through a temporary reference

struct Payload_534440 : C_627ff8r
{
    unsigned int FUN_524370();
};

struct Header_534440
{
    bdReferenceR<Payload_534440> m_payload;
    unsigned char m_4;

    bdReferenceR<Payload_534440> FUN_534420() const;
};

unsigned int __stdcall FUN_534440(const Header_534440 *header)
{
    return header->FUN_534420().m_ptr->FUN_524370() + header->m_4;
}

struct Node_55cab0
{
    bdReferenceD<C_627ff8> m_key;
    bdReferenceR<C_627ff8r> m_value;

    ~Node_55cab0();
};

Node_55cab0::~Node_55cab0()
{
}

struct Node_55e250
{
    bdReferenceD<C_627ff8> m_key;
    bdReferenceR<C_627ff8r> m_value;

    ~Node_55e250();
};

Node_55e250::~Node_55e250()
{
}

// ---------------------------------------------------------------- reference array + held reference

struct R_562260
{
    void *m_ptr;

    ~R_562260();
};

struct P_5622c0b
{
    int m_0[3];
    R_562260 m_entries[0x80];
    int m_20c[3];
    bdReferenceR<C_627ff8r> m_218;

    ~P_5622c0b();
};

P_5622c0b::~P_5622c0b()
{
}

// ---------------------------------------------------------------- reference pair from by-value references

template <class T>
class bdRefCopyR
{
public:
    T *m_ptr;

    bdRefCopyR(const bdRefCopyR &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    ~bdRefCopyR()
    {
        T *p = m_ptr;
        if (p && p->releaseRef() == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

template <class T>
class bdRefCopyD
{
public:
    T *m_ptr;

    bdRefCopyD(const bdRefCopyD &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    ~bdRefCopyD()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct Pair_55e1c0
{
    bdRefCopyR<C_627ff8r> m_key;
    bdRefCopyD<C_627ff8> m_value;

    Pair_55e1c0(bdRefCopyR<C_627ff8r> key, bdRefCopyD<C_627ff8> value);
};

Pair_55e1c0::Pair_55e1c0(bdRefCopyR<C_627ff8r> key, bdRefCopyD<C_627ff8> value) : m_key(key), m_value(value)
{
}

// ---------------------------------------------------------------- set a held reference from a by-value one

template <class T>
class bdRefAssign
{
public:
    T *m_ptr;

    bdRefAssign(const bdRefAssign &other);
    ~bdRefAssign()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
    bdRefAssign &operator=(const bdRefAssign &other)
    {
        if (&other != this)
        {
            T *p = m_ptr;
            if (p && p->releaseRef() == 0)
                delete m_ptr;
            m_ptr = other.m_ptr;
            if (m_ptr)
                ++m_ptr->m_refCount;
        }
        return *this;
    }
};

struct Holder_527810
{
    char pad0[0x1c];
    bdRefAssign<C_627ff8r> m_ref;

    void FUN_527810(bdRefAssign<C_627ff8r> ref);
};

void Holder_527810::FUN_527810(bdRefAssign<C_627ff8r> ref)
{
    m_ref = ref;
}

struct Node_5698f0
{
    int m_0;
    bdReferenceD<C_627ff8> m_key;
    bdReferenceR<C_627ff8r> m_value;

    ~Node_5698f0();
};

Node_5698f0::~Node_5698f0()
{
}

// ---------------------------------------------------------------- forward a reference as a temporary

template <class T>
class bdRefTempR
{
public:
    T *m_ptr;

    bdRefTempR(T *p) : m_ptr(p)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    ~bdRefTempR()
    {
        T *p = m_ptr;
        if (p && p->releaseRef() == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct List_567330
{
    void FUN_567330(const bdRefTempR<C_627ff8r> &ref);
};

struct C_5677e0
{
    int m_0;
    List_567330 m_4;

    void FUN_5677e0(bdRefCopyD<C_627ff8r> ref);
};

void C_5677e0::FUN_5677e0(bdRefCopyD<C_627ff8r> ref)
{
    m_4.FUN_567330(bdRefTempR<C_627ff8r>(ref.m_ptr));
}

// ---------------------------------------------------------------- read a 64-bit field from a bit buffer

enum bdBitBufferDataType
{
    BD_BB_BLOB_TYPE = 10
};

class bdBitBuffer
{
public:
    virtual ~bdBitBuffer();

    bool readDataType(const bdBitBufferDataType type);
    bool FUN_523300(void *bits, const unsigned int numBits);

    int m_refCount;
};

struct C_52c2d0
{
    int m_0;
    int m_4;
    unsigned char m_8[8];

    bool FUN_52c2d0(const unsigned int count, bdRefCopyD<bdBitBuffer> buffer);
};

bool C_52c2d0::FUN_52c2d0(const unsigned int count, bdRefCopyD<bdBitBuffer> buffer)
{
    bool ok = true;
    unsigned char *field = m_8;
    if (count > 0)
        ok = buffer.m_ptr->readDataType(BD_BB_BLOB_TYPE) && buffer.m_ptr->FUN_523300(field, 0x40) && ok;
    return ok;
}

// ---------------------------------------------------------------- tree destructor (root subtrees, then the sentinel)

struct TreeNode_5307e0
{
    bdReferenceR<C_627ff8r> m_value;
    TreeNode_5307e0 *m_left;
    TreeNode_5307e0 *m_right;
    int m_color;

    static void operator delete(void *p);
};

struct Sentinel_5307e0
{
    bdReferenceD<C_627ff8> m_value;
    void *m_left;
    void *m_right;
    int m_color;
};

struct Tree_5307e0
{
    TreeNode_5307e0 *m_root;
    Sentinel_5307e0 m_nil;
    unsigned int m_size;

    void FUN_5302e0(TreeNode_5307e0 *node);
    ~Tree_5307e0();
};

Tree_5307e0::~Tree_5307e0()
{
    TreeNode_5307e0 *root = m_root;
    if (root != (TreeNode_5307e0 *)&m_nil)
    {
        FUN_5302e0(root->m_left);
        FUN_5302e0(root->m_right);
        delete root;
        --m_size;
    }
    m_root = (TreeNode_5307e0 *)&m_nil;
}

// ---------------------------------------------------------------- unregister an address handle

template <class T>
class bdRefLocal
{
public:
    T *m_ptr;

    bdRefLocal() : m_ptr(0)
    {
    }
    ~bdRefLocal()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
    bdRefLocal &operator=(const bdReferenceR<T> &other)
    {
        if ((const void *)&other != (const void *)this)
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

struct bdAddrHandle_567720
{
    char pad0[8];
    int m_status;
    char padC[0x14 - 0xc];
    bdReferenceR<C_627ff8r> m_commonAddr;
    unsigned char m_id[8];

    void releaseCommonAddr()
    {
        C_627ff8r *p = m_commonAddr.m_ptr;
        if (p && p->releaseRef() == 0)
        {
            delete m_commonAddr.m_ptr;
            m_commonAddr.m_ptr = 0;
        }
    }
};

struct bdAddrHandleRef_567720
{
    bdAddrHandle_567720 *m_ptr;
};

struct Map_567720
{
    void FUN_567330(const bdRefLocal<C_627ff8r> &key);
};

struct bdAddressMap_567720
{
    int m_0;
    Map_567720 m_4;

    bool FUN_567720(bdAddrHandleRef_567720 &handle);
};

bool bdAddressMap_567720::FUN_567720(bdAddrHandleRef_567720 &handle)
{
    bdRefLocal<C_627ff8r> addr;
    addr = handle.m_ptr->m_commonAddr;
    m_4.FUN_567330(addr);
    handle.m_ptr->releaseCommonAddr();
    handle.m_ptr->m_status = 4;
    memset(handle.m_ptr->m_id, 0, sizeof(handle.m_ptr->m_id));
    return true;
}

// ---------------------------------------------------------------- lobby service cleanup

struct Item_49a650 : bdMemory
{
    ~Item_49a650();
};

template <class T>
inline void bdDelete526c20(T *&p)
{
    if (p)
    {
        delete p;
        p = 0;
    }
}

struct Owned_526c20
{
    virtual ~Owned_526c20();
};

struct Connection_526c20
{
    virtual ~Connection_526c20();
    virtual void vf1();
    virtual void vf2();
    virtual void vf3();
    virtual void vf4();
    virtual void vf5();
    virtual void disconnect();

    int m_refCount;

    bool FUN_55abe0(void *listener);
};

template <class T>
class bdRefAssignNull
{
public:
    T *m_ptr;

    void release()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
            delete m_ptr;
        m_ptr = 0;
    }
};

struct C_526c20
{
    int m_0;
    Owned_526c20 *m_4;
    Item_49a650 *m_8;
    int m_c;
    int m_10;
    Item_49a650 *m_14;
    Item_49a650 *m_18;
    Item_49a650 *m_1c;
    Item_49a650 *m_20;
    Item_49a650 *m_24;
    int m_28;
    bdRefAssignNull<Connection_526c20> m_connection;

    void FUN_526c20();
};

void C_526c20::FUN_526c20()
{
    m_connection.m_ptr->disconnect();
    m_connection.m_ptr->FUN_55abe0(this);
    m_connection.release();
    if (m_4)
    {
        delete m_4;
        m_4 = 0;
    }
    if (m_8)
    {
        delete m_8;
        m_8 = 0;
    }
    if (m_14)
    {
        delete m_14;
        m_14 = 0;
    }
    if (m_18)
    {
        delete m_18;
        m_18 = 0;
    }
    if (m_20)
    {
        delete m_20;
        m_20 = 0;
    }
    if (m_1c)
    {
        delete m_1c;
        m_1c = 0;
    }
    if (m_24)
    {
        delete m_24;
        m_24 = 0;
    }
    m_28 = 0;
}
