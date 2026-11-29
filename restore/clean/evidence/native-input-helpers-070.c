/* 004cde60 pinned Pharaoh.exe procedure; REA dossier ev_b6c7bbe98bcb1a2e1eba37aa6a9d5ac302cc499aacac4d31776b85f6da5bde1. */
int FUN_004cde60(int value, int denominator)
{
    if (denominator != 0) {
        return (value * 100) / denominator;
    }
    return 0;
}

/* 0053b090 pinned Pharaoh.exe procedure; REA dossier ev_ea4aa41c0c270271f7f702fa65fe01d1e550044bab2e15de5c2f9d15bc9d432f. */
void FUN_0053b090(int effect_slot)
{
    if ((DAT_00f55b88 != 0) && (effect_slot < 0x13) &&
        (DAT_00e38e63 != 0) &&
        ((int)DAT_00f543b8[effect_slot] >= 0)) {
        DAT_00e92db0 = DAT_00e38ec4;
        DAT_00e92db4 = 0x40;
        DAT_00e92da8 = 0xffffffff;
        DAT_00e92db8 = 1;
        DAT_00e92dac = DAT_00f543b8[effect_slot];
        FUN_0055f0e8(&DAT_00e92da8);
    }
}
