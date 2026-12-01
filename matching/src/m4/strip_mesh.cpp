// flags: /O2 /Ob1 /GL /Gy
// Draws the textured strip mesh with its own material and states.
#include "matching.h"
#include <string.h>

struct Device_401b80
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
    virtual long __stdcall SetMaterial(const void *);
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
    virtual long __stdcall GetSamplerState(unsigned long, int, unsigned long *);
    virtual long __stdcall SetSamplerState(unsigned long, int, unsigned long);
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
    virtual long __stdcall DrawIndexedPrimitiveUP(int, unsigned int, unsigned int, unsigned int, const void *, int, const void *, unsigned int);
    virtual void v85();
    virtual void v86();
    virtual void v87();
    virtual void v88();
    virtual long __stdcall SetFVF(unsigned long);
    virtual void v90();
    virtual void v91();
    virtual long __stdcall SetVertexShader(void *);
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
    virtual void v106();
    virtual long __stdcall SetPixelShader(void *);
};
extern Device_401b80 *g_89bd60;
extern int g_78024c;
extern unsigned int g_737728;

struct Color_401b80
{
    float r;
    float g;
    float b;
    float a;
};

struct Material_401b80
{
    Color_401b80 Diffuse;
    Color_401b80 Ambient;
    Color_401b80 Specular;
    Color_401b80 Emissive;
    float Power;
};

struct TexList_401b80
{
    void **textures;
};

struct TexHeader_401b80
{
    int pad0[2];
    unsigned int count;
};

struct TexGroup_401b80
{
    TexHeader_401b80 *header;
    char pad4[0x20];
    TexList_401b80 *list;
};

TexGroup_401b80 *FUN_448810(int index);
void FUN_41b5c0();
void FUN_41b7a0();

static inline void SetRS_401b80(int state, unsigned long value)
{
    unsigned long old;
    g_89bd60->GetRenderState(state, &old);
    if (old != value)
        g_89bd60->SetRenderState(state, value);
}

static inline void SetTSS_401b80(unsigned long stage, int type, unsigned long value)
{
    unsigned long old;
    g_89bd60->GetTextureStageState(stage, type, &old);
    if (old != value)
        g_89bd60->SetTextureStageState(stage, type, value);
}

static inline void SetSS_401b80(unsigned long stage, int type, unsigned long value)
{
    unsigned long old;
    g_89bd60->GetSamplerState(stage, type, &old);
    if (old != value)
        g_89bd60->SetSamplerState(stage, type, value);
}

void FUN_401b80(void *vertices, void *indices, int width, int height)
{
    unsigned int id = (g_78024c == 1 || g_78024c == 3) ? 0xc30001 : 0x12b0001;
    unsigned int index = id & 0xffff;
    TexGroup_401b80 *group = FUN_448810(id >> 16);
    void *texture;
    if (index >= group->header->count)
        texture = 0;
    else
        texture = group->list->textures[index];
    g_89bd60->SetTexture(0, texture);
    unsigned int c = g_737728;
    Color_401b80 black;
    black.r = 0;
    black.g = 0;
    black.b = 0;
    black.a = 0;
    Color_401b80 color;
    color.r = ((c >> 16) & 0xff) * (1.0f / 255.0f);
    color.g = ((c >> 8) & 0xff) * (1.0f / 255.0f);
    color.b = (c & 0xff) * (1.0f / 255.0f);
    color.a = (c >> 24) * (1.0f / 255.0f);
    Material_401b80 mat;
    memset(&mat, 0, sizeof(mat));
    mat.Diffuse = color;
    mat.Ambient = color;
    mat.Specular = black;
    mat.Emissive = color;
    mat.Power = 1.0f;
    g_89bd60->SetMaterial(&mat);
    FUN_41b5c0();
    SetSS_401b80(0, 5, 2);
    SetSS_401b80(0, 6, 2);
    SetSS_401b80(0, 7, 0);
    SetSS_401b80(0, 1, 3);
    SetSS_401b80(0, 2, 3);
    SetTSS_401b80(0, 0x18, 0);
    SetTSS_401b80(0, 0xb, 0);
    SetRS_401b80(0x1b, 0);
    SetRS_401b80(0xab, 1);
    SetRS_401b80(0x13, 2);
    SetRS_401b80(0x14, 1);
    SetRS_401b80(7, 1);
    SetRS_401b80(0xe, 1);
    SetRS_401b80(0xf, 0);
    g_89bd60->SetPixelShader(0);
    g_89bd60->SetVertexShader(0);
    g_89bd60->SetFVF(0x1d2);
    SetRS_401b80(0x16, 1);
    SetRS_401b80(0x89, 1);
    SetRS_401b80(0x1c, 0);
    SetRS_401b80(0x1d, 1);
    unsigned int n = (width + 1) * (height - 1) * 2;
    g_89bd60->DrawIndexedPrimitiveUP(5, 0, n - 2, n - 4, indices, 0x65, vertices, 0x28);
    FUN_41b7a0();
}
KEEP_FUNCTION(FUN_401b80)
