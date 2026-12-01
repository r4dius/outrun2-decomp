// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Post-effect pixel shaders and their texture coordinate scales (x87 code).

struct Device_414ce0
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
    virtual void v94();
    virtual void v95();
    virtual void v96();
    virtual void v97();
    virtual void v98();
    virtual void v99();
    virtual void v100();
    virtual void v101();
    virtual void v102();
    virtual void v103();
    virtual void v104();
    virtual void v105();
    virtual long __stdcall CreatePixelShader(const unsigned int *tokens, void **shader);
};
extern Device_414ce0 *g_89bd60;
extern char g_95af09;
extern const unsigned int g_622348[];
extern const unsigned int g_622428[];
extern const unsigned int g_6224b4[];
extern const unsigned int g_6224d0[];
extern void *g_8a8c70;
extern void *g_8a8c64;
extern void *g_8a8c0c;
extern void *g_8a8c60;
extern int g_8a8c5c;
extern float g_740c94;
extern float g_740c98;

struct Quad_414ce0
{
    float u;
    float v;
    char pad8[0x2c];
};
extern Quad_414ce0 g_744990[4];

void FUN_414c00();

void FUN_414ce0()
{
    if (!g_95af09)
        return;
    FUN_414c00();
    g_89bd60->CreatePixelShader(g_622348, &g_8a8c70);
    g_89bd60->CreatePixelShader(g_622428, &g_8a8c64);
    g_89bd60->CreatePixelShader(g_6224b4, &g_8a8c0c);
    g_89bd60->CreatePixelShader(g_6224d0, &g_8a8c60);
    g_8a8c5c = 1;
    for (int i = 0; i < 4; i++)
    {
        g_744990[i].u *= g_740c94;
        g_744990[i].v *= g_740c98;
    }
}
