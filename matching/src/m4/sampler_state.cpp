#include "matching.h"
#include "d3d9_min.h"
// Cached sampler state change that returns the previous value.

extern IDirect3DDevice9 *g_89bd60;

// NONMATCHING: EXE passes the sampler on the stack and the type and value in edi and esi
DWORD FUN_408960(DWORD sampler, DWORD type, DWORD value)
{
    DWORD old;
    g_89bd60->GetSamplerState(sampler, type, &old);
    if (value != old)
        g_89bd60->SetSamplerState(sampler, type, value);
    return old;
}
