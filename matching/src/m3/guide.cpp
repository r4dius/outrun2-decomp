// Mission guide strips drawn along the road (FUN_505e90, FUN_5064e0).
#include "matching.h"

struct Vec3_m3gd
{
    float x, y, z;
};

struct Key_m3gd
{
    int k0;
    int k1;
    short seg;
    char pada[2];
    int k3;
};

struct Spot_m3gd
{
    short start;
    short end;
    char pad4[8];
    int kind;
    float lo0;
    float lo1;
    float hi0;
    float hi1;
};

struct Lane_m3gd
{
    float f0;
    float centre;
};

struct Strip_m3gd
{
    Vec3_m3gd a;
    Vec3_m3gd b;
};

struct Dev_m3gd;

struct DevVt_m3gd
{
    char pad0[0xe4];
    long(__stdcall *SetRenderState)(Dev_m3gd *d, unsigned int state, unsigned int value);
    long(__stdcall *GetRenderState)(Dev_m3gd *d, unsigned int state, unsigned int *value);
    char padec[0x104 - 0xec];
    long(__stdcall *SetTexture)(Dev_m3gd *d, unsigned int stage, void *tex);
    char pad108[0x10c - 0x108];
    long(__stdcall *SetTextureStageState)(Dev_m3gd *d, unsigned int stage, unsigned int type, unsigned int value);
    char pad110[0x14c - 0x110];
    long(__stdcall *DrawPrimitiveUP)(Dev_m3gd *d, unsigned int type, unsigned int count, const void *data, unsigned int stride);
    char pad150[0x164 - 0x150];
    long(__stdcall *SetFVF)(Dev_m3gd *d, unsigned int fvf);
    char pad168[0x170 - 0x168];
    long(__stdcall *SetVertexShader)(Dev_m3gd *d, void *vs);
};

struct Dev_m3gd
{
    DevVt_m3gd *vt;
};

struct Track_m3gd
{
    char pad0[0x184];
    float dt;
    char pad188[0x1a4 - 0x188];
    Strip_m3gd strip[601];
    char pad[0x3a08 - 0x1a4 - 601 * 0x18];
    int rebuild;
    float fade;
    float fadeSpeed;

    void FUN_505e90(Spot_m3gd *s, Lane_m3gd *lanes);
    void FUN_5064e0(Spot_m3gd *s, struct Run_m3gd *runs, int count);
};

extern Dev_m3gd *g_89bd60;
extern unsigned int g_5e5818[];
extern const float g_62806c;

void FUN_409f30();
void FUN_409e00(int);
void FUN_40a010();
void FUN_410670();
void FUN_43d920(int *, int *, Key_m3gd *, int);
void FUN_43d1d0(int, int, Vec3_m3gd *, Vec3_m3gd *, Vec3_m3gd *, Vec3_m3gd *);
void FUN_43d2d0(int, int, Vec3_m3gd *, Vec3_m3gd *, Vec3_m3gd *, Vec3_m3gd *);
void FUN_40f180(Vec3_m3gd *out, const Vec3_m3gd *a, float ta, const Vec3_m3gd *b, float tb);
int FUN_43ed20(int, int, Vec3_m3gd *, int, int, int);
void FUN_40f050(Vec3_m3gd *out, const Vec3_m3gd *v, float s);
void FUN_40ef10(Vec3_m3gd *a, const Vec3_m3gd *b);
void FUN_40efa0(Vec3_m3gd *out, const Vec3_m3gd *a, const Vec3_m3gd *b);
void FUN_40ef40(Vec3_m3gd *out, const Vec3_m3gd *a, const Vec3_m3gd *b);

// NONMATCHING: written, not compared in detail yet
void Track_m3gd::FUN_505e90(Spot_m3gd *s, Lane_m3gd *lanes)
{
    if (!s->kind || s->kind == 9)
        return;
    if (fadeSpeed > 0.0f || 0.0f > fadeSpeed)
    {
        float f = dt * fadeSpeed + fade;
        fade = f;
        if (f > g_62806c)
        {
            fade = g_62806c;
            fadeSpeed = 0.0f;
        }
        else if (0.0f > f)
        {
            fade = 0.0f;
            fadeSpeed = 0.0f;
        }
    }
    unsigned int col = g_5e5818[s->kind];
    unsigned int alpha = (unsigned int)((float)(col >> 24) * fade);
    col = (alpha << 24) | (col & 0xffffff);

    g_89bd60->vt->SetTextureStageState(g_89bd60, 0, 5, 3);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 0, 2, 3);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 0, 1, 2);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 0, 4, 2);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 1, 1, 1);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 1, 4, 1);
    unsigned int rs1b, rs13, rs14, rs18, rs0e, rs3c;
    g_89bd60->vt->GetRenderState(g_89bd60, 0x1b, &rs1b);
    g_89bd60->vt->GetRenderState(g_89bd60, 0x13, &rs13);
    g_89bd60->vt->GetRenderState(g_89bd60, 0x14, &rs14);
    g_89bd60->vt->GetRenderState(g_89bd60, 0x18, &rs18);
    g_89bd60->vt->GetRenderState(g_89bd60, 0xe, &rs0e);
    g_89bd60->vt->GetRenderState(g_89bd60, 0x3c, &rs3c);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x1b, 1);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x13, 5);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x14, 6);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x18, 0);
    g_89bd60->vt->SetRenderState(g_89bd60, 0xe, 0);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x3c, col);
    g_89bd60->vt->SetFVF(g_89bd60, 2);
    g_89bd60->vt->SetVertexShader(g_89bd60, 0);
    g_89bd60->vt->SetTexture(g_89bd60, 0, 0);
    FUN_409f30();
    FUN_409e00(6);
    if (rebuild == 1)
    {
        unsigned int n = s->end - s->start;
        if (n > 600)
            n = 600;
        float lo = s->lo0;
        float hi = s->hi0;
        float dlo = (s->lo1 - s->lo0) / (float)(s->end - s->start);
        float dhi = (s->hi1 - s->hi0) / (float)(s->end - s->start);
        Key_m3gd key;
        key.k0 = 0;
        key.k1 = 0;
        Lane_m3gd *ln = lanes;
        Strip_m3gd *v = strip;
        for (unsigned int i = 0; i <= n; i++, ln++, v++)
        {
            int a, b;
            Vec3_m3gd t, p, q, na, nb, ta, tb;
            key.seg = s->start + (short)i;
            FUN_43d920(&a, &b, &key, -1);
            FUN_43d1d0(a, 0, &t, &t, &t, &p);
            FUN_43d1d0(b, 0, &t, &t, &q, &t);
            FUN_43d2d0(a, 0, &t, &t, &t, &na);
            FUN_43d2d0(b, 0, &t, &t, &nb, &t);
            if (s->kind == 7 && lanes)
            {
                lo = ln->centre - 0.05f;
                hi = ln->centre + 0.05f;
            }
            FUN_40f180(&v->b, &q, hi, &p, g_62806c - hi);
            FUN_40f180(&v->a, &q, lo, &p, g_62806c - lo);
            ta = v->a;
            tb = v->b;
            if (!FUN_43ed20(0, 0x400, &ta, 0, 0, 0))
                v->a = ta;
            if (!FUN_43ed20(0, 0x400, &tb, 0, 0, 0))
                v->b = tb;
            FUN_40f050(&na, &na, 0.07f);
            FUN_40f050(&nb, &nb, 0.07f);
            FUN_40ef10(&v->a, &nb);
            FUN_40ef10(&v->b, &na);
            if (!(s->kind == 7 && lanes))
            {
                lo += dlo;
                hi += dhi;
            }
        }
        fade = 0.0f;
        rebuild = 0;
        fadeSpeed = 0.5f;
    }
    g_89bd60->vt->DrawPrimitiveUP(g_89bd60, 5, (s->end - s->start) * 2, strip, 0xc);
    FUN_40a010();
    FUN_410670();
    g_89bd60->vt->SetRenderState(g_89bd60, 0x1b, rs1b);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x13, rs13);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x14, rs14);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x18, rs18);
    g_89bd60->vt->SetRenderState(g_89bd60, 0xe, rs0e);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x3c, rs3c);
}
KEEP_METHOD(void, Track_m3gd, FUN_505e90, (Spot_m3gd *, Lane_m3gd *))

struct Run_m3gd
{
    int start;
    int end;
    float left;
    float right;
    char pad10[8];
};

struct Vtx_m3gd
{
    Vec3_m3gd p;
};

extern int g_854d1c;
extern int g_854d18;

static __forceinline void Edge_m3gd(Vtx_m3gd *va, Vtx_m3gd *vb, Vec3_m3gd *na, Vec3_m3gd *nb)
{
    Vec3_m3gd ta = va->p;
    Vec3_m3gd tb = vb->p;
    if (!FUN_43ed20(0, 0x400, &ta, 0, 0, 0))
        va->p = ta;
    if (!FUN_43ed20(0, 0x400, &tb, 0, 0, 0))
        vb->p = tb;
    FUN_40f050(na, na, 0.07f);
    FUN_40f050(nb, nb, 0.07f);
    FUN_40ef10(&va->p, nb);
    FUN_40ef10(&vb->p, na);
}

// NONMATCHING: written, not compared in detail yet
void Track_m3gd::FUN_5064e0(Spot_m3gd *s, Run_m3gd *runs, int count)
{
    if (s->kind != 9)
        return;
    if (!runs)
        return;
    if (fadeSpeed > 0.0f || 0.0f > fadeSpeed)
    {
        float f = dt * fadeSpeed + fade;
        fade = f;
        if (f > g_62806c)
        {
            fade = g_62806c;
            fadeSpeed = 0.0f;
        }
        else if (0.0f > f)
        {
            fade = 0.0f;
            fadeSpeed = 0.0f;
        }
    }
    unsigned int col = g_5e5818[s->kind];
    unsigned int alpha = (unsigned int)((float)(col >> 24) * fade);
    col = (alpha << 24) | (col & 0xffffff);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 0, 5, 0);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 0, 5, 3);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 0, 2, 3);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 0, 1, 2);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 0, 4, 2);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 1, 1, 1);
    g_89bd60->vt->SetTextureStageState(g_89bd60, 1, 4, 1);
    unsigned int rs1b, rs13, rs14, rs18, rs0e, rs3c;
    g_89bd60->vt->GetRenderState(g_89bd60, 0x1b, &rs1b);
    g_89bd60->vt->GetRenderState(g_89bd60, 0x13, &rs13);
    g_89bd60->vt->GetRenderState(g_89bd60, 0x14, &rs14);
    g_89bd60->vt->GetRenderState(g_89bd60, 0x18, &rs18);
    g_89bd60->vt->GetRenderState(g_89bd60, 0xe, &rs0e);
    g_89bd60->vt->GetRenderState(g_89bd60, 0x3c, &rs3c);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x1b, 1);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x13, 5);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x14, 6);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x18, 0);
    g_89bd60->vt->SetRenderState(g_89bd60, 0xe, 0);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x3c, col);
    g_89bd60->vt->SetFVF(g_89bd60, 2);
    g_89bd60->vt->SetVertexShader(g_89bd60, 0);
    g_89bd60->vt->SetTexture(g_89bd60, 0, 0);
    FUN_409f30();
    FUN_409e00(6);
    if (rebuild == 1)
    {
        Vtx_m3gd *vtx = (Vtx_m3gd *)strip;
        Key_m3gd key;
        Vec3_m3gd last;
        g_854d1c = 0;
        g_854d18 = 0;
        key.k0 = 0;
        key.k1 = 0;
        for (int r = 0; r < count; r++, runs++)
        {
            int base = s->start + runs->start;
            int len = runs->end - runs->start;
            for (int j = 0; j <= len; j++)
            {
                int a, b;
                Vec3_m3gd l0, c0, r0, d0, l1, c1, r1, d1, t, na, nb, w;
                key.seg = (short)(base + j);
                FUN_43d920(&a, &b, &key, -1);
                int i0 = g_854d1c;
                int i1 = i0 + 1;
                g_854d1c = i0 + 2;
                FUN_43d1d0(a, 0, &l0, &c0, &r0, &d0);
                FUN_43d1d0(b, 0, &l1, &c1, &r1, &d1);
                FUN_43d2d0(a, 0, &t, &t, &t, &na);
                FUN_43d2d0(b, 0, &nb, &t, &t, &t);
                if (j == 0)
                {
                    if (g_854d18 > 0)
                    {
                        vtx[i0].p = last;
                        vtx[i1].p = last;
                        g_854d18++;
                        i0 = g_854d1c;
                        i1 = i0 + 1;
                        g_854d1c = i0 + 2;
                    }
                    FUN_40efa0(&w, &r0, &l0);
                    FUN_40f050(&w, &w, runs->left);
                    FUN_40ef40(&vtx[i0].p, &l0, &w);
                    FUN_40efa0(&w, &r1, &l1);
                    FUN_40f050(&w, &w, runs->left);
                    FUN_40ef40(&vtx[i1].p, &l1, &w);
                    Edge_m3gd(&vtx[i0], &vtx[i1], &na, &nb);
                    if (g_854d18 > 0)
                    {
                        g_854d1c += 2;
                        vtx[i0 + 2].p = vtx[i0].p;
                        vtx[i0 + 3].p = vtx[i0].p;
                        g_854d18 += 2;
                    }
                }
                else if (j == len)
                {
                    vtx[i0].p = l0;
                    vtx[i1].p = l1;
                    Edge_m3gd(&vtx[i0], &vtx[i1], &na, &nb);
                    g_854d18++;
                    i1 = g_854d1c + 1;
                    i0 = g_854d1c;
                    g_854d1c += 2;
                    FUN_43d1d0(a, 0, &l0, &c0, &r0, &d0);
                    FUN_43d1d0(b, 0, &l1, &c1, &r1, &d1);
                    FUN_43d2d0(a, 0, &t, &t, &t, &na);
                    FUN_43d2d0(b, 0, &nb, &t, &t, &t);
                    FUN_40efa0(&w, &r0, &l0);
                    FUN_40f050(&w, &w, runs->right);
                    FUN_40ef40(&vtx[i0].p, &l0, &w);
                    FUN_40efa0(&w, &r1, &l1);
                    FUN_40f050(&w, &w, runs->right);
                    FUN_40ef40(&vtx[i1].p, &l1, &w);
                    Edge_m3gd(&vtx[i0], &vtx[i1], &na, &nb);
                    last = vtx[i0].p;
                    g_854d18++;
                }
                else
                {
                    vtx[i0].p = l0;
                    vtx[i1].p = l1;
                    Edge_m3gd(&vtx[i0], &vtx[i1], &na, &nb);
                    g_854d18++;
                }
            }
        }
        fade = 0.0f;
        rebuild = 0;
        fadeSpeed = 0.5f;
    }
    g_89bd60->vt->DrawPrimitiveUP(g_89bd60, 5, g_854d18 * 2, strip, 0xc);
    FUN_40a010();
    FUN_410670();
    g_89bd60->vt->SetRenderState(g_89bd60, 0x1b, rs1b);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x13, rs13);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x14, rs14);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x18, rs18);
    g_89bd60->vt->SetRenderState(g_89bd60, 0xe, rs0e);
    g_89bd60->vt->SetRenderState(g_89bd60, 0x3c, rs3c);
}
KEEP_METHOD(void, Track_m3gd, FUN_5064e0, (Spot_m3gd *, Run_m3gd *, int))
