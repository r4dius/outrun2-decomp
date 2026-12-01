// Saves and restores the render states touched by the 2D overlays.
#include "matching.h"

struct Unknown_41b5c0
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct Device_41b5c0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual long __stdcall SetRenderState(int, unsigned long);
    virtual long __stdcall GetRenderState(int, unsigned long *);
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual long __stdcall GetTexture(unsigned long, Unknown_41b5c0 **);
    virtual long __stdcall SetTexture(unsigned long, Unknown_41b5c0 *);
};
extern Device_41b5c0 *g_89bd60;
extern unsigned long g_8a92c8;
extern unsigned long g_8fa320;
extern unsigned long g_8d1300;
extern unsigned long g_8de308;
extern unsigned long g_8a92ec;
extern unsigned long g_8fa328;
extern unsigned long g_8bc2f0;
extern unsigned long g_8a92e4;
extern unsigned long g_8d12f8;
extern unsigned long g_8de318;
extern unsigned long g_8de314;
extern unsigned long g_8a92c4;
extern unsigned long g_8a92cc;
extern unsigned long g_8d12fc;
extern unsigned long g_8de310;
extern unsigned long g_8a92e0;
extern unsigned long g_8de30c;
extern unsigned long g_8fa324;
extern unsigned long g_8a92e8;
extern Unknown_41b5c0 *g_8a92d0[4];
extern int g_89ede0;
extern int g_89ede8;

static inline void RestoreRS_41b7a0(int state, unsigned long value)
{
    unsigned long old;
    g_89bd60->GetRenderState(state, &old);
    if (value != old)
        g_89bd60->SetRenderState(state, value);
}

void FUN_41b5c0()
{
    g_89bd60->GetRenderState(0x16, &g_8a92c8);
    g_89bd60->GetRenderState(0x18, &g_8fa320);
    g_89bd60->GetRenderState(0x1b, &g_8d1300);
    g_89bd60->GetRenderState(0xf, &g_8de308);
    g_89bd60->GetRenderState(0xab, &g_8a92ec);
    g_89bd60->GetRenderState(0x13, &g_8fa328);
    g_89bd60->GetRenderState(0x14, &g_8bc2f0);
    g_89bd60->GetRenderState(0x7, &g_8a92e4);
    g_89bd60->GetRenderState(0xe, &g_8d12f8);
    g_89bd60->GetRenderState(0x89, &g_8de318);
    g_89bd60->GetRenderState(0x1c, &g_8de314);
    g_89bd60->GetRenderState(0xa8, &g_8a92c4);
    g_89bd60->GetRenderState(0x1d, &g_8a92cc);
    g_89bd60->GetRenderState(0x9c, &g_8d12fc);
    g_89bd60->GetRenderState(0x9d, &g_8de310);
    g_89bd60->GetRenderState(0x9a, &g_8a92e0);
    g_89bd60->GetRenderState(0x9e, &g_8de30c);
    g_89bd60->GetRenderState(0x9f, &g_8fa324);
    g_89bd60->GetRenderState(0xa0, &g_8a92e8);
    for (int i = 0; i < 4; i++)
        g_89bd60->GetTexture(i, &g_8a92d0[i]);
}
KEEP_FUNCTION(FUN_41b5c0)

void FUN_41b7a0()
{
    RestoreRS_41b7a0(0x16, g_8a92c8);
    RestoreRS_41b7a0(0x18, g_8fa320);
    RestoreRS_41b7a0(0x1b, g_8d1300);
    RestoreRS_41b7a0(0xf, g_8de308);
    RestoreRS_41b7a0(0xab, g_8a92ec);
    RestoreRS_41b7a0(0x13, g_8fa328);
    RestoreRS_41b7a0(0x14, g_8bc2f0);
    RestoreRS_41b7a0(0x7, g_8a92e4);
    RestoreRS_41b7a0(0xe, g_8d12f8);
    RestoreRS_41b7a0(0x89, g_8de318);
    RestoreRS_41b7a0(0x1c, g_8de314);
    RestoreRS_41b7a0(0xa8, g_8a92c4);
    RestoreRS_41b7a0(0x1d, g_8a92cc);
    RestoreRS_41b7a0(0x9c, g_8d12fc);
    RestoreRS_41b7a0(0x9d, g_8de310);
    RestoreRS_41b7a0(0x9a, g_8a92e0);
    RestoreRS_41b7a0(0x9e, g_8de30c);
    RestoreRS_41b7a0(0x9f, g_8fa324);
    RestoreRS_41b7a0(0xa0, g_8a92e8);
    for (int i = 0; i < 4; i++)
    {
        g_89bd60->SetTexture(i, g_8a92d0[i]);
        if (g_8a92d0[i])
        {
            g_8a92d0[i]->Release();
            g_8a92d0[i] = 0;
        }
    }
    g_89ede0 = 0;
    g_89ede8 = 0;
}
KEEP_FUNCTION(FUN_41b7a0)
