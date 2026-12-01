// Full-screen quad overlay with temporary render states.
#include "matching.h"

struct Device_4220f0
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
    virtual void v64();
    virtual void v65();
    virtual long __stdcall GetTextureStageState(unsigned long, int, unsigned long *);
    virtual long __stdcall SetTextureStageState(unsigned long, int, unsigned long);
    virtual void v68();
    virtual void v69();
    virtual void v70();
    virtual void v71();
    virtual void v72();
    virtual void v73();
    virtual void v74();
    virtual void v75();
    virtual void v76();
    virtual void v77();
    virtual void v78();
    virtual void v79();
    virtual void v80();
    virtual void v81();
    virtual void v82();
    virtual long __stdcall DrawPrimitiveUP(int, unsigned int, const void *, unsigned int);
    virtual void v84();
    virtual void v85();
    virtual void v86();
    virtual void v87();
    virtual void v88();
    virtual long __stdcall SetFVF(unsigned long);
};
extern Device_4220f0 *g_89bd60;
extern int g_89ede0;
extern int g_89ede8;

static inline void SetRS_4220f0(int state, unsigned long value)
{
    unsigned long old;
    g_89bd60->GetRenderState(state, &old);
    if (old != value)
        g_89bd60->SetRenderState(state, value);
}

static inline void SetTSS_4220f0(unsigned long stage, int type, unsigned long value)
{
    unsigned long old;
    g_89bd60->GetTextureStageState(stage, type, &old);
    if (old != value)
        g_89bd60->SetTextureStageState(stage, type, value);
}

int FUN_4220f0(char *quad)
{
    if (quad)
    {
        SetRS_4220f0(7, 0);
        SetRS_4220f0(0x34, 1);
        SetRS_4220f0(0x1b, 1);
        SetRS_4220f0(0x18, 0);
        SetRS_4220f0(0x13, 5);
        SetRS_4220f0(0x14, 6);
        SetRS_4220f0(0x16, 3);
        SetTSS_4220f0(0, 2, 2);
        SetTSS_4220f0(0, 3, 0);
        SetTSS_4220f0(0, 1, 4);
        SetTSS_4220f0(0, 5, 2);
        SetTSS_4220f0(0, 6, 0);
        SetTSS_4220f0(0, 4, 4);
        SetRS_4220f0(0x39, 0);
        SetRS_4220f0(0x38, 2);
        SetRS_4220f0(0x37, 1);
        g_89bd60->SetFVF(0x44);
        g_89bd60->DrawPrimitiveUP(5, 4, quad + 0x20, 0x14);
        SetRS_4220f0(7, 1);
        SetRS_4220f0(0x34, 0);
        SetRS_4220f0(0x38, 8);
        SetRS_4220f0(0x37, 1);
        SetRS_4220f0(0x1b, 0);
        SetRS_4220f0(0x16, 2);
        g_89ede0 = 0;
        g_89ede8 = 0;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4220f0)
