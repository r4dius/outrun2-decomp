// flags: /O2 /Ob1 /Gy /EHsc
// Callers outside link-time code generation: they keep these DemonWare members plain __thiscall
// (with only /GL callers LTCG would pass this on the stack).
#include "matching.h"

class bdHash
{
public:
    virtual ~bdHash() {}
};

class bdHashTiger192 : public bdHash
{
public:
    bdHashTiger192();
    virtual ~bdHashTiger192();
};

void *matching_new_dw_525c30()
{
    return new bdHashTiger192;
}

class bdCypher
{
public:
    virtual ~bdCypher() {}
};

class bdCypher3Des : public bdCypher
{
public:
    bdCypher3Des();
    virtual ~bdCypher3Des();
};

void *matching_new_dw_566170()
{
    return new bdCypher3Des;
}

class bdHMac
{
public:
    virtual ~bdHMac() {}
};

class bdHMacSHA1 : public bdHMac
{
public:
    bdHMacSHA1(const unsigned char *const key, const unsigned int keyLength);
    virtual ~bdHMacSHA1();
    int m_pad4;
    int m_state[4];
};

void *matching_new_dw_5665f0(const unsigned char *key, unsigned int keyLength)
{
    return new bdHMacSHA1(key, keyLength);
}
