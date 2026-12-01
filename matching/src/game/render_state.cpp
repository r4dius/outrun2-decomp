#include "matching.h"
typedef unsigned long DWORD;
typedef long HRESULT;

struct IDirect3DDevice9;
struct Device9Vtbl
{
    void *slots[57];
    HRESULT(__stdcall *SetRenderState)(IDirect3DDevice9 *, DWORD, DWORD);  // 0xe4
    HRESULT(__stdcall *GetRenderState)(IDirect3DDevice9 *, DWORD, DWORD *); // 0xe8
    void *slots2[7];
    HRESULT(__stdcall *GetSamplerState)(IDirect3DDevice9 *, DWORD, DWORD, DWORD *); // 0x108
    HRESULT(__stdcall *SetSamplerState)(IDirect3DDevice9 *, DWORD, DWORD, DWORD);   // 0x10c
};
struct IDirect3DDevice9
{
    Device9Vtbl *lpVtbl;
};

struct RenderStateCache
{
    DWORD renderState[210];
    DWORD samplerState[4][33];
    char pad[0x638 - 0x558];
    unsigned char renderSaved[210];
    unsigned char samplerSaved[4][33];
};

extern IDirect3DDevice9 *g_89bd60;
extern RenderStateCache *g_893d20;

void FUN_406870(DWORD state)
{
    DWORD saved = g_893d20->renderState[state];
    DWORD current;
    g_89bd60->lpVtbl->GetRenderState(g_89bd60, state, &current);
    if (saved != current)
        g_89bd60->lpVtbl->SetRenderState(g_89bd60, state, saved);
    g_893d20->renderSaved[state] = 0;
}

void FUN_4068d0(DWORD sampler, DWORD type, DWORD value)
{
    DWORD current;
    g_89bd60->lpVtbl->GetSamplerState(g_89bd60, sampler, type, &current);
    if (value != current)
        g_89bd60->lpVtbl->SetSamplerState(g_89bd60, sampler, type, value);
    g_893d20->samplerState[sampler][type] = current;
    g_893d20->samplerSaved[sampler][type] = 1;
}

struct LicenseWidget
{
    char pad[0x34];
    unsigned char a34, a35;
    short a36, a38;
    int a3c;
    bool a40;
    unsigned char a41, a42, a43, a44;
    char pad2[0x1278 - 0x45];
    int b1278, b127c;
    char pad3[0x12a4 - 0x1280];
    unsigned char c12a4, c12a5;

    bool FUN_48c5b0();
};

bool LicenseWidget::FUN_48c5b0()
{
    a40 = 1;
    a34 = 0;
    a35 = 0;
    a36 = 0;
    a38 = 0;
    a3c = 0;
    a41 = 0;
    a42 = 0;
    a43 = 0;
    a44 = 0;
    b1278 = 0;
    b127c = 0;
    c12a4 = 0;
    c12a5 = 0;
    return true;
}


struct ListNode
{
    char pad[8];
    int value;
    char pad2[0x174 - 0xc];
    ListNode *next;
};

struct NodeList
{
    int count;
    int limit;
    ListNode *head;

    int FUN_4ed7c0();
};

inline ListNode *NodeList_At(NodeList *l, int index)
{
    int k = 0;
    for (ListNode *n = l->head; n; n = n->next)
    {
        if (k == index)
            return n;
        k++;
    }
    return 0;
}

int NodeList::FUN_4ed7c0()
{
    int empty = 0;
    for (int i = 0; i < limit; i++)
    {
        if (i >= count)
            break;
        if (NodeList_At(this, i)->value == 0)
            empty++;
    }
    return count - empty;
}

KEEP_METHOD(bool, LicenseWidget, FUN_48c5b0, ())
KEEP_METHOD(int, NodeList, FUN_4ed7c0, ())
