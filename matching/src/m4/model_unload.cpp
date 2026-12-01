// Model unload: unbinds the device state and frees the model buffers.
#include "matching.h"

struct Device_40aaf0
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
    virtual long __stdcall SetTexture(unsigned long stage, void *texture);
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
    virtual long __stdcall SetVertexShader(void *shader);
    virtual void v93();
    virtual void v94();
    virtual void v95();
    virtual void v96();
    virtual void v97();
    virtual void v98();
    virtual void v99();
    virtual long __stdcall SetStreamSource(unsigned int stream, void *buffer, unsigned int offset, unsigned int stride);
    virtual void v101();
    virtual void v102();
    virtual void v103();
    virtual long __stdcall SetPixelShader(void *shader);
};
extern Device_40aaf0 *g_89bd60;

struct Alloc_440cd0;
void FUN_440cd0(Alloc_440cd0 **pp);
int FUN_411a50(void *handle);

struct Part_40aaf0
{
    Alloc_440cd0 *alloc;
    int f4;
    int f8;
    int fc;
    int f10;
    char pad14[0x28];
};

struct Load_448850
{
    int f0;
    int pad4;
    void *memory;
    int count;
    int f10;
    int state;
    int f18;
    Alloc_440cd0 *f1c;
    Alloc_440cd0 *parts;
    Alloc_440cd0 *f24;
    Alloc_440cd0 *f28;
    Alloc_440cd0 *f2c;
    int pad30[3];
    int f3c;
    int f40;
    char b44;
    char b45;
};

int FUN_40aaf0(Load_448850 *m)
{
    g_89bd60->SetTexture(0, 0);
    g_89bd60->SetTexture(1, 0);
    g_89bd60->SetTexture(2, 0);
    g_89bd60->SetTexture(3, 0);
    g_89bd60->SetVertexShader(0);
    g_89bd60->SetPixelShader(0);
    g_89bd60->SetStreamSource(0, 0, 0, 0);
    g_89bd60->SetStreamSource(1, 0, 0, 0);
    if (m->parts)
    {
        int n = m->count;
        Part_40aaf0 *parts = *(Part_40aaf0 **)m->parts;
        for (int i = 0; i < n; i++)
        {
            if (parts[i].alloc)
            {
                parts[i].f8 = 0;
                parts[i].f4 = 0;
                parts[i].fc = 0;
                parts[i].f10 = 0;
                FUN_440cd0(&parts[i].alloc);
            }
        }
        FUN_440cd0(&m->parts);
    }
    if (m->f1c)
    {
        FUN_440cd0(&m->f1c);
        m->f0 = 0;
    }
    if (m->f28)
    {
        FUN_440cd0(&m->f28);
        m->f28 = 0;
    }
    if (m->f2c)
    {
        FUN_440cd0(&m->f2c);
        m->f2c = 0;
    }
    if (m->f24)
        FUN_440cd0(&m->f24);
    if (m->memory)
        FUN_411a50(m->memory);
    m->memory = 0;
    m->f10 = 0;
    m->count = 0;
    m->f18 = 0;
    m->f3c = 0;
    m->f40 = 0;
    m->b44 = 0;
    m->b45 = 0;
    m->state = 7;
    return 0;
}
KEEP_FUNCTION(FUN_40aaf0)
