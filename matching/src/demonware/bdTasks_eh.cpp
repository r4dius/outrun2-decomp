// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare lobby service calls that pack a flag (and an object) into a bit buffer and start a
// remote task with it.
#include "matching.h"

class D_5236c0
{
public:
    D_5236c0(const unsigned int size, const bool typeChecked);
    virtual ~D_5236c0();

    void FUN_523cd0(const unsigned int type);
    void FUN_5236e0(const void *bits, const unsigned int numBits);

    void writeBool(const bool value)
    {
        FUN_523cd0(3);
        FUN_5236e0(&value, 8);
    }

    void writeRaw64(const unsigned __int64 value)
    {
        FUN_5236e0(&value, 64);
    }

    void writeUInt64(const unsigned __int64 &value)
    {
        FUN_523cd0(10);
        writeRaw64(value);
    }

    void writeRaw32(const unsigned int value)
    {
        FUN_5236e0(&value, 32);
    }

    void writeUInt32(const unsigned int &value)
    {
        FUN_523cd0(8);
        writeRaw32(value);
    }

    void writeInt32(const int &value)
    {
        FUN_523cd0(7);
        writeRaw32(value);
    }

    void writeBit(const bool &value)
    {
        FUN_523cd0(1);
        if (value)
        {
            const unsigned char bit = 0xff;
            FUN_5236e0(&bit, 1);
        }
        else
        {
            const unsigned char bit = 0;
            FUN_5236e0(&bit, 1);
        }
    }

    void writeBlob(const void *data, const unsigned int size)
    {
        FUN_523cd0(0x13);
        writeUInt32(size);
        FUN_5236e0(data, size * 8);
    }

    char m_data[0x20];
};

class bdRemoteTask;

struct Blob8_52af90
{
    unsigned char m_data[8];
};

class bdSerializable_52e2d0
{
public:
    virtual void vf0();
    virtual bool serialize(D_5236c0 &buffer);
};

class bdRemoteTaskManager_52e620
{
public:
    int FUN_52e620(bdRemoteTask *&task, const unsigned int service, const unsigned int function, D_5236c0 &buffer);
};

struct bdLobbyCall_52e2d0
{
    int m_error;
    bdRemoteTaskManager_52e620 *m_manager;

    bdRemoteTask *FUN_52e2d0(const bool flag, bdSerializable_52e2d0 *object);
    bdRemoteTask *FUN_52aef0(const bool flag);
    bdRemoteTask *FUN_52abb0(const bool flag, const unsigned __int64 id);
    bdRemoteTask *FUN_52ac80(const bool flag, const unsigned __int64 id);
    bdRemoteTask *FUN_52ad50(const bool flag, const unsigned __int64 id);
    bdRemoteTask *FUN_52ae20(const bool flag, const unsigned __int64 id);
    bdRemoteTask *FUN_52be90(const bool flag, const unsigned __int64 id);
    bdRemoteTask *FUN_52bf60(const bool flag, const unsigned __int64 id);
    bdRemoteTask *FUN_5282b0(const bool flag, const unsigned int value, const bool bit);
    bdRemoteTask *FUN_52af90(const bool flag, const unsigned __int64 id, const Blob8_52af90 key);
};

bdRemoteTask *bdLobbyCall_52e2d0::FUN_52e2d0(const bool flag, bdSerializable_52e2d0 *object)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    object->serialize(buffer);
    m_error = m_manager->FUN_52e620(task, 8, 1, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52e2d0::FUN_52aef0(const bool flag)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    m_error = m_manager->FUN_52e620(task, 9, 5, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52e2d0::FUN_52abb0(const bool flag, const unsigned __int64 id)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeUInt64(id);
    m_error = m_manager->FUN_52e620(task, 9, 1, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52e2d0::FUN_52ac80(const bool flag, const unsigned __int64 id)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeUInt64(id);
    m_error = m_manager->FUN_52e620(task, 9, 2, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52e2d0::FUN_52ad50(const bool flag, const unsigned __int64 id)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeUInt64(id);
    m_error = m_manager->FUN_52e620(task, 9, 3, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52e2d0::FUN_52ae20(const bool flag, const unsigned __int64 id)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeUInt64(id);
    m_error = m_manager->FUN_52e620(task, 9, 4, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52e2d0::FUN_52be90(const bool flag, const unsigned __int64 id)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeUInt64(id);
    m_error = m_manager->FUN_52e620(task, 10, 4, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52e2d0::FUN_52bf60(const bool flag, const unsigned __int64 id)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeUInt64(id);
    m_error = m_manager->FUN_52e620(task, 10, 5, buffer);
    return task;
}

struct bdLobbyCall_52b770
{
    bdRemoteTaskManager_52e620 *m_manager;
    int m_error;

    bdRemoteTask *FUN_52b770(const unsigned __int64 id, bdSerializable_52e2d0 *object);
    bdRemoteTask *FUN_526120(const void *id);
    bdRemoteTask *FUN_526040(const bool flag, const void *id);
    bdRemoteTask *FUN_52b220(const bool flag, const int value, bdSerializable_52e2d0 *object, const unsigned __int64 id);
    bdRemoteTask *FUN_52b320(const bool flag, const int value, const unsigned __int64 id);
    bdRemoteTask *FUN_52b410(const int value, const unsigned __int64 id);
};

bdRemoteTask *bdLobbyCall_52b770::FUN_52b770(const unsigned __int64 id, bdSerializable_52e2d0 *object)
{
    D_5236c0 buffer(0, true);
    buffer.writeBool(false);
    buffer.writeUInt64(id);
    if (object)
        object->serialize(buffer);
    bdRemoteTask *task = 0;
    m_error = m_manager->FUN_52e620(task, 4, 6, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52b770::FUN_526120(const void *id)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(false);
    buffer.writeBlob(id, 8);
    m_error = m_manager->FUN_52e620(task, 5, 4, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52b770::FUN_526040(const bool flag, const void *id)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeBlob(id, 8);
    m_error = m_manager->FUN_52e620(task, 5, 3, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52e2d0::FUN_5282b0(const bool flag, const unsigned int value, const bool bit)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeUInt32(value);
    buffer.writeBit(bit);
    m_error = m_manager->FUN_52e620(task, 6, 1, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52b770::FUN_52b220(const bool flag, const int value, bdSerializable_52e2d0 *object,
                                              const unsigned __int64 id)
{
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeInt32(value);
    buffer.writeUInt64(id);
    if (object)
        object->serialize(buffer);
    bdRemoteTask *task = 0;
    m_error = m_manager->FUN_52e620(task, 4, 1, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52b770::FUN_52b320(const bool flag, const int value, const unsigned __int64 id)
{
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeInt32(value);
    buffer.writeUInt64(id);
    bdRemoteTask *task = 0;
    m_error = m_manager->FUN_52e620(task, 4, 2, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52b770::FUN_52b410(const int value, const unsigned __int64 id)
{
    D_5236c0 buffer(0, true);
    buffer.writeBool(false);
    buffer.writeInt32(value);
    buffer.writeUInt64(id);
    bdRemoteTask *task = 0;
    m_error = m_manager->FUN_52e620(task, 4, 3, buffer);
    return task;
}

bdRemoteTask *bdLobbyCall_52e2d0::FUN_52af90(const bool flag, const unsigned __int64 id, const Blob8_52af90 key)
{
    bdRemoteTask *task = 0;
    D_5236c0 buffer(0, true);
    buffer.writeBool(flag);
    buffer.writeUInt64(id);
    buffer.writeBlob(&key, sizeof(key));
    m_error = m_manager->FUN_52e620(task, 9, 8, buffer);
    return task;
}
