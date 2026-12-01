// flags: /O2 /Ob1 /Gy /arch:SSE
// DemonWare statistics row constructors (one class per row type), named by address. The rows
// share a base whose inline constructor sets the type and the common columns.
#include "matching.h"

struct bdStatRowBase
{
    int m_type;
    int m_4;
    int m_8;
    int m_c;
    char pad10[0x58 - 0x10];
    int m_58;
    int m_5c;
    int m_60;
    short m_64;
    short m_66;
    int m_68;
    int m_6c;

    bdStatRowBase()
    {
        m_4 = 0;
        m_58 = 0;
        m_5c = 0;
        m_c = 0;
        m_64 = -1;
        m_66 = -1;
    }
};

struct Elem_m3_521c20 : bdStatRowBase
{
    int m_70;
    int m_74;
    int m_78;
    int m_7c;

    Elem_m3_521c20();
};

Elem_m3_521c20::Elem_m3_521c20()
{
    m_type = 1;
    m_78 = 0;
    m_7c = 0;
    m_70 = 0;
    m_74 = 0;
    m_68 = 1;
    m_6c = 1;
}

struct Elem_m3_521c60 : bdStatRowBase
{
    int m_70;
    int m_74;

    Elem_m3_521c60();
};

Elem_m3_521c60::Elem_m3_521c60()
{
    m_70 = 0;
    m_74 = 0;
    m_type = 2;
    m_68 = 1;
    m_6c = 1;
}

struct Elem_521ca0 : bdStatRowBase
{
    int m_70;
    int m_74;
    int m_78;
    float m_7c;

    Elem_521ca0();
};

Elem_521ca0::Elem_521ca0()
{
    m_type = 3;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0;
    m_74 = 0;
    m_78 = 0;
    m_7c = 0.0f;
}

struct Elem_521ce0 : bdStatRowBase
{
    float m_70;
    int m_74;

    Elem_521ce0();
};

Elem_521ce0::Elem_521ce0()
{
    m_type = 4;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0.0f;
    m_74 = 0;
}

struct Elem_521d20 : bdStatRowBase
{
    float m_70;
    int m_74;
    int m_78;

    Elem_521d20();
};

Elem_521d20::Elem_521d20()
{
    m_type = 5;
    m_70 = 0.0f;
    m_74 = 0;
    m_68 = 1;
    m_6c = 1;
    m_78 = 0;
}

struct Elem_521d60 : bdStatRowBase
{
    int m_70;
    int m_74;
    int m_78;

    Elem_521d60();
};

Elem_521d60::Elem_521d60()
{
    m_type = 6;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0;
    m_74 = 0;
    m_78 = 0;
}

struct Elem_m3_521da0 : bdStatRowBase
{
    int m_70;
    int m_74;
    int m_78;
    int m_7c;

    Elem_m3_521da0();
};

Elem_m3_521da0::Elem_m3_521da0()
{
    m_type = 7;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0;
    m_74 = 0;
    m_78 = 0;
    m_7c = 0;
}

struct Elem_m3_521de0 : bdStatRowBase
{
    int m_70;
    int m_74;
    int m_78;
    int m_7c;

    Elem_m3_521de0();
};

Elem_m3_521de0::Elem_m3_521de0()
{
    m_type = 8;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0;
    m_74 = 0;
    m_78 = 0;
    m_7c = 0;
}

struct Elem_m3_521e20 : bdStatRowBase
{
    float m_70;
    float m_74;
    int m_78;
    int m_7c;

    Elem_m3_521e20();
};

Elem_m3_521e20::Elem_m3_521e20()
{
    m_type = 9;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0.0f;
    m_74 = 0.0f;
    m_78 = 0;
    m_7c = 0;
}

struct Elem_m3_521e60 : bdStatRowBase
{
    float m_70;
    int m_74;
    int m_78;

    Elem_m3_521e60();
};

Elem_m3_521e60::Elem_m3_521e60()
{
    m_type = 10;
    m_68 = 0;
    m_6c = 1;
    m_70 = 0.0f;
    m_74 = 0;
    m_78 = 0;
}

struct Elem_m3_521ea0 : bdStatRowBase
{
    char pad70[0x4];
    float m_74;

    Elem_m3_521ea0();
};

Elem_m3_521ea0::Elem_m3_521ea0()
{
    m_type = 11;
    m_74 = 0.0f;
    m_68 = 1;
    m_6c = 1;
}

struct Elem_m3_521ee0 : bdStatRowBase
{
    float m_70;
    int m_74;
    int m_78;
    float m_7c;

    Elem_m3_521ee0();
};

Elem_m3_521ee0::Elem_m3_521ee0()
{
    m_74 = 0;
    m_78 = 0;
    m_70 = 0.0f;
    m_type = 12;
    m_7c = 60.0f;
    m_68 = 1;
    m_6c = 1;
}

struct Elem_m3_521f30 : bdStatRowBase
{
    char pad70[0x4];
    float m_74;
    char m_78;
    char m_79;

    Elem_m3_521f30();
};

Elem_m3_521f30::Elem_m3_521f30()
{
    m_79 = 0;
    m_type = 13;
    m_74 = 0.0f;
    m_78 = 3;
    m_68 = 1;
    m_6c = 1;
}

struct Elem_521f70 : bdStatRowBase
{
    short m_70;
    short m_72;

    Elem_521f70();
};

Elem_521f70::Elem_521f70()
{
    m_70 = 0;
    m_72 = 0;
    m_type = 14;
    m_68 = 1;
    m_6c = 1;
}

struct Elem_521fb0 : bdStatRowBase
{
    int m_70;
    int m_74;

    Elem_521fb0();
};

Elem_521fb0::Elem_521fb0()
{
    m_type = 15;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0;
    m_74 = 0;
}

struct Elem_521ff0 : bdStatRowBase
{
    short m_70;
    short m_72;
    short m_74;
    short m_76;
    short m_78;
    short m_7a;
    int m_7c;
    int m_80;

    Elem_521ff0();
};

Elem_521ff0::Elem_521ff0()
{
    m_70 = 0;
    m_72 = 0;
    m_76 = 0;
    m_74 = 0;
    m_78 = 0;
    m_7a = 0;
    m_7c = 0;
    m_80 = 0;
    m_type = 16;
    m_68 = 1;
    m_6c = 1;
}

struct Elem_m3_522040 : bdStatRowBase
{
    float m_70;
    int m_74;
    int m_78;
    int m_7c;

    Elem_m3_522040();
};

Elem_m3_522040::Elem_m3_522040()
{
    m_type = 17;
    m_70 = 0.0f;
    m_74 = 0;
    m_68 = 1;
    m_6c = 1;
    m_78 = 0;
    m_7c = 0;
}

struct Elem_m3_522080 : bdStatRowBase
{
    float m_70;
    int m_74;

    Elem_m3_522080();
};

Elem_m3_522080::Elem_m3_522080()
{
    m_74 = 0;
    m_type = 18;
    m_70 = 0.0f;
    m_68 = 1;
    m_6c = 1;
}

struct Elem_m3_5220c0 : bdStatRowBase
{
    float m_70;
    float m_74;
    int m_78;
    int m_7c;

    Elem_m3_5220c0();
};

Elem_m3_5220c0::Elem_m3_5220c0()
{
    m_type = 19;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0.0f;
    m_74 = 0.0f;
    m_78 = 0;
    m_7c = 0;
}

struct Elem_m3_522100 : bdStatRowBase
{
    int m_70;
    int m_74;
    int m_78;

    Elem_m3_522100();
};

Elem_m3_522100::Elem_m3_522100()
{
    m_70 = 0;
    m_74 = 0;
    m_78 = 0;
    m_type = 20;
    m_68 = 1;
    m_6c = 1;
}

struct Elem_522140 : bdStatRowBase
{
    float m_70;
    int m_74;

    Elem_522140();
};

Elem_522140::Elem_522140()
{
    m_type = 21;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0.0f;
    m_74 = 0;
}

struct Elem_m3_522180 : bdStatRowBase
{
    float m_70;
    int m_74;
    int m_78;
    int m_7c;

    Elem_m3_522180();
};

Elem_m3_522180::Elem_m3_522180()
{
    m_type = 22;
    m_70 = 0.0f;
    m_74 = 0;
    m_68 = 1;
    m_6c = 1;
    m_78 = 0;
    m_7c = 0;
}

struct Elem_m3_5221c0 : bdStatRowBase
{
    int m_70;
    int m_74;

    Elem_m3_5221c0();
};

Elem_m3_5221c0::Elem_m3_5221c0()
{
    m_type = 23;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0;
    m_74 = 0;
}

struct Elem_522200 : bdStatRowBase
{
    int m_70;
    int m_74;

    Elem_522200();
};

Elem_522200::Elem_522200()
{
    m_type = 24;
    m_68 = 1;
    m_6c = 1;
    m_70 = 0;
    m_74 = 1;
}

struct Elem_522240
{
    int m_0;
    int m_4;
    int m_8;
    int m_c;
    int m_10;
    int m_14;
    float m_18;
    int m_1c;
    int m_20;
    float m_24;
    int m_28;

    Elem_522240();
};

Elem_522240::Elem_522240()
{
    m_18 = 1.0f;
    m_c = 0;
    m_10 = 0;
    m_14 = -1;
    m_1c = 0;
    m_20 = 0;
    m_24 = 0.0f;
    m_28 = 0;
}
