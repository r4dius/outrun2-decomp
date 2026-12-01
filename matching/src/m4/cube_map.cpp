// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Environment cube map: render targets, shader constants and face view matrices.

struct Device_413b30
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
    virtual long __stdcall CreateCubeTexture(unsigned int, unsigned int, unsigned long, int, int, void **, void *);
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual long __stdcall CreateDepthStencilSurface(unsigned int, unsigned int, int, int, unsigned long, int, void **, void *);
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
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void v66();
    virtual void v67();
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

struct Matrix_413b30
{
    float m[16];
};

struct Vec4_413b30
{
    float v[4];
};

struct Vec3_413b30
{
    float v[3];
};

extern Device_413b30 *g_89bd60;
extern Matrix_413b30 *g_89b564;
extern int g_8a89f0;
extern void *g_8a89f4;
extern int g_8a89f8;
extern int g_8a89fc;
extern void *g_8a8a00;
extern int g_8a8bd0;
extern int g_8a8bf8;
extern int g_8a8bf4;
extern Vec4_413b30 g_8a8a04[4];
extern const Vec4_413b30 g_6222f0[4];
extern Vec3_413b30 g_8a8bd4[2];
extern const Vec3_413b30 g_622330[2];
extern float g_8a8bec;
extern float g_8a8bf0;
extern float g_8a8a44;
extern float g_8a8a48;
extern float g_8a8a4c;
extern Matrix_413b30 g_8a8a50[6];

Matrix_413b30 *__stdcall FUN_4393dc(Matrix_413b30 *out, float angle);
Matrix_413b30 *__stdcall FUN_4393be(Matrix_413b30 *out, float angle);
Matrix_413b30 *__stdcall FUN_439394(Matrix_413b30 *out, const Matrix_413b30 *a, const Matrix_413b30 *b);

static inline void Identity_413b30(Matrix_413b30 *out)
{
    out->m[1] = out->m[2] = out->m[3] = out->m[4] = out->m[6] = out->m[7] = out->m[8] = out->m[9] = out->m[11] = out->m[12] =
        out->m[13] = out->m[14] = 0.0f;
    out->m[0] = out->m[5] = out->m[10] = out->m[15] = 1.0f;
}

// NONMATCHING: EXE keeps the matrix stack pointer across the fifth face copy and loads the flags last
void FUN_413b30()
{
    __declspec(align(16)) Matrix_413b30 rot;
    g_8a89f0 = 0;
    g_8a89f4 = 0;
    g_8a89f8 = 0;
    g_8a89fc = 0;
    g_8a8a00 = 0;
    g_8a8bd0 = 1;
    g_8a8bf8 = 0;
    g_8a8bf4 = 0;
    g_89bd60->CreateCubeTexture(0x80, 1, 1, 0x15, 0, &g_8a89f4, 0);
    g_89bd60->CreateDepthStencilSurface(0x80, 0x80, 0x4b, 0, 0, 0, &g_8a8a00, 0);
    g_8a8a04[0] = g_6222f0[0];
    g_8a8a04[1] = g_6222f0[1];
    g_8a8a04[2] = g_6222f0[2];
    g_8a8a04[3] = g_6222f0[3];
    g_89bd60->SetVertexShaderConstantF(9, g_8a8a04[0].v, 1);
    g_8a8bd4[0] = g_622330[0];
    g_8a8bd4[1] = g_622330[1];
    g_8a8bec = 400.0f;
    g_8a8bf0 = 90.0f;
    g_8a8a44 = 0;
    g_8a8a48 = 2.0f;
    g_8a8a4c = 1.5f;
    Identity_413b30(g_89b564);
    FUN_4393dc(&rot, 1.5707964f);
    FUN_439394(g_89b564, &rot, g_89b564);
    g_8a8a50[0] = *g_89b564;
    Identity_413b30(g_89b564);
    FUN_4393dc(&rot, -1.5707964f);
    FUN_439394(g_89b564, &rot, g_89b564);
    g_8a8a50[1] = *g_89b564;
    Identity_413b30(g_89b564);
    FUN_4393be(&rot, -1.5707964f);
    FUN_439394(g_89b564, &rot, g_89b564);
    g_8a8a50[2] = *g_89b564;
    Identity_413b30(g_89b564);
    FUN_4393be(&rot, 1.5707964f);
    FUN_439394(g_89b564, &rot, g_89b564);
    g_8a8a50[3] = *g_89b564;
    Identity_413b30(g_89b564);
    g_8a8a50[4] = *g_89b564;
    Identity_413b30(g_89b564);
    FUN_4393dc(&rot, 3.1415927f);
    FUN_439394(g_89b564, &rot, g_89b564);
    g_8a8a50[5] = *g_89b564;
    g_8a89f0 |= 1;
}
