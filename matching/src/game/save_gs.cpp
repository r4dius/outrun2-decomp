// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS /EHsc
// Save files in the SaveGame folder (buffer security checks, exception handling).
#include "matching.h"
#include <stdio.h>
#include <string.h>
#include <new>

typedef unsigned long DWORD;
typedef void *HANDLE;
typedef int BOOL;
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_NORMAL 0x80
extern "C" __declspec(dllimport) HANDLE __stdcall CreateFileA(const char *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
extern "C" __declspec(dllimport) BOOL __stdcall WriteFile(HANDLE, const void *, DWORD, DWORD *, void *);
extern "C" __declspec(dllimport) BOOL __stdcall ReadFile(HANDLE, void *, DWORD, DWORD *, void *);
extern "C" __declspec(dllimport) BOOL __stdcall FlushFileBuffers(HANDLE);
extern "C" __declspec(dllimport) BOOL __stdcall CloseHandle(HANDLE);
extern "C" __declspec(dllimport) DWORD __stdcall GetFileSize(HANDLE, DWORD *);

const char *FUN_406b70();
int FUN_406bd0(const char *name);

static int FUN_406c50(const char *name, const void *data, DWORD size)
{
    DWORD written = 0;
    char path[0x400];
    const char *dir = FUN_406b70();
    if (!dir)
        return 1;
    strcpy(path, dir);
    strcpy(path + strlen(path), name);
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE)
        return 1;
    DWORD header = size;
    if (!WriteFile(h, &header, 4, &written, 0))
    {
        CloseHandle(h);
        return 2;
    }
    if (!WriteFile(h, data, size, &written, 0))
    {
        CloseHandle(h);
        return 2;
    }
    if (!FlushFileBuffers(h))
    {
        CloseHandle(h);
        return 7;
    }
    if (!CloseHandle(h))
    {
        CloseHandle(h);
        return 6;
    }
    return 0;
}

static bool FUN_406db0(const char *name)
{
    char path[0x400];
    const char *dir = FUN_406b70();
    if (dir)
    {
        strcpy(path, dir);
        strcpy(path + strlen(path), name);
        HANDLE h = CreateFileA(path, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        CloseHandle(h);
    }
    return true;
}

static int FUN_406e50(const char *name, void *data, DWORD size)
{
    DWORD read;
    DWORD stored;
    char path[0x400];
    const char *dir = FUN_406b70();
    if (!dir)
        return 1;
    strcpy(path, dir);
    strcpy(path + strlen(path), name);
    HANDLE h = CreateFileA(path, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE)
        return 9;
    GetFileSize(h, 0);
    if (!ReadFile(h, &stored, 4, &read, 0))
    {
        CloseHandle(h);
        return 10;
    }
    if (stored != size)
    {
        CloseHandle(h);
        return 11;
    }
    ReadFile(h, data, size, &read, 0);
    return CloseHandle(h) ? 0 : 13;
}

struct Car_4471a0
{
    Car_4471a0();
    static void *operator new(size_t, void *p)
    {
        return p;
    }
    static void operator delete(void *, void *);
    char pad[0x40c];
};

struct SaveFile_8a8c7c
{
    char name[0x130];
    char *data;
    DWORD size;
    char dirty;

    char FUN_423030(const char *file, DWORD bytes);
    char flush()
    {
        if (!data)
            return 0;
        if (dirty)
        {
            if (!FUN_406c50(name, data, size))
                dirty = 0;
        }
        return 1;
    }
};

char SaveFile_8a8c7c::FUN_423030(const char *file, DWORD bytes)
{
    if (data)
    {
        delete[] data;
        data = 0;
        size = 0;
    }
    size = bytes;
    data = new char[bytes];
    strcpy(name, file);
    if (FUN_406db0(name))
        FUN_406e50(name, data, size);
    else
    {
        memset(data, 0, size);
        if (FUN_406c50(name, data, size))
            return 0;
    }
    dirty = 0;
    return 1;
}

struct SaveSlot_7457cc
{
    unsigned short id;
    short pad2;
    int pad4;
};

extern char g_625d58[];
extern char g_625d68[];
extern char g_625d78[];
extern char g_7b17f8_s[];
extern int g_7b17f8;
extern Car_4471a0 *g_7b17f0_a;
extern const char *g_7457ac[4];
extern SaveSlot_7457cc g_7457cc[];
extern Car_4471a0 g_7c23e0_n;
extern SaveFile_8a8c7c *g_8a8c7c_s;
extern int g_8a8c78;
void *FUN_453070();
void FUN_448520(int idx);

int FUN_416380()
{
    int count = 0;
    if (FUN_406db0(g_625d78))
        FUN_406e50(g_625d78, g_7b17f8_s, 0x10be4);
    for (int i = 0; i < 4; i++)
    {
        if (FUN_406db0(g_7457ac[i]))
        {
            FUN_406e50(g_7457ac[i], &g_7b17f0_a[i], 0x40c);
            count++;
        }
    }
    if (!count)
        return 0x15;
    FUN_448520(g_7b17f8);
    return 1;
}
KEEP_FUNCTION(FUN_416380)

int FUN_4164d0()
{
    FUN_406c50(g_625d78, g_7b17f8_s, 0x10be4);
    return 1;
}
KEEP_FUNCTION(FUN_4164d0)

// NONMATCHING: the EXE leaves the unwind state at 1 after the second construction
char FUN_416500(int idx)
{
    if (idx < 0 || idx >= 4)
        return 1;
    new (&g_7b17f0_a[idx]) Car_4471a0;
    if (idx == g_7b17f8)
        new (&g_7c23e0_n) Car_4471a0;
    if (FUN_406db0(g_7457ac[idx]) && FUN_406bd0(g_7457ac[idx]))
        return 0;
    return 1;
}
KEEP_FUNCTION(FUN_416500)

char FUN_4165c0()
{
    if (FUN_406db0(g_625d68))
        FUN_406e50(g_625d68, FUN_453070(), 0x2c90);
    return 1;
}
KEEP_FUNCTION(FUN_4165c0)

char FUN_4165f0()
{
    FUN_406c50(g_625d68, FUN_453070(), 0x2c90);
    return 1;
}
KEEP_FUNCTION(FUN_4165f0)

static inline int slot_416700(char on, char k2, unsigned char k3, unsigned char k4, char k5,
                              unsigned char k6, unsigned char k7)
{
    if (on)
    {
        int idx = ((((k2 == 0) * 2 + k3) * 2 + k4) * 20 + k7) * 2 + k6 + 0x54;
        if (k5)
            idx += 10;
        return idx;
    }
    return k7;
}

int FUN_416700(char on, char k2, unsigned char k3, unsigned char k4, char k5, unsigned char k6,
               unsigned char k7)
{
    char name[0x104];
    int idx = slot_416700(on, k2, k3, k4, k5, k6, k7);
    if (!g_8a8c7c_s->data)
    {
        sprintf(name, g_625d58, g_7457cc[idx].id);
        g_8a8c7c_s->FUN_423030(name, 0x17ff0);
        g_8a8c78 = idx;
        return idx;
    }
    return -1;
}
KEEP_FUNCTION(FUN_416700)

char FUN_4167f0()
{
    return g_8a8c7c_s->flush();
}
KEEP_FUNCTION(FUN_4167f0)
