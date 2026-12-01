// flags: /O2 /Ob1 /Gy
// Small DemonWare methods without a funcsig (unicast connection counters, chunks, packets,
// sequence numbers, stopwatch, sockets, DH key state), named by address.
#include "matching.h"
#include <string.h>

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

// ---------------------------------------------------------------- virtual tail calls

struct bdSocketLike
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void close();
};

struct S_55ac40 : bdSocketLike
{
    void FUN_55ac40();
};

void S_55ac40::FUN_55ac40()
{
    close();
}

void (S_55ac40::*keep_dw_s3_0)() = &S_55ac40::FUN_55ac40;

struct Block_55ade0
{
    int m_data[6];
};

struct S_55ade0
{
    char pad0[0x60];
    int m_state;
    char pad64[0x70 - 0x64];
    bdSocketLike m_socket;
    char pad74[0x78 - 0x74];
    Block_55ade0 m_78;

    void FUN_55ade0(const Block_55ade0 &v);
    void FUN_55b620(const int a);
    void FUN_55b6d0();
    void FUN_55c650();
};

void S_55ade0::FUN_55ade0(const Block_55ade0 &v)
{
    m_78 = v;
}

void S_55ade0::FUN_55c650()
{
    if (m_state == 1)
    {
        FUN_55b620(0);
        m_state = 4;
    }
    else if (m_state != 4)
    {
        FUN_55b6d0();
        m_state = 4;
    }
    m_socket.close();
}

void (S_55ade0::*keep_dw_s3_1)(const Block_55ade0 &) = &S_55ade0::FUN_55ade0;
void (S_55ade0::*keep_dw_s3_2)() = &S_55ade0::FUN_55c650;

// ---------------------------------------------------------------- singletons

struct S_55db70
{
    void FUN_55db70();
};

extern void *g_85eba8;

void FUN_55dbe0()
{
    if (g_85eba8)
    {
        S_55db70 *p = (S_55db70 *)g_85eba8;
        p->FUN_55db70();
        bdMemory::operator delete(p);
        g_85eba8 = 0;
    }
}

void *keep_dw_s3_3 = (void *)&FUN_55dbe0;

// ---------------------------------------------------------------- counters

struct S_55e300
{
    int m_0;
    char pad4[0xc];
    int m_10;
    char pad14[0x2c - 0x14];
    int m_2c;
    int m_30;

    void FUN_55e300(const int v);
    void FUN_55e310(const int v);
    void FUN_55e3a0(const int v);
    void FUN_55e3b0(const int v);
};

void S_55e300::FUN_55e300(const int v)
{
    m_0 += v;
}

void S_55e300::FUN_55e310(const int v)
{
    m_10 += v;
}

void S_55e300::FUN_55e3a0(const int v)
{
    m_2c += v;
}

void S_55e300::FUN_55e3b0(const int v)
{
    m_30 += v;
}

void (S_55e300::*keep_dw_s3_4)(const int) = &S_55e300::FUN_55e300;
void (S_55e300::*keep_dw_s3_5)(const int) = &S_55e300::FUN_55e310;
void (S_55e300::*keep_dw_s3_6)(const int) = &S_55e300::FUN_55e3a0;
void (S_55e300::*keep_dw_s3_7)(const int) = &S_55e300::FUN_55e3b0;

struct S_561720
{
    bool FUN_561720();
};

struct S_55e5b0
{
    char pad0[0x64];
    S_561720 *m_64;

    bool FUN_55e5b0();
};

bool S_55e5b0::FUN_55e5b0()
{
    bool ok = true;
    if (m_64 && !m_64->FUN_561720())
        return false;
    return ok;
}

bool (S_55e5b0::*keep_dw_s3_8)() = &S_55e5b0::FUN_55e5b0;

// ---------------------------------------------------------------- bdReference<T>::~bdReference (out of line)

class bdReferencable
{
public:
    virtual ~bdReferencable();
    int m_refCount;
};

struct bdRef_55e5d0
{
    bdReferencable *m_ptr;

    void FUN_55e5d0();
};

void bdRef_55e5d0::FUN_55e5d0()
{
    bdReferencable *p = m_ptr;
    if (p && --p->m_refCount == 0)
    {
        delete m_ptr;
        m_ptr = 0;
    }
}

void (bdRef_55e5d0::*keep_dw_s3_9)() = &bdRef_55e5d0::FUN_55e5d0;

// ---------------------------------------------------------------- chunk fields

struct S_562df0
{
    char pad0[0x14];
    unsigned short m_14;
    char pad16[2];
    unsigned short m_18;

    void FUN_562df0(const unsigned short v);
    unsigned short FUN_562e00() const;
    unsigned short FUN_564d60() const;
    void FUN_564d70(const unsigned short v);
};

void S_562df0::FUN_562df0(const unsigned short v)
{
    m_18 = v;
}

unsigned short S_562df0::FUN_562e00() const
{
    return m_18;
}

unsigned short S_562df0::FUN_564d60() const
{
    return m_14;
}

void S_562df0::FUN_564d70(const unsigned short v)
{
    m_14 = v;
}

void (S_562df0::*keep_dw_s3_10)(const unsigned short) = &S_562df0::FUN_562df0;
unsigned short (S_562df0::*keep_dw_s3_11)() const = &S_562df0::FUN_562e00;
unsigned short (S_562df0::*keep_dw_s3_12)() const = &S_562df0::FUN_564d60;
void (S_562df0::*keep_dw_s3_13)(const unsigned short) = &S_562df0::FUN_564d70;

struct bdDataChunkQueue
{
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    void FUN_562bb0();
};

struct S_563480
{
    int m_0;
    unsigned short m_4;
    char pad6[2];
    bdDataChunkQueue m_queue;

    void FUN_563480();
};

void S_563480::FUN_563480()
{
    m_4 = 0;
    while (m_queue.m_size)
        m_queue.FUN_562bb0();
}

void (S_563480::*keep_dw_s3_14)() = &S_563480::FUN_563480;

struct bdVirtual3
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual int size();
};

struct S_5637f0
{
    char pad0[0x1c];
    bdVirtual3 *m_1c;

    int FUN_5637f0();
};

int S_5637f0::FUN_5637f0()
{
    return m_1c->size() + 8;
}

int (S_5637f0::*keep_dw_s3_15)() = &S_5637f0::FUN_5637f0;

struct S_563b10
{
    char pad0[8];
    int m_8;
    int m_c;
    int m_10;
    char pad14[0x20 - 0x14];
    int m_20;
    int m_24;

    int FUN_563b10() const;
    int FUN_563b20() const;
    bool FUN_564500() const;
    int FUN_564c90() const;
    bool FUN_564cf0() const;
    int FUN_564d90() const;
    int FUN_564da0() const;
};

int S_563b10::FUN_563b10() const
{
    return m_c;
}

int S_563b10::FUN_563b20() const
{
    return m_10;
}

bool S_563b10::FUN_564500() const
{
    return m_c == 0;
}

int S_563b10::FUN_564c90() const
{
    return m_8;
}

bool S_563b10::FUN_564cf0() const
{
    return m_8 != 2;
}

int S_563b10::FUN_564d90() const
{
    return m_24;
}

int S_563b10::FUN_564da0() const
{
    return m_20 * 4 + 0x10;
}

int (S_563b10::*keep_dw_s3_16)() const = &S_563b10::FUN_563b10;
int (S_563b10::*keep_dw_s3_17)() const = &S_563b10::FUN_563b20;
bool (S_563b10::*keep_dw_s3_18)() const = &S_563b10::FUN_564500;
int (S_563b10::*keep_dw_s3_19)() const = &S_563b10::FUN_564c90;
bool (S_563b10::*keep_dw_s3_20)() const = &S_563b10::FUN_564cf0;
int (S_563b10::*keep_dw_s3_21)() const = &S_563b10::FUN_564d90;
int (S_563b10::*keep_dw_s3_22)() const = &S_563b10::FUN_564da0;

// ---------------------------------------------------------------- bdChunk type byte

unsigned int FUN_564ca0(const unsigned char *data, const unsigned int size)
{
    unsigned int type = 0;
    if (size >= 1)
        type = data[0];
    return type;
}

void *keep_dw_s3_23 = (void *)&FUN_564ca0;

struct bdChunk_564cc0
{
    int m_vtable;
    int m_refCount;
    int m_type;

    bool FUN_564cc0(const unsigned char *data, const unsigned int size, unsigned int &offset);
    unsigned int FUN_564d40(unsigned char *data, const unsigned int size) const;
};

bool bdChunk_564cc0::FUN_564cc0(const unsigned char *data, const unsigned int size, unsigned int &offset)
{
    bool ok = size >= 4;
    if (ok)
    {
        m_type = data[0];
        offset = 1;
    }
    return ok;
}

unsigned int bdChunk_564cc0::FUN_564d40(unsigned char *data, const unsigned int size) const
{
    bool ok = size >= 4;
    if (ok)
        data[0] = (unsigned char)m_type;
    return ok ? 1 : 0;
}

bool (bdChunk_564cc0::*keep_dw_s3_24)(const unsigned char *, const unsigned int, unsigned int &) = &bdChunk_564cc0::FUN_564cc0;
unsigned int (bdChunk_564cc0::*keep_dw_s3_25)(unsigned char *, const unsigned int) const = &bdChunk_564cc0::FUN_564d40;

// ---------------------------------------------------------------- singly linked block list

struct bdBlock_564db0
{
    int m_0;
    int m_4;
    bdBlock_564db0 *m_next;
};

struct bdBlockList_564db0
{
    bdBlock_564db0 *m_head;
    bdBlock_564db0 *m_tail;
    unsigned int m_size;

    void FUN_564db0();
};

void bdBlockList_564db0::FUN_564db0()
{
    while (m_head)
    {
        bdBlock_564db0 *next = m_head->m_next;
        bdMemory::operator delete(m_head);
        m_head = next;
    }
    m_tail = 0;
    m_size = 0;
}

void (bdBlockList_564db0::*keep_dw_s3_26)() = &bdBlockList_564db0::FUN_564db0;

struct bdGapAckBlock
{
    int m_start;
    int m_end;
};

struct bdGapAckList
{
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    void FUN_564de0(void *const pos, const bdGapAckBlock &block);
};

struct bdSAckChunk_564f90
{
    char pad0[0x18];
    bdGapAckList m_gapAckBlocks;

    void FUN_564f90(const bdGapAckBlock &block);
};

void bdSAckChunk_564f90::FUN_564f90(const bdGapAckBlock &block)
{
    m_gapAckBlocks.FUN_564de0(m_gapAckBlocks.m_tail, block);
}

void (bdSAckChunk_564f90::*keep_dw_s3_27)(const bdGapAckBlock &) = &bdSAckChunk_564f90::FUN_564f90;

// ---------------------------------------------------------------- bdRandom singleton

struct bdRandom_5653e0
{
    unsigned int FUN_525a30();
};

bdRandom_5653e0 *FUN_5242d0();

unsigned int FUN_5653e0()
{
    return FUN_5242d0()->FUN_525a30();
}

void *keep_dw_s3_28 = (void *)&FUN_5653e0;

// ---------------------------------------------------------------- socket handles

unsigned char FUN_5667b0(int *handle);
int FUN_5667e0(int *handle, const int a);
int FUN_566bc0(int *handle, const int a, const int b);

struct bdSocketHandle_565590
{
    int m_vtable;
    int m_handle;

    unsigned char FUN_565590();
    int FUN_5655a0(const int a);
    int FUN_565e30(const int a, const int b);
    bool FUN_565e50();
};

unsigned char bdSocketHandle_565590::FUN_565590()
{
    return FUN_5667b0(&m_handle);
}

int bdSocketHandle_565590::FUN_5655a0(const int a)
{
    return FUN_5667e0(&m_handle, a);
}

int bdSocketHandle_565590::FUN_565e30(const int a, const int b)
{
    return FUN_566bc0(&m_handle, a, b);
}

bool bdSocketHandle_565590::FUN_565e50()
{
    if (m_handle != -1)
        return !FUN_5667b0(&m_handle);
    return true;
}

unsigned char (bdSocketHandle_565590::*keep_dw_s3_29)() = &bdSocketHandle_565590::FUN_565590;
int (bdSocketHandle_565590::*keep_dw_s3_30)(const int) = &bdSocketHandle_565590::FUN_5655a0;
int (bdSocketHandle_565590::*keep_dw_s3_31)(const int, const int) = &bdSocketHandle_565590::FUN_565e30;
bool (bdSocketHandle_565590::*keep_dw_s3_32)() = &bdSocketHandle_565590::FUN_565e50;

// ---------------------------------------------------------------- bdDHKey state

struct dh_key_565656
{
    int m_data[4];
};

void FUN_571060(dh_key_565656 *key);

struct bdDHKey_5656b0
{
    bool m_valid;
    dh_key_565656 m_key;

    bdDHKey_5656b0 *FUN_5656b0();
    void FUN_5656c0();
};

bdDHKey_5656b0 *bdDHKey_5656b0::FUN_5656b0()
{
    m_valid = false;
    return this;
}

void bdDHKey_5656b0::FUN_5656c0()
{
    if (m_valid)
    {
        FUN_571060(&m_key);
        m_valid = false;
    }
}

bdDHKey_5656b0 *(bdDHKey_5656b0::*keep_dw_s3_33)() = &bdDHKey_5656b0::FUN_5656b0;
void (bdDHKey_5656b0::*keep_dw_s3_34)() = &bdDHKey_5656b0::FUN_5656c0;

// ---------------------------------------------------------------- bdStopwatch

unsigned __int64 FUN_534a90();
float FUN_534ab0(const unsigned __int64 start, const unsigned __int64 end);

struct bdStopwatch_565af0
{
    unsigned __int64 m_start;
    unsigned __int64 m_stop;

    void FUN_565af0();
    void FUN_565b00();
    float FUN_565b30() const;
    bdStopwatch_565af0 *FUN_565b80();
};

void bdStopwatch_565af0::FUN_565af0()
{
    m_start = FUN_534a90();
}

void bdStopwatch_565af0::FUN_565b00()
{
    if (m_start)
        m_stop = FUN_534a90();
}

float bdStopwatch_565af0::FUN_565b30() const
{
    return FUN_534ab0(m_start, m_stop);
}

bdStopwatch_565af0 *bdStopwatch_565af0::FUN_565b80()
{
    m_start = 0;
    m_stop = 0;
    return this;
}

void (bdStopwatch_565af0::*keep_dw_s3_35)() = &bdStopwatch_565af0::FUN_565af0;
void (bdStopwatch_565af0::*keep_dw_s3_36)() = &bdStopwatch_565af0::FUN_565b00;
float (bdStopwatch_565af0::*keep_dw_s3_37)() const = &bdStopwatch_565af0::FUN_565b30;
bdStopwatch_565af0 *(bdStopwatch_565af0::*keep_dw_s3_38)() = &bdStopwatch_565af0::FUN_565b80;

struct S_565bb0
{
    int m_vtable;
    bool m_4;

    void FUN_565bb0();
    void FUN_565bc0();
};

void S_565bb0::FUN_565bb0()
{
    m_4 = true;
}

void S_565bb0::FUN_565bc0()
{
    m_4 = false;
}

void (S_565bb0::*keep_dw_s3_39)() = &S_565bb0::FUN_565bb0;
void (S_565bb0::*keep_dw_s3_40)() = &S_565bb0::FUN_565bc0;

// ---------------------------------------------------------------- thread entry

struct bdRunnable_565bf0
{
    virtual void v0();
    virtual int run(void *arg);
};

struct bdThreadState_565bf0
{
    char pad0[0x14];
    bool m_running;
};

struct bdThreadArgs_565bf0
{
    void *m_arg;
    bdRunnable_565bf0 *m_runnable;
    bdThreadState_565bf0 *m_thread;
};

int FUN_565bf0(bdThreadArgs_565bf0 *args)
{
    int result = args->m_runnable->run(args->m_arg);
    args->m_thread->m_running = false;
    return result;
}

void *keep_dw_s3_41 = (void *)&FUN_565bf0;

struct S_565cd0
{
    int m_0;
    void *m_4;
    char pad8[8];
    void *m_10;

    void FUN_565cd0();
};

void FUN_566780(void *p);

void S_565cd0::FUN_565cd0()
{
    FUN_566780(m_10);
    if (m_4)
    {
        bdMemory::operator delete(m_4);
        m_4 = 0;
    }
}

void (S_565cd0::*keep_dw_s3_42)() = &S_565cd0::FUN_565cd0;

// ---------------------------------------------------------------- bdSequenceNumber

class bdSequenceNumber
{
public:
    int m_value;

    bdSequenceNumber(const int value) : m_value(value)
    {
    }
    bdSequenceNumber(const bdSequenceNumber &other) : m_value(other.m_value)
    {
    }

    bdSequenceNumber *FUN_566230(const int value);
    bdSequenceNumber FUN_5663a0(const bdSequenceNumber &other) const;
    bdSequenceNumber FUN_5663c0(int);
};

bdSequenceNumber *bdSequenceNumber::FUN_566230(const int value)
{
    m_value = value;
    return this;
}

bdSequenceNumber bdSequenceNumber::FUN_5663a0(const bdSequenceNumber &other) const
{
    return bdSequenceNumber(m_value + other.m_value);
}

bdSequenceNumber bdSequenceNumber::FUN_5663c0(int)
{
    bdSequenceNumber old(*this);
    m_value++;
    return old;
}

bdSequenceNumber *(bdSequenceNumber::*keep_dw_s3_43)(const int) = &bdSequenceNumber::FUN_566230;
bdSequenceNumber (bdSequenceNumber::*keep_dw_s3_44)(const bdSequenceNumber &) const = &bdSequenceNumber::FUN_5663a0;
bdSequenceNumber (bdSequenceNumber::*keep_dw_s3_45)(int) = &bdSequenceNumber::FUN_5663c0;
