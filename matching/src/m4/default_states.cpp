// flags: /O2 /Ob1 /GL /Gy
// Default render and texture stage states after device creation.
#include "matching.h"

struct Device_4083f0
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
    virtual long __stdcall SetTexture(unsigned long, void *);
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
    virtual void v83();
    virtual void v84();
    virtual void v85();
    virtual void v86();
    virtual void v87();
    virtual void v88();
    virtual void v89();
    virtual void v90();
    virtual void v91();
    virtual void v92();
    virtual void v93();
    virtual long __stdcall SetVertexShaderConstantF(unsigned int, const float *, unsigned int);
};
extern Device_4083f0 *g_89bd60;
extern void *g_89a548;

struct Matrix_4083f0
{
    float m[16];
};
extern Matrix_4083f0 g_95bfd8;
extern Matrix_4083f0 g_95c018;
extern Matrix_4083f0 g_95bf98;

void FUN_40ac60();
int FUN_420b80(unsigned int size, void **out);
void FUN_408880();

static inline void SetTSS_4083f0(unsigned long stage, int type, unsigned long value)
{
    unsigned long old;
    g_89bd60->GetTextureStageState(stage, type, &old);
    if (value != old)
        g_89bd60->SetTextureStageState(stage, type, value);
}

static inline void Identity_4083f0(Matrix_4083f0 *out)
{
    out->m[1] = out->m[2] = out->m[3] = out->m[4] = out->m[6] = out->m[7] = out->m[8] = out->m[9] = out->m[11] = out->m[12] =
        out->m[13] = out->m[14] = 0.0f;
    out->m[0] = out->m[5] = out->m[10] = out->m[15] = 1.0f;
}

void FUN_4083f0()
{
    g_89bd60->SetRenderState(0x92, 0);
    g_89bd60->SetRenderState(0x91, 1);
    g_89bd60->SetRenderState(0x93, 1);
    g_89bd60->SetRenderState(0x94, 0);
    for (int i = 0; i < 4; i++)
    {
        SetTSS_4083f0(i, 0x1c, 1);
        SetTSS_4083f0(i, 1, 4);
        SetTSS_4083f0(i, 2, 2);
        SetTSS_4083f0(i, 3, 1);
        SetTSS_4083f0(i, 4, 4);
        SetTSS_4083f0(i, 5, 2);
        SetTSS_4083f0(i, 6, 1);
        g_89bd60->SetTexture(i, 0);
    }
    float scale = 1.0f;
    SetTSS_4083f0(0, 0x16, *(unsigned long *)&scale);
    SetTSS_4083f0(1, 0x16, *(unsigned long *)&scale);
    SetTSS_4083f0(2, 0x16, *(unsigned long *)&scale);
    SetTSS_4083f0(3, 0x16, *(unsigned long *)&scale);
    FUN_40ac60();
    FUN_420b80(0x40, &g_89a548);
    FUN_408880();
    Identity_4083f0(&g_95bfd8);
    Identity_4083f0(&g_95c018);
    Identity_4083f0(&g_95bf98);
}

extern int g_89ede8;
extern int g_89edbc;
extern int g_89edc0;
extern int g_89edc4;
extern int g_89edd4;
extern int g_89edd8;
extern int g_89eddc;
extern int g_89ede0;
extern int g_89edb8;
extern int g_89edc8;
extern int g_89edcc;
extern int g_89edd0;
extern const float g_625668[];
extern const float g_625658[];
extern const float g_6222cc[];
extern Matrix_4083f0 g_95d860[13];

struct Slot_40f6b0
{
    int v[4];
};
extern Slot_40f6b0 g_95ded4[3];
extern int g_95dc5c[8];

// NONMATCHING: EXE loads the device vtable before the last zero stores ahead of each constant upload
void FUN_40f6b0()
{
    g_89ede8 = 0;
    g_89edbc = 0;
    g_89edc0 = 0;
    g_89edc4 = 0;
    g_89edd4 = 0;
    g_89edd8 = 0;
    g_89eddc = 0;
    g_89ede0 = 0;
    g_89edb8 = 0;
    g_89bd60->SetVertexShaderConstantF(0, g_625668, 1);
    g_89bd60->SetVertexShaderConstantF(1, g_625658, 1);
    Identity_4083f0(&g_95d860[0]);
    Identity_4083f0(&g_95d860[1]);
    Identity_4083f0(&g_95d860[2]);
    Identity_4083f0(&g_95d860[3]);
    Identity_4083f0(&g_95d860[4]);
    Identity_4083f0(&g_95d860[5]);
    Identity_4083f0(&g_95d860[6]);
    Identity_4083f0(&g_95d860[7]);
    Identity_4083f0(&g_95d860[8]);
    Identity_4083f0(&g_95d860[9]);
    Identity_4083f0(&g_95d860[10]);
    Identity_4083f0(&g_95d860[11]);
    Identity_4083f0(&g_95d860[12]);
    g_95ded4[0].v[0] = 0;
    g_95ded4[1].v[0] = 0;
    g_95ded4[2].v[0] = 0;
    g_95ded4[0].v[1] = 0;
    g_95ded4[1].v[1] = 0;
    g_95ded4[2].v[1] = 0;
    g_95ded4[0].v[2] = 0;
    g_95ded4[1].v[2] = 0;
    g_95ded4[2].v[2] = 0;
    g_95ded4[0].v[3] = 0;
    g_95ded4[1].v[3] = 0;
    g_95ded4[2].v[3] = 0;
    g_95dc5c[0] = 0;
    g_95dc5c[1] = 0;
    g_95dc5c[2] = 0;
    g_95dc5c[3] = 0;
    g_95dc5c[4] = 0;
    g_95dc5c[5] = 0;
    g_95dc5c[6] = 0;
    g_95dc5c[7] = 0;

    g_89edc8 = 0;
    g_89edcc = 0;
    g_89edd0 = 0;
    g_89bd60->SetVertexShaderConstantF(0x10, g_6222cc, 1);
}
