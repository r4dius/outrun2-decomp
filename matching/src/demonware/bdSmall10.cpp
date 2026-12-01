// flags: /O2 /Ob1 /Gy
// DemonWare: the second (non-LTCG) copy of bdFactory<bdLobbyMessage>::registerClass, float
// connection statistics.
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);

// ---------------------------------------------------------------- bdFactory<bdLobbyMessage>::registerClass

struct bdCreatorBase_52eef0;

struct bdFactoryMap_52eef0
{
    bool put(const unsigned int &id, bdCreatorBase_52eef0 *const &creator);
};

struct bdFactory_52eef0
{
    int m_0;
    bdFactoryMap_52eef0 m_creators;

    void FUN_52eef0(const unsigned int id, bdCreatorBase_52eef0 *creator);
};

void bdFactory_52eef0::FUN_52eef0(const unsigned int id, bdCreatorBase_52eef0 *creator)
{
    if (!m_creators.put(id, creator))
    {
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40("../bdCore/bdUtilities/bdFactory.inl",
                                "void __thiscall bdFactory<class bdLobbyMessage>::registerClass(const unsigned int,class "
                                "bdCreatorBase<class bdLobbyMessage> *)",
                                0x43, "dw/warn/"),
                   "factory", "Creator already registered for object type.");
    }
}

void (bdFactory_52eef0::*keep_dw_s10_0)(const unsigned int, bdCreatorBase_52eef0 *) = &bdFactory_52eef0::FUN_52eef0;

// ---------------------------------------------------------------- bdUnicastConnection float statistics

struct bdConnectionStats_55e3c0
{
    char pad0[0x34];
    float m_max;
    float m_min;
    float m_avg;

    void FUN_55e3c0(const float v);
};

void bdConnectionStats_55e3c0::FUN_55e3c0(const float v)
{
    m_max = m_max > v ? m_max : v;
    m_min = m_min < v ? m_min : v;
    if (m_avg == 0.0f)
        m_avg = v;
    else
        m_avg = (v + m_avg) * 0.5f;
}

void (bdConnectionStats_55e3c0::*keep_dw_s10_1)(const float) = &bdConnectionStats_55e3c0::FUN_55e3c0;
