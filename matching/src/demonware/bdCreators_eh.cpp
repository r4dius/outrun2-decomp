// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare remote task result creators: each creator allocates its result type with bdMemory.
#include "matching.h"

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

struct T_528540 : bdMemory
{
    T_528540();
    char m_data[0x78];
};

struct T_528600 : bdMemory
{
    T_528600();
    char m_data[0x78];
};

struct T_5286c0 : bdMemory
{
    T_5286c0();
    char m_data[0x78];
};

struct T_528780 : bdMemory
{
    T_528780();
    char m_data[0x78];
};

struct N_52f190 : bdMemory
{
    N_52f190();
    char m_data[0x80];
};

struct C_528870 : bdMemory
{
    C_528870();
    char m_data[0x78];
};

struct T_528a10 : bdMemory
{
    T_528a10();
    char m_data[0x78];
};

struct C_52f400 : bdMemory
{
    C_52f400();
    char m_data[0x80];
};

struct T_528b30 : bdMemory
{
    T_528b30();
    char m_data[0x78];
};

struct T_528bf0 : bdMemory
{
    T_528bf0();
    char m_data[0x78];
};

struct T_528cb0 : bdMemory
{
    T_528cb0();
    char m_data[0x78];
};

struct T_528d70 : bdMemory
{
    T_528d70();
    char m_data[0x78];
};

struct T_528e50 : bdMemory
{
    T_528e50();
    char m_data[0xc0];
};

struct T_528f30 : bdMemory
{
    T_528f30();
    char m_data[0xc0];
};

struct T_529010 : bdMemory
{
    T_529010();
    char m_data[0xc0];
};

struct T_5290f0 : bdMemory
{
    T_5290f0();
    char m_data[0xc0];
};

struct T_5291d0 : bdMemory
{
    T_5291d0();
    char m_data[0xc0];
};

struct T_5293a0 : bdMemory
{
    T_5293a0();
    char m_data[0xc0];
};

struct N_52f6d0 : bdMemory
{
    N_52f6d0();
    char m_data[0xc8];
};

struct T_5294e0 : bdMemory
{
    T_5294e0();
    char m_data[0xc0];
};

struct T_5295c0 : bdMemory
{
    T_5295c0();
    char m_data[0xc0];
};

struct T_5296a0 : bdMemory
{
    T_5296a0();
    char m_data[0xc0];
};

struct T_529780 : bdMemory
{
    T_529780();
    char m_data[0xc0];
};

struct T_529860 : bdMemory
{
    T_529860();
    char m_data[0xc0];
};

struct T_529940 : bdMemory
{
    T_529940();
    char m_data[0xc0];
};

struct T_529a20 : bdMemory
{
    T_529a20();
    char m_data[0xc0];
};

struct bdCreator_528410
{
    void *FUN_528410();
};

void *bdCreator_528410::FUN_528410()
{
    return new T_528540;
}

struct bdCreator_528570
{
    void *FUN_528570();
};

void *bdCreator_528570::FUN_528570()
{
    return new T_528600;
}

struct bdCreator_528630
{
    void *FUN_528630();
};

void *bdCreator_528630::FUN_528630()
{
    return new T_5286c0;
}

struct bdCreator_5286f0
{
    void *FUN_5286f0();
};

void *bdCreator_5286f0::FUN_5286f0()
{
    return new T_528780;
}

struct bdCreator_5287b0
{
    void *FUN_5287b0();
};

void *bdCreator_5287b0::FUN_5287b0()
{
    return new N_52f190;
}

struct bdCreator_528810
{
    void *FUN_528810();
};

void *bdCreator_528810::FUN_528810()
{
    return new C_528870;
}

struct bdCreator_528980
{
    void *FUN_528980();
};

void *bdCreator_528980::FUN_528980()
{
    return new T_528a10;
}

struct bdCreator_528a40
{
    void *FUN_528a40();
};

void *bdCreator_528a40::FUN_528a40()
{
    return new C_52f400;
}

struct bdCreator_528aa0
{
    void *FUN_528aa0();
};

void *bdCreator_528aa0::FUN_528aa0()
{
    return new T_528b30;
}

struct bdCreator_528b60
{
    void *FUN_528b60();
};

void *bdCreator_528b60::FUN_528b60()
{
    return new T_528bf0;
}

struct bdCreator_528c20
{
    void *FUN_528c20();
};

void *bdCreator_528c20::FUN_528c20()
{
    return new T_528cb0;
}

struct bdCreator_528ce0
{
    void *FUN_528ce0();
};

void *bdCreator_528ce0::FUN_528ce0()
{
    return new T_528d70;
}

struct bdCreator_528da0
{
    void *FUN_528da0();
};

void *bdCreator_528da0::FUN_528da0()
{
    return new T_528e50;
}

struct bdCreator_528e80
{
    void *FUN_528e80();
};

void *bdCreator_528e80::FUN_528e80()
{
    return new T_528f30;
}

struct bdCreator_528f60
{
    void *FUN_528f60();
};

void *bdCreator_528f60::FUN_528f60()
{
    return new T_529010;
}

struct bdCreator_529040
{
    void *FUN_529040();
};

void *bdCreator_529040::FUN_529040()
{
    return new T_5290f0;
}

struct bdCreator_529120
{
    void *FUN_529120();
};

void *bdCreator_529120::FUN_529120()
{
    return new T_5291d0;
}

struct bdCreator_529200
{
    void *FUN_529200();
};

void *bdCreator_529200::FUN_529200()
{
    return new T_5293a0;
}

struct bdCreator_5293d0
{
    void *FUN_5293d0();
};

void *bdCreator_5293d0::FUN_5293d0()
{
    return new N_52f6d0;
}

struct bdCreator_529430
{
    void *FUN_529430();
};

void *bdCreator_529430::FUN_529430()
{
    return new T_5294e0;
}

struct bdCreator_529510
{
    void *FUN_529510();
};

void *bdCreator_529510::FUN_529510()
{
    return new T_5295c0;
}

struct bdCreator_5295f0
{
    void *FUN_5295f0();
};

void *bdCreator_5295f0::FUN_5295f0()
{
    return new T_5296a0;
}

struct bdCreator_5296d0
{
    void *FUN_5296d0();
};

void *bdCreator_5296d0::FUN_5296d0()
{
    return new T_529780;
}

struct bdCreator_5297b0
{
    void *FUN_5297b0();
};

void *bdCreator_5297b0::FUN_5297b0()
{
    return new T_529860;
}

struct bdCreator_529890
{
    void *FUN_529890();
};

void *bdCreator_529890::FUN_529890()
{
    return new T_529940;
}

struct bdCreator_529970
{
    void *FUN_529970();
};

void *bdCreator_529970::FUN_529970()
{
    return new T_529a20;
}

void *(bdCreator_528410::*keep_dw_cr_528410)() = &bdCreator_528410::FUN_528410;
void *(bdCreator_528570::*keep_dw_cr_528570)() = &bdCreator_528570::FUN_528570;
void *(bdCreator_528630::*keep_dw_cr_528630)() = &bdCreator_528630::FUN_528630;
void *(bdCreator_5286f0::*keep_dw_cr_5286f0)() = &bdCreator_5286f0::FUN_5286f0;
void *(bdCreator_5287b0::*keep_dw_cr_5287b0)() = &bdCreator_5287b0::FUN_5287b0;
void *(bdCreator_528810::*keep_dw_cr_528810)() = &bdCreator_528810::FUN_528810;
void *(bdCreator_528980::*keep_dw_cr_528980)() = &bdCreator_528980::FUN_528980;
void *(bdCreator_528a40::*keep_dw_cr_528a40)() = &bdCreator_528a40::FUN_528a40;
void *(bdCreator_528aa0::*keep_dw_cr_528aa0)() = &bdCreator_528aa0::FUN_528aa0;
void *(bdCreator_528b60::*keep_dw_cr_528b60)() = &bdCreator_528b60::FUN_528b60;
void *(bdCreator_528c20::*keep_dw_cr_528c20)() = &bdCreator_528c20::FUN_528c20;
void *(bdCreator_528ce0::*keep_dw_cr_528ce0)() = &bdCreator_528ce0::FUN_528ce0;
void *(bdCreator_528da0::*keep_dw_cr_528da0)() = &bdCreator_528da0::FUN_528da0;
void *(bdCreator_528e80::*keep_dw_cr_528e80)() = &bdCreator_528e80::FUN_528e80;
void *(bdCreator_528f60::*keep_dw_cr_528f60)() = &bdCreator_528f60::FUN_528f60;
void *(bdCreator_529040::*keep_dw_cr_529040)() = &bdCreator_529040::FUN_529040;
void *(bdCreator_529120::*keep_dw_cr_529120)() = &bdCreator_529120::FUN_529120;
void *(bdCreator_529200::*keep_dw_cr_529200)() = &bdCreator_529200::FUN_529200;
void *(bdCreator_5293d0::*keep_dw_cr_5293d0)() = &bdCreator_5293d0::FUN_5293d0;
void *(bdCreator_529430::*keep_dw_cr_529430)() = &bdCreator_529430::FUN_529430;
void *(bdCreator_529510::*keep_dw_cr_529510)() = &bdCreator_529510::FUN_529510;
void *(bdCreator_5295f0::*keep_dw_cr_5295f0)() = &bdCreator_5295f0::FUN_5295f0;
void *(bdCreator_5296d0::*keep_dw_cr_5296d0)() = &bdCreator_5296d0::FUN_5296d0;
void *(bdCreator_5297b0::*keep_dw_cr_5297b0)() = &bdCreator_5297b0::FUN_5297b0;
void *(bdCreator_529890::*keep_dw_cr_529890)() = &bdCreator_529890::FUN_529890;
void *(bdCreator_529970::*keep_dw_cr_529970)() = &bdCreator_529970::FUN_529970;
