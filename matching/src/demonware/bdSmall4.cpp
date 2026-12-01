// flags: /O2 /Ob1 /Gy
// Small DemonWare methods without a funcsig (sequence numbers, timers, threads, sockets, hash map
// helpers, DTLS packet fields), named by address.
#include "matching.h"
#include <math.h>

extern "C" __declspec(dllimport) void *__stdcall CreateThread(void *attributes, unsigned long stackSize, void *start,
                                                              void *param, unsigned long flags, unsigned long *id);
extern "C" __declspec(dllimport) unsigned long __stdcall ResumeThread(void *thread);
extern "C" __declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void *handle, unsigned long ms);
extern "C" __declspec(dllimport) int __stdcall CloseHandle(void *handle);
extern "C" __declspec(dllimport) int __stdcall closesocket(unsigned int s);

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

unsigned __int64 FUN_534a90();
float FUN_534ab0(const unsigned __int64 start, const unsigned __int64 end);

// ---------------------------------------------------------------- bdSequenceNumber

class bdSequenceNumber
{
public:
    int m_value;

    bdSequenceNumber(const int value) : m_value(value)
    {
    }

    bdSequenceNumber FUN_5663d0(const bdSequenceNumber &other) const;
    bool FUN_5663f0(const bdSequenceNumber &other) const;
    bool FUN_566410(const bdSequenceNumber &other) const;
    bool FUN_566430(const bdSequenceNumber &other) const;
    void FUN_566240(const bdSequenceNumber &base, const unsigned int a, const unsigned int b);
    bdSequenceNumber *FUN_566450(const bdSequenceNumber &base, const unsigned int a, const unsigned int b);
};

bdSequenceNumber bdSequenceNumber::FUN_5663d0(const bdSequenceNumber &other) const
{
    return bdSequenceNumber(m_value - other.m_value);
}

bool bdSequenceNumber::FUN_5663f0(const bdSequenceNumber &other) const
{
    return m_value > other.m_value;
}

bool bdSequenceNumber::FUN_566410(const bdSequenceNumber &other) const
{
    return m_value < other.m_value;
}

bool bdSequenceNumber::FUN_566430(const bdSequenceNumber &other) const
{
    return m_value <= other.m_value;
}

bdSequenceNumber *bdSequenceNumber::FUN_566450(const bdSequenceNumber &base, const unsigned int a, const unsigned int b)
{
    m_value = -1;
    FUN_566240(base, a, b);
    return this;
}

bdSequenceNumber (bdSequenceNumber::*keep_dw_s4_0)(const bdSequenceNumber &) const = &bdSequenceNumber::FUN_5663d0;
bool (bdSequenceNumber::*keep_dw_s4_1)(const bdSequenceNumber &) const = &bdSequenceNumber::FUN_5663f0;
bool (bdSequenceNumber::*keep_dw_s4_2)(const bdSequenceNumber &) const = &bdSequenceNumber::FUN_566410;
bool (bdSequenceNumber::*keep_dw_s4_3)(const bdSequenceNumber &) const = &bdSequenceNumber::FUN_566430;
bdSequenceNumber *(bdSequenceNumber::*keep_dw_s4_4)(const bdSequenceNumber &, const unsigned int, const unsigned int) =
    &bdSequenceNumber::FUN_566450;

// ---------------------------------------------------------------- millisecond timer

struct bdTimer_566480
{
    unsigned int m_start;

    void FUN_566480();
    void FUN_5664a0();
    bdTimer_566480 *FUN_5664b0();
    float FUN_5664c0();
};

void bdTimer_566480::FUN_566480()
{
    m_start = (unsigned int)(FUN_534a90() / 100);
}

void bdTimer_566480::FUN_5664a0()
{
    m_start = 0;
}

bdTimer_566480 *bdTimer_566480::FUN_5664b0()
{
    m_start = 0;
    return this;
}

float bdTimer_566480::FUN_5664c0()
{
    unsigned int now = (unsigned int)(FUN_534a90() / 100);
    return (float)fabs(FUN_534ab0(m_start, now) * 100.0f);
}

void (bdTimer_566480::*keep_dw_s4_5)() = &bdTimer_566480::FUN_566480;
void (bdTimer_566480::*keep_dw_s4_6)() = &bdTimer_566480::FUN_5664a0;
bdTimer_566480 *(bdTimer_566480::*keep_dw_s4_7)() = &bdTimer_566480::FUN_5664b0;
float (bdTimer_566480::*keep_dw_s4_8)() = &bdTimer_566480::FUN_5664c0;

// ---------------------------------------------------------------- bdPlatformThread / bdPlatformSocket

bool FUN_566730(void *start, void *param, void *&handle, const int priority, const unsigned int stackSize)
{
    handle = CreateThread(0, stackSize, start, param, 4, 0);
    return handle > 0;
}

bool FUN_566760(void *handle)
{
    if (ResumeThread(handle) == 0xffffffff)
        return false;
    return true;
}

unsigned long FUN_566780(void *handle)
{
    return WaitForSingleObject(handle, 0xffffffff);
}

int FUN_566790(void *handle)
{
    return CloseHandle(handle);
}

bool FUN_5667b0(int &handle)
{
    if (handle != -1)
    {
        bool ok = closesocket(handle) == 0;
        handle = -1;
        return ok;
    }
    return true;
}

void *keep_dw_s4_9 = (void *)&FUN_566730;
void *keep_dw_s4_10 = (void *)&FUN_566760;
void *keep_dw_s4_11 = (void *)&FUN_566780;
void *keep_dw_s4_12 = (void *)&FUN_566790;
void *keep_dw_s4_13 = (void *)&FUN_5667b0;

// ---------------------------------------------------------------- hash map destructors: clear, then free the buckets

struct S_5682d0
{
    char pad0[0x10];
    void *m_buckets;

    void FUN_567e20();
    void FUN_568370();
    void FUN_568940();
    void FUN_5689d0();
    void FUN_569fc0();
    void FUN_5682d0();
    void FUN_5688c0();
    void FUN_5689b0();
    void FUN_568d60();
    void FUN_56a020();
};

void S_5682d0::FUN_5682d0()
{
    FUN_567e20();
    bdMemory::operator delete(m_buckets);
}

void S_5682d0::FUN_5688c0()
{
    FUN_568370();
    bdMemory::operator delete(m_buckets);
}

void S_5682d0::FUN_5689b0()
{
    FUN_568940();
    bdMemory::operator delete(m_buckets);
}

void S_5682d0::FUN_568d60()
{
    FUN_5689d0();
    bdMemory::operator delete(m_buckets);
}

void S_5682d0::FUN_56a020()
{
    FUN_569fc0();
    bdMemory::operator delete(m_buckets);
}

void (S_5682d0::*keep_dw_s4_14)() = &S_5682d0::FUN_5682d0;
void (S_5682d0::*keep_dw_s4_15)() = &S_5682d0::FUN_5688c0;
void (S_5682d0::*keep_dw_s4_16)() = &S_5682d0::FUN_5689b0;
void (S_5682d0::*keep_dw_s4_17)() = &S_5682d0::FUN_568d60;
void (S_5682d0::*keep_dw_s4_18)() = &S_5682d0::FUN_56a020;

struct bdNode_5695f0
{
    int m_value;
    bdNode_5695f0 *m_next;
};

struct bdList_5695f0
{
    bdNode_5695f0 *m_head;
    bdNode_5695f0 *m_tail;
    unsigned int m_size;

    void FUN_5695f0();
};

void bdList_5695f0::FUN_5695f0()
{
    while (m_head)
    {
        bdNode_5695f0 *next = m_head->m_next;
        bdMemory::operator delete(m_head);
        m_head = next;
    }
    m_tail = 0;
    m_size = 0;
}

void (bdList_5695f0::*keep_dw_s4_19)() = &bdList_5695f0::FUN_5695f0;

struct S_569470
{
    void FUN_569470(void *node);
};

struct S_569ec0
{
    void *FUN_5693a0(const int key);
    bool FUN_569ec0(const int key, S_569470 *out);
};

bool S_569ec0::FUN_569ec0(const int key, S_569470 *out)
{
    void *node = FUN_5693a0(key);
    if (node)
    {
        out->FUN_569470(node);
        return true;
    }
    return false;
}

bool (S_569ec0::*keep_dw_s4_20)(const int, S_569470 *) = &S_569ec0::FUN_569ec0;

struct bdHashMap_56d9a0
{
    int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    void **m_buckets;

    void *FUN_56d9a0() const;
};

void *bdHashMap_56d9a0::FUN_56d9a0() const
{
    if (!m_size)
        return 0;
    unsigned int i = 0;
    while (i < m_capacity && !m_buckets[i])
        i++;
    return m_buckets[i];
}

void *(bdHashMap_56d9a0::*keep_dw_s4_21)() const = &bdHashMap_56d9a0::FUN_56d9a0;

// ---------------------------------------------------------------- bdDTLSAssociation::connect

struct bdDTLSAssociation_56bd30
{
    char pad0[0x38];
    int m_state;

    void FUN_56b3d0();
    void FUN_56bd30();
};

void bdDTLSAssociation_56bd30::FUN_56bd30()
{
    FUN_56b3d0();
    m_state = 1;
}

void (bdDTLSAssociation_56bd30::*keep_dw_s4_22)() = &bdDTLSAssociation_56bd30::FUN_56bd30;

// ---------------------------------------------------------------- QoS packets

struct bdQoSPacket_56ede0
{
    unsigned char m_type;
    char pad1[0xf];
    bool m_10;
    char pad11[3];
    void *m_data;
    unsigned int m_dataSize;

    bdQoSPacket_56ede0 *FUN_56ede0();
    void FUN_56ee00();
    void *FUN_56ee70() const;
};

bdQoSPacket_56ede0 *bdQoSPacket_56ede0::FUN_56ede0()
{
    m_type = 0x29;
    m_10 = true;
    m_data = 0;
    m_dataSize = 0;
    return this;
}

void bdQoSPacket_56ede0::FUN_56ee00()
{
    if (m_data)
    {
        bdMemory::operator delete(m_data);
        m_data = 0;
        m_dataSize = 0;
    }
}

void *bdQoSPacket_56ede0::FUN_56ee70() const
{
    return m_data;
}

struct bdQoSProbeTime_56ee30
{
    char pad0[8];
    unsigned __int64 m_time;

    void FUN_56ee30(const unsigned __int64 time);
    float FUN_56ee50();
};

void bdQoSProbeTime_56ee30::FUN_56ee30(const unsigned __int64 time)
{
    m_time = time;
}

float bdQoSProbeTime_56ee30::FUN_56ee50()
{
    return FUN_534ab0(m_time, FUN_534a90());
}

bdQoSPacket_56ede0 *(bdQoSPacket_56ede0::*keep_dw_s4_23)() = &bdQoSPacket_56ede0::FUN_56ede0;
void (bdQoSPacket_56ede0::*keep_dw_s4_24)() = &bdQoSPacket_56ede0::FUN_56ee00;
void *(bdQoSPacket_56ede0::*keep_dw_s4_25)() const = &bdQoSPacket_56ede0::FUN_56ee70;
void (bdQoSProbeTime_56ee30::*keep_dw_s4_26)(const unsigned __int64) = &bdQoSProbeTime_56ee30::FUN_56ee30;
float (bdQoSProbeTime_56ee30::*keep_dw_s4_27)() = &bdQoSProbeTime_56ee30::FUN_56ee50;

// ---------------------------------------------------------------- byte budget

struct bdBudget_56f170
{
    int m_bytes;
    bool m_used;

    bdBudget_56f170 *FUN_56f170();
    void FUN_56f180();
    bool FUN_56f1d0(const int unused) const;
    void FUN_56f1e0(const int bytes);
};

bdBudget_56f170 *bdBudget_56f170::FUN_56f170()
{
    m_bytes = 0;
    m_used = false;
    return this;
}

void bdBudget_56f170::FUN_56f180()
{
    m_bytes = 0;
    m_used = false;
}

bool bdBudget_56f170::FUN_56f1d0(const int unused) const
{
    return m_bytes > 0;
}

void bdBudget_56f170::FUN_56f1e0(const int bytes)
{
    m_bytes -= bytes;
    m_used = true;
}

bdBudget_56f170 *(bdBudget_56f170::*keep_dw_s4_28)() = &bdBudget_56f170::FUN_56f170;
void (bdBudget_56f170::*keep_dw_s4_29)() = &bdBudget_56f170::FUN_56f180;
bool (bdBudget_56f170::*keep_dw_s4_30)(const int) const = &bdBudget_56f170::FUN_56f1d0;
void (bdBudget_56f170::*keep_dw_s4_31)(const int) = &bdBudget_56f170::FUN_56f1e0;

struct S_56f200
{
    unsigned char m_0;
    char pad1[0x13];
    int m_14;

    unsigned char FUN_56f200() const;
    void *FUN_56f230();
};

unsigned char S_56f200::FUN_56f200() const
{
    return m_0;
}

void *S_56f200::FUN_56f230()
{
    return &m_14;
}

unsigned char (S_56f200::*keep_dw_s4_32)() const = &S_56f200::FUN_56f200;
void *(S_56f200::*keep_dw_s4_33)() = &S_56f200::FUN_56f230;

// ---------------------------------------------------------------- DTLS header fields

struct bdDTLSHeader_56f5c0
{
    int m_vtable;
    unsigned char m_type;
    unsigned char m_version;
    unsigned short m_vtag;
    unsigned short m_counter;
    char pada[2];
    unsigned short m_c;
    char pade[0x16 - 0xe];
    unsigned short m_16;
    char pad18[2];
    unsigned short m_1a;
    unsigned short m_1c;

    unsigned char FUN_56f5c0() const;
    unsigned short FUN_56f5d0() const;
    unsigned short FUN_56f5e0() const;
    unsigned short FUN_56f920() const;
    unsigned short FUN_570530() const;
    unsigned short FUN_570540() const;
    unsigned short FUN_570550() const;
};

unsigned char bdDTLSHeader_56f5c0::FUN_56f5c0() const
{
    return m_type;
}

unsigned short bdDTLSHeader_56f5c0::FUN_56f5d0() const
{
    return m_vtag;
}

unsigned short bdDTLSHeader_56f5c0::FUN_56f5e0() const
{
    return m_counter;
}

unsigned short bdDTLSHeader_56f5c0::FUN_56f920() const
{
    return m_c;
}

unsigned short bdDTLSHeader_56f5c0::FUN_570530() const
{
    return m_16;
}

unsigned short bdDTLSHeader_56f5c0::FUN_570540() const
{
    return m_1a;
}

unsigned short bdDTLSHeader_56f5c0::FUN_570550() const
{
    return m_1c;
}

unsigned char (bdDTLSHeader_56f5c0::*keep_dw_s4_34)() const = &bdDTLSHeader_56f5c0::FUN_56f5c0;
unsigned short (bdDTLSHeader_56f5c0::*keep_dw_s4_35)() const = &bdDTLSHeader_56f5c0::FUN_56f5d0;
unsigned short (bdDTLSHeader_56f5c0::*keep_dw_s4_36)() const = &bdDTLSHeader_56f5c0::FUN_56f5e0;
unsigned short (bdDTLSHeader_56f5c0::*keep_dw_s4_37)() const = &bdDTLSHeader_56f5c0::FUN_56f920;
unsigned short (bdDTLSHeader_56f5c0::*keep_dw_s4_38)() const = &bdDTLSHeader_56f5c0::FUN_570530;
unsigned short (bdDTLSHeader_56f5c0::*keep_dw_s4_39)() const = &bdDTLSHeader_56f5c0::FUN_570540;
unsigned short (bdDTLSHeader_56f5c0::*keep_dw_s4_40)() const = &bdDTLSHeader_56f5c0::FUN_570550;

struct bdDTLSData_570a90
{
    unsigned char m_type;
    char pad1[7];
    unsigned __int64 m_time;
    int m_10;
    int m_14;

    bdDTLSData_570a90 *FUN_570a90(const int a, const int b);
    unsigned __int64 FUN_570ad0() const;
    bdDTLSData_570a90 *FUN_570ac0();
};

bdDTLSData_570a90 *bdDTLSData_570a90::FUN_570a90(const int a, const int b)
{
    m_type = 0x28;
    m_10 = b;
    m_14 = a;
    m_time = FUN_534a90();
    return this;
}

unsigned __int64 bdDTLSData_570a90::FUN_570ad0() const
{
    return m_time;
}

bdDTLSData_570a90 *bdDTLSData_570a90::FUN_570ac0()
{
    return this;
}

bdDTLSData_570a90 *(bdDTLSData_570a90::*keep_dw_s4_41)(const int, const int) = &bdDTLSData_570a90::FUN_570a90;
unsigned __int64 (bdDTLSData_570a90::*keep_dw_s4_42)() const = &bdDTLSData_570a90::FUN_570ad0;
bdDTLSData_570a90 *(bdDTLSData_570a90::*keep_dw_s4_43)() = &bdDTLSData_570a90::FUN_570ac0;
