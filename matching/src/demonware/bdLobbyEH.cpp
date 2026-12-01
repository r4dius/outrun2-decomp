// flags: /O2 /Ob1 /GL /Gy /EHsc
// DemonWare lobby service: lazily created task managers (new inside an unwind frame).
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);
extern bool g_85dea4;

#define BD_LOG(channel, file, line, sub, msg)                                                         \
    {                                                                                                  \
        bdLogMessage m;                                                                                \
        FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, channel), sub, msg);                          \
    }

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

class bdConnection
{
public:
    enum Status
    {
        BD_NOT_CONNECTED,
        BD_CONNECTING,
        BD_CONNECTED,
        BD_DISCONNECTING,
        BD_DISCONNECTED
    };
};

class bdLobbyConnection
{
public:
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual bdConnection::Status getStatus();
};

class bdRemoteTaskManager;

class bdProfiles : public bdMemory
{
public:
    bdProfiles(bdRemoteTaskManager *remoteTaskManager);
    int m_a;
    int m_b;
};

class bdMessageStore : public bdMemory
{
public:
    bdMessageStore(bdRemoteTaskManager *remoteTaskManager);
    int m_a[5];
};

class bdMatchMaking : public bdMemory
{
public:
    bdMatchMaking(bdRemoteTaskManager *remoteTaskManager);
    int m_a;
    int m_b;
};

class bdStats : public bdMemory
{
public:
    bdStats(bdRemoteTaskManager *remoteTaskManager);
    int m_a;
    int m_b;
};

class bdFriends : public bdMemory
{
public:
    bdFriends(bdRemoteTaskManager *remoteTaskManager);
    int m_a;
    int m_b;
};

class bdStorage : public bdMemory
{
public:
    bdStorage(bdRemoteTaskManager *remoteTaskManager);
    int m_a;
    int m_b;
};

class bdLobbyServiceImpl
{
public:
    int m_pad0;
    bdRemoteTaskManager *m_remoteTaskManager;
    bdProfiles *m_profiles;
    bdMessageStore *m_messageStore;
    int m_pad10;
    bdMatchMaking *m_matchMaking;
    bdStats *m_stats;
    bdFriends *m_friends;
    int m_pad20;
    bdStorage *m_storage;
    int m_pad28;
    bdLobbyConnection *m_lobbyConnection;

    bdProfiles *getProfilesManager();
    bdMessageStore *getMessageStore();
    bdMatchMaking *getMatchMaking();
    bdStats *getStats();
    bdFriends *getFriends();
    bdStorage *getStorage();
};

bdProfiles *bdLobbyServiceImpl::getProfilesManager()
{
    if (m_lobbyConnection && m_lobbyConnection->getStatus() == bdConnection::BD_CONNECTED)
    {
        if (!m_profiles)
            m_profiles = new bdProfiles(m_remoteTaskManager);
        return m_profiles;
    }
    BD_LOG("dw/warn/", ".\\bdLobbyService.cpp", 0xa7, "lobbyservice", "Not connected.");
    return 0;
}

bdMessageStore *bdLobbyServiceImpl::getMessageStore()
{
    if (!m_lobbyConnection || m_lobbyConnection->getStatus() != bdConnection::BD_CONNECTED)
        BD_LOG("dw/warn/", ".\\bdLobbyService.cpp", 0xb6, "lobbyservice", "Not connected.");
    if (!m_messageStore)
        m_messageStore = new bdMessageStore(m_remoteTaskManager);
    return m_messageStore;
}

bdMatchMaking *bdLobbyServiceImpl::getMatchMaking()
{
    if (m_lobbyConnection && m_lobbyConnection->getStatus() == bdConnection::BD_CONNECTED)
    {
        if (!m_matchMaking)
            m_matchMaking = new bdMatchMaking(m_remoteTaskManager);
        return m_matchMaking;
    }
    BD_LOG("dw/warn/", ".\\bdLobbyService.cpp", 0xc5, "lobbyservice", "Not connected.");
    return 0;
}

bdStats *bdLobbyServiceImpl::getStats()
{
    if (m_lobbyConnection && m_lobbyConnection->getStatus() == bdConnection::BD_CONNECTED)
    {
        if (!m_stats)
            m_stats = new bdStats(m_remoteTaskManager);
        return m_stats;
    }
    BD_LOG("dw/warn/", ".\\bdLobbyService.cpp", 0xd3, "lobbyservice", "Not connected.");
    return 0;
}

bdFriends *bdLobbyServiceImpl::getFriends()
{
    if (m_lobbyConnection && m_lobbyConnection->getStatus() == bdConnection::BD_CONNECTED)
    {
        if (!m_friends)
            m_friends = new bdFriends(m_remoteTaskManager);
        return m_friends;
    }
    BD_LOG("dw/warn/", ".\\bdLobbyService.cpp", 0xf1, "lobbyservice", "Not connected.");
    return 0;
}

bdStorage *bdLobbyServiceImpl::getStorage()
{
    if (m_lobbyConnection && m_lobbyConnection->getStatus() == bdConnection::BD_CONNECTED)
    {
        if (!m_storage)
            m_storage = new bdStorage(m_remoteTaskManager);
        return m_storage;
    }
    BD_LOG("dw/warn/", ".\\bdLobbyService.cpp", 0x101, "lobbyservice", "Not connected.");
    return 0;
}

bdProfiles *(bdLobbyServiceImpl::*keep_dw_lg0)() = &bdLobbyServiceImpl::getProfilesManager;
bdMessageStore *(bdLobbyServiceImpl::*keep_dw_lg1)() = &bdLobbyServiceImpl::getMessageStore;
bdMatchMaking *(bdLobbyServiceImpl::*keep_dw_lg2)() = &bdLobbyServiceImpl::getMatchMaking;
bdStats *(bdLobbyServiceImpl::*keep_dw_lg3)() = &bdLobbyServiceImpl::getStats;
bdFriends *(bdLobbyServiceImpl::*keep_dw_lg4)() = &bdLobbyServiceImpl::getFriends;
bdStorage *(bdLobbyServiceImpl::*keep_dw_lg5)() = &bdLobbyServiceImpl::getStorage;
