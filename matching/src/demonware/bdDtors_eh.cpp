// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare destructors with unwind states: classes holding arrays, hash maps, counted references
// and owned objects. Classes whose destructor stores no vtable have an implicit destructor.
#include "matching.h"

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

template <class T>
inline void bdDeallocate(T *p)
{
    bdMemory::operator delete(p);
}

struct C_627ff8
{
    virtual ~C_627ff8();
    static void operator delete(void *p);

    int releaseRef()
    {
        return --m_refCount;
    }

    int m_refCount;
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    ~bdReference()
    {
        T *p = m_ptr;
        if (p && p->releaseRef() == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

typedef bdReference<C_627ff8> bdRef;

struct bdArrayP
{
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    ~bdArrayP()
    {
        bdDeallocate(m_data);
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
    }
};

struct I_524cf0
{
    unsigned int m_address;

    ~I_524cf0();
};

struct A_524e80
{
    I_524cf0 m_address;
    unsigned short m_port;
};

struct Base_4380a0
{
    virtual ~Base_4380a0();
};

struct D_564d20 : C_627ff8
{
    virtual ~D_564d20();
    static void operator delete(void *p);

    int m_type;
    int m_c;
};

// ---------------------------------------------------------------- array owners

struct D_5236c0 : C_627ff8
{
    virtual ~D_5236c0();
    static void operator delete(void *p);

    bdArrayP m_8;
};

D_5236c0::~D_5236c0()
{
}

struct C_5eb5c0
{
    virtual ~C_5eb5c0();
};

struct D_528130 : C_5eb5c0
{
    virtual ~D_528130();
    static void operator delete(void *p);

    bdArrayP m_4;
};

D_528130::~D_528130()
{
}

struct Arr_433a00
{
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_433a00();

    ~Arr_433a00()
    {
        FUN_433a00();
    }
};

struct D_524cb0 : C_627ff8
{
    virtual ~D_524cb0();
    static void operator delete(void *p);

    Arr_433a00 m_8;
    A_524e80 m_14;
};

D_524cb0::~D_524cb0()
{
}

// ---------------------------------------------------------------- reference owners

struct D_52f080 : C_627ff8
{
    virtual ~D_52f080();
    static void operator delete(void *p);

    unsigned char m_type;
    char pad9[0x20 - 9];
};

struct D_52a050i : D_52f080
{
    virtual ~D_52a050i()
    {
    }
    static void operator delete(void *p);

    char pad20[0xc0 - 0x20];
};

struct D_52a080 : D_52a050i
{
    virtual ~D_52a080();
    static void operator delete(void *p);

    bdRef m_c0;
};

D_52a080::~D_52a080()
{
}

struct D_52d420 : Base_4380a0
{
    static void operator delete(void *p);

    bdRef m_4;
    int m_8;
    bdRef m_c;
    int m_10;
    bdRef m_14;
};

void *matching_new_dw_52d420()
{
    return new D_52d420;
}

struct D_55c970 : C_627ff8
{
    virtual ~D_55c970();
    static void operator delete(void *p);

    int m_8;
    bdRef m_c;
    bdRef m_10;
};

D_55c970::~D_55c970()
{
}

struct D_563ae0 : D_564d20
{
    virtual ~D_563ae0();
    static void operator delete(void *p);

    int m_10;
    int m_14;
    bdRef m_18;
    bdRef m_1c;
};

D_563ae0::~D_563ae0()
{
}

struct D_5641c0 : D_564d20
{
    virtual ~D_5641c0();
    static void operator delete(void *p);

    int m_10;
    bdRef m_14;
    bdRef m_18;
};

D_5641c0::~D_5641c0()
{
}

struct D_5674a0 : C_627ff8
{
    static void operator delete(void *p);

    int m_8;
    A_524e80 m_c;
    bdRef m_14;
};

void *matching_new_dw_5674a0()
{
    return new D_5674a0;
}

struct D_55aa90 : C_627ff8
{
    virtual ~D_55aa90();
    static void operator delete(void *p);

    bdRef m_8;
    bdRef m_c;
    int m_stats[16];
    bdArrayP m_50;
};

D_55aa90::~D_55aa90()
{
}

// ---------------------------------------------------------------- addresses held by an inline base

struct C_5653f0
{
    virtual ~C_5653f0();

    int m_4;
};

struct B_535410
{
    virtual void f0();

    int m_4;
    C_5653f0 m_8;
};

struct D_535410 : B_535410
{
    virtual ~D_535410();
    static void operator delete(void *p);

    A_524e80 m_10;
    A_524e80 m_18;
    A_524e80 m_20;
};

D_535410::~D_535410()
{
}

struct H_56f580
{
    virtual bool FUN_56f660(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    virtual bool FUN_56f720(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
    virtual ~H_56f580();
};

struct B_56c190
{
    virtual void f0();

    char pad4[0x2c - 4];
    A_524e80 m_2c;
};

struct D_56c190 : B_56c190
{
    virtual ~D_56c190();
    static void operator delete(void *p);

    bdRef m_34;
    char pad38[0x70 - 0x38];
    H_56f580 *m_70;
};

D_56c190::~D_56c190()
{
    delete m_70;
}

// ---------------------------------------------------------------- factory map owner

struct bdPoly
{
    virtual ~bdPoly();
};

struct Node_52ebc0
{
    bdPoly *m_value;
    unsigned int m_key;
    Node_52ebc0 *m_next;
};

struct Map_52ebc0
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    Node_52ebc0 **m_buckets;

    void FUN_52eab0();
    void FUN_52ebc0(void *&iterator) const;

    ~Map_52ebc0()
    {
        FUN_52eab0();
        bdMemory::operator delete(m_buckets);
    }

    void *getIterator() const
    {
        if (!m_size)
            return 0;
        unsigned int i = 0;
        while (i < m_capacity && !m_buckets[i])
            ++i;
        return m_buckets[i];
    }
};

struct D_52ef50
{
    virtual ~D_52ef50();
    static void operator delete(void *p);

    Map_52ebc0 m_4;
};

D_52ef50::~D_52ef50()
{
    void *it = m_4.getIterator();
    while (it)
    {
        delete ((Node_52ebc0 *)it)->m_value;
        m_4.FUN_52ebc0(it);
    }
}

void *keep_dw_de0 = (void *)&matching_new_dw_52d420;
void *keep_dw_de1 = (void *)&matching_new_dw_5674a0;

// ---------------------------------------------------------------- connections derived from D_55aa90

struct C_565d30
{
    virtual ~C_565d30();
    virtual void f1();
    virtual void f2();
    virtual void f3();
    virtual void f4();
    virtual void f5();
    virtual void f6();
    virtual void f7();
};

struct Buffer_55b8e0 : bdMemory
{
    int m_0;
    int m_4;
    void *m_8;
    int m_c;
    int m_10;
    int m_14;
    bool m_18;

    ~Buffer_55b8e0()
    {
        if (m_18)
            bdMemory::operator delete(m_8);
    }
};

struct D_55b8e0 : D_55aa90
{
    virtual ~D_55b8e0();
    static void operator delete(void *p);

    int m_5c;
    int m_60;
    Buffer_55b8e0 *m_64;
    Buffer_55b8e0 *m_68;
    int m_6c;
    C_565d30 m_70;
};

D_55b8e0::~D_55b8e0()
{
    m_70.f7();
    delete m_68;
    delete m_64;
}

struct R_562260
{
    int m_data[3];

    ~R_562260();
};

struct P_561950 : bdMemory
{
    int m_0[4];
    R_562260 m_entries[0x80];

    ~P_561950();
};

P_561950::~P_561950()
{
}

struct P_5622c0 : bdMemory
{
    void FUN_5622c0();

    ~P_5622c0()
    {
        FUN_5622c0();
    }
};

struct T_5634d0
{
    virtual ~T_5634d0();

    int m_data[4];
};

struct T_562dd0
{
    virtual ~T_562dd0();

    int m_data[4];
};

struct M_55f2e0
{
    int m_data[0x94 / 4];

    void FUN_55f2e0();

    ~M_55f2e0()
    {
        FUN_55f2e0();
    }
};

struct D_560280 : D_55aa90
{
    virtual ~D_560280();
    static void operator delete(void *p);

    int m_5c;
    int m_60;
    P_561950 *m_64;
    P_5622c0 *m_68;
    T_5634d0 m_6c;
    T_562dd0 m_80;
    M_55f2e0 m_94;
    bdRef m_128;
};

D_560280::~D_560280()
{
    delete m_68;
    delete m_64;
}

// ---------------------------------------------------------------- DTLS socket maps

struct C_56eda0
{
    C_56eda0();
    virtual ~C_56eda0();

    int m_data[0x30 / 4];
};

struct I_56ed80
{
    virtual void f0();
};

struct M_56ee00
{
    int m_data[0x24 / 4];

    void FUN_56ee00();

    ~M_56ee00()
    {
        FUN_56ee00();
    }
};

#define BD_MAP_MEMBER(name, clearFn)                                                                 \
    struct name                                                                                        \
    {                                                                                                  \
        unsigned int m_size;                                                                           \
        unsigned int m_capacity;                                                                       \
        float m_loadFactor;                                                                            \
        unsigned int m_threshold;                                                                      \
        void **m_buckets;                                                                              \
        int m_14;                                                                                      \
                                                                                                       \
        void clearFn();                                                                                \
                                                                                                       \
        ~name()                                                                                        \
        {                                                                                              \
            clearFn();                                                                                 \
            bdDeallocate(m_buckets);                                                                   \
        }                                                                                              \
    };

BD_MAP_MEMBER(Map_5689d0, FUN_5689d0)
BD_MAP_MEMBER(Map_568940, FUN_568940)
BD_MAP_MEMBER(Map_567e20, FUN_567e20)

struct D_56ed80 : I_56ed80, C_56eda0
{
    static void operator delete(void *p);

    M_56ee00 m_38;
    Map_5689d0 m_5c;
    Map_568940 m_74;
    int m_8c;
};

void *matching_new_dw_56ed80()
{
    return new D_56ed80;
}

struct bdAddr
{
    unsigned int m_address;
    unsigned short m_port;

    unsigned int getHash() const;
};

struct Node_568370
{
    bdPoly *m_value;
    bdAddr m_key;
    Node_568370 *m_next;
};

struct Map_568370
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    Node_568370 **m_buckets;
    int m_14;

    void FUN_568370();

    ~Map_568370()
    {
        FUN_568370();
        bdMemory::operator delete(m_buckets);
    }

    void *getIterator() const
    {
        if (!m_size)
            return 0;
        unsigned int i = 0;
        while (i < m_capacity && !m_buckets[i])
            ++i;
        return m_buckets[i];
    }

    void next(void *&iterator) const
    {
        Node_568370 *node = (Node_568370 *)iterator;
        if (node->m_next)
        {
            iterator = node->m_next;
            return;
        }
        const unsigned int hash = node->m_key.getHash();
        for (unsigned int i = (hash & (m_capacity - 1)) + 1; i < m_capacity; ++i)
        {
            if (m_buckets[i])
            {
                iterator = m_buckets[i];
                return;
            }
        }
        iterator = 0;
    }
};

struct D_56a760
{
    virtual ~D_56a760();

    int m_data[0xd8 / 4 - 1];
};

struct B_569080
{
    virtual void f0();

    int m_4;
    D_56a760 m_8;
};

struct D_569080 : B_569080
{
    virtual ~D_569080();
    static void operator delete(void *p);

    Map_568370 m_e0;
    Map_567e20 m_f8;
    D_56ed80 m_110;
    bdArrayP m_1a0;
};

D_569080::~D_569080()
{
    void *it = m_e0.getIterator();
    while (it)
    {
        delete ((Node_568370 *)it)->m_value;
        m_e0.next(it);
    }
}

void *keep_dw_de2 = (void *)&matching_new_dw_56ed80;

// ---------------------------------------------------------------- object owners with several pointers

struct Item_49a650 : bdMemory
{
    ~Item_49a650();
};

struct S2_52a7d0 : bdMemory
{
    void FUN_52a7d0();

    ~S2_52a7d0()
    {
        FUN_52a7d0();
    }
};

struct D_527290 : Base_4380a0
{
    virtual ~D_527290();
    static void operator delete(void *p);

    C_627ff8 *m_4;
    Item_49a650 *m_8;
    S2_52a7d0 *m_c;
    int m_10;
    Item_49a650 *m_14;
    Item_49a650 *m_18;
    Item_49a650 *m_1c;
    Item_49a650 *m_20;
    Item_49a650 *m_24;
    int m_28;
    bdRef m_2c;
    bdRef m_30;
};

D_527290::~D_527290()
{
    delete m_4;
    delete m_8;
    delete m_14;
    delete m_18;
    delete m_1c;
    delete m_20;
    delete m_24;
    if (m_c)
    {
        delete m_c;
        m_c = 0;
    }
}

// ---------------------------------------------------------------- stream sockets and their store

struct C_534540
{
    virtual ~C_534540();
};

struct X_5336a0
{
    virtual void f0();
};

struct D_5336a0;

struct Owner_534160
{
    void FUN_534160(D_5336a0 *socket);
};

struct RefArray_437a00
{
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_437a00(void *data, unsigned int count);

    ~RefArray_437a00()
    {
        FUN_437a00(m_data, m_size);
        bdDeallocate(m_data);
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
    }
};

struct Map_531b50
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    void **m_buckets;
    int m_14;
    int m_18;

    void FUN_531b50();

    ~Map_531b50()
    {
        FUN_531b50();
        bdDeallocate(m_buckets);
    }
};

struct D_5336a0 : C_534540, X_5336a0, Base_4380a0
{
    virtual ~D_5336a0();
    static void operator delete(void *p);

    bdArrayP m_c;
    RefArray_437a00 m_18;
    Map_531b50 m_24;
    Owner_534160 *m_40;
    int m_44[4];
};

D_5336a0::~D_5336a0()
{
    m_40->FUN_534160(this);
}

struct Table_494730
{
    ~Table_494730();

    int m_data[10];
};

struct B_531880
{
    virtual void f0();

    Table_494730 m_4;
};

struct P_5656c0 : bdMemory
{
    void FUN_5656c0();

    ~P_5656c0()
    {
        FUN_5656c0();
    }
};

struct Map_52fcd0
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    void **m_buckets;
    int m_14;
    int m_18;

    void FUN_52fcd0();

    ~Map_52fcd0()
    {
        FUN_52fcd0();
        bdDeallocate(m_buckets);
    }
};

struct D_531880 : B_531880
{
    virtual ~D_531880();
    static void operator delete(void *p);

    bdRef m_2c;
    P_5656c0 *m_30;
    Map_52fcd0 m_34;
    bdArrayP m_50;
    D_5336a0 m_5c;
    Arr_433a00 m_b0;
};

D_531880::~D_531880()
{
    if (m_30)
    {
        delete m_30;
        m_30 = 0;
    }
}

// ---------------------------------------------------------------- reference + member (direct count decrement)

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
    int m_data[6];

    ~M_55db00();
};

struct D_55db70
{
    bdReferenceD<C_627ff8> m_ref;
    M_55db00 m_4;

    ~D_55db70();
};

D_55db70::~D_55db70()
{
}

struct D_567c70
{
    bdReferenceD<C_627ff8> m_ref;
    int m_4[7];
    I_524cf0 m_20;

    ~D_567c70();
};

D_567c70::~D_567c70()
{
}

// ---------------------------------------------------------------- forward a derived reference

template <class T>
class bdReferenceC
{
public:
    T *m_ptr;

    bdReferenceC(const bdReferenceC &other);
    ~bdReferenceC()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct Obj_52a940 : C_627ff8
{
    bdReferenceC<C_627ff8> FUN_55c950();
};

struct C_52a940
{
    void FUN_52a800(bdReferenceC<C_627ff8> ref);
    void FUN_52a940(bdReferenceC<Obj_52a940> ref);
};

void C_52a940::FUN_52a940(bdReferenceC<Obj_52a940> ref)
{
    FUN_52a800(ref.m_ptr->FUN_55c950());
}

// ---------------------------------------------------------------- connection store destructor

struct Store_569080
{
    virtual ~Store_569080();

    char pad4[0x1b8 - 4];
};

class bdConnectionStore
{
public:
    Store_569080 m_base;
    bdRef m_1b8;
    M_55db00 m_1bc;
    bdArrayP m_1d4;

    void closeAll();
    bool flushAll();
    ~bdConnectionStore();
};

bdConnectionStore::~bdConnectionStore()
{
    closeAll();
    flushAll();
}
