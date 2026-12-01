// flags: /O2 /Ob1 /Gy
// LibTomCrypt des3_keysize (its own source file: the des.c literals are separate copies in the EXE).
#include "matching.h"

void FUN_536d60(const char *v, const char *s, int d); // crypt_argchk

extern const char s_des3KeysizeExpr[] = "keysize != NULL";
extern const char s_des3KeysizeFile[] = "src/ciphers/des.c";

int FUN_5733b0(int *keysize)
{
    if (keysize == 0)
        FUN_536d60(s_des3KeysizeExpr, s_des3KeysizeFile, 0x760);
    if (*keysize < 24)
        return 3;
    *keysize = 24;
    return 0;
}

void *keep_dw_ld0 = (void *)&FUN_5733b0;
