// flags: /O2 /Ob1 /GL /Gy /GS
// Asynchronous sector reads from the game data file.
#include "matching.h"
#include <stdio.h>
#include <string.h>

struct Overlapped_4242f0
{
    unsigned long Internal;
    unsigned long InternalHigh;
    unsigned long Offset;
    unsigned long OffsetHigh;
    void *hEvent;
};

extern "C" __declspec(dllimport) unsigned long __stdcall SetFilePointer(void *, long, long *, unsigned long);
extern "C" __declspec(dllimport) int __stdcall ReadFile(void *, void *, unsigned long, unsigned long *, Overlapped_4242f0 *);
extern "C" __declspec(dllimport) unsigned long __stdcall GetLastError();
extern "C" __declspec(dllimport) int __stdcall CancelIo(void *);
extern "C" __declspec(dllimport) void *__stdcall CreateFileA(const char *, unsigned long, unsigned long, void *, unsigned long,
                                                             unsigned long, void *);
extern "C" __declspec(dllimport) unsigned long __stdcall GetFileSize(void *, unsigned long *);
extern "C" __declspec(dllimport) unsigned long __stdcall ResumeThread(void *);
extern "C" __declspec(dllimport) void __stdcall OutputDebugStringA(const char *);

struct File_4242f0
{
    void *handle;
    int pad4;
    long base;
    int padc;
    unsigned long size;
};

extern Overlapped_4242f0 g_955ac4;

unsigned long FUN_4242f0(void *buffer, int sector, int count, File_4242f0 *file)
{
    if (file)
    {
        g_955ac4.Offset = sector << 11;
        g_955ac4.OffsetHigh = 0;
        g_955ac4.hEvent = 0;
        unsigned long read = 0;
        SetFilePointer(file->handle, file->base, 0, 0);
        if (ReadFile(file->handle, buffer, count << 11, &read, &g_955ac4) || GetLastError() != 0x3e5)
            return read;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4242f0)

void FUN_424360(File_4242f0 *file)
{
    CancelIo(file->handle);
}
KEEP_FUNCTION(FUN_424360)

extern const char g_625e4c[];
extern const char g_625e48[];
extern const char g_625e44[];
extern const char g_625e28[];
extern char g_95b008[];
extern char g_95b004;
extern void *g_752fdc;
extern void *g_955ad8;
float FUN_449df0();

File_4242f0 *FUN_4240e0(const char *name, const char *mode, File_4242f0 *file)
{
    char path[0x200];
    if (file)
    {
        if (_strnicmp(name, g_625e4c, 2) && _strnicmp(name, g_625e48, 2))
            sprintf(path, g_625e44, name);
        else
            strcpy(path, name);
        void *handle;
        if (strchr(mode, 'w'))
        {
            handle = CreateFileA(path, 0x40000000, 0, 0, 5, 0, 0);
            if (handle == (void *)-1)
                handle = CreateFileA(path, 0x40000000, 0, 0, 4, 0, 0);
        }
        else if (strchr(mode, 'x'))
        {
            if (!g_95b008[0])
            {
                g_752fdc = (void *)-1;
                strcpy(g_95b008, path);
                g_95b004 = 1;
                ResumeThread(g_955ad8);
                return 0;
            }
            if (strcmp(path, g_95b008) || g_95b004)
                return 0;
            handle = g_752fdc;
            g_95b008[0] = 0;
        }
        else
        {
            float start = FUN_449df0();
            handle = CreateFileA(path, 0x80000000, 1, 0, 3, 0x60000000, 0);
            if (FUN_449df0() - start > 0.5f)
                OutputDebugStringA(g_625e28);
        }
        if (handle != (void *)-1)
        {
            file->handle = handle;
            file->size = GetFileSize(handle, 0);
            return file;
        }
    }
    return 0;
}
KEEP_FUNCTION(FUN_4240e0)
