// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare log singleton: the channel table it owns (name, channel hash map, subscriber array),
// replacing the table, the deleting destructor and the lazily created instance registered for
// cleanup at exit.
#include "matching.h"

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

class bdString
{
public:
    char *m_buffer;

    bdString(const char *s);
    ~bdString();
};

class bdLogChannel;
class bdHashingClass;

template <class K, class V, class H>
class bdHashMap
{
public:
    void *m_map;
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    unsigned int m_mask;

    bdHashMap(const unsigned int capacity = 4, const float loadFactor = 0.75f)
    {
        createMap(capacity, loadFactor);
    }
    ~bdHashMap();
    void createMap(const unsigned int capacity, const float loadFactor);
};

struct bdPtrArray_525860
{
    void **m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    bdPtrArray_525860() : m_data(0), m_capacity(0), m_size(0)
    {
    }
};

class C_525860 : public bdMemory
{
public:
    bdString m_name;
    bdHashMap<bdString, bdLogChannel *, bdHashingClass> m_channels;
    bdPtrArray_525860 m_subscribers;

    C_525860(const char *name);
    ~C_525860();
};

C_525860::C_525860(const char *name) : m_name(name)
{
}

struct C_523f00 : public bdMemory
{
public:
    C_525860 *m_table;

    C_523f00() : m_table(0)
    {
    }
    virtual __forceinline ~C_523f00()
    {
        delete m_table;
    }

    void FUN_523e80(const char *name);
    static C_523f00 *FUN_523f40();
};

void C_523f00::FUN_523e80(const char *name)
{
    delete m_table;
    m_table = new C_525860(name);
}

typedef void (*bdDestroyFunction)();

struct FnVec_567c10
{
    bdDestroyFunction *data;
    unsigned int capacity;
    unsigned int count;

    void FUN_567c10(const unsigned int n);

    void pushBack(const bdDestroyFunction &fn)
    {
        if (count == capacity)
            FUN_567c10(1);
        data[count] = fn;
        count++;
    }
};

struct C_627ffc
{
    virtual ~C_627ffc();

    FnVec_567c10 vec;
    bool locked;

    static C_627ffc *FUN_438c60();
    void add(const bdDestroyFunction &fn)
    {
        if (!locked)
            vec.pushBack(fn);
    }
};

extern C_523f00 *g_85dea8;


void FUN_523e60()
{
    if (g_85dea8)
    {
        delete g_85dea8;
        g_85dea8 = 0;
    }
}

C_523f00 *C_523f00::FUN_523f40()
{
    if (!g_85dea8)
    {
        g_85dea8 = new C_523f00;
        C_627ffc::FUN_438c60()->add(FUN_523e60);
    }
    return g_85dea8;
}

void *matching_new_523f00()
{
    return new C_523f00;
}
