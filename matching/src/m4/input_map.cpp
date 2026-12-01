// Maps controller buttons to the per-player action state.
#include "matching.h"
extern "C" void __cdecl _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

struct Raw_453640
{
    int f0;
    unsigned int buttons;
    int pad08[(0x94 - 8) / 4];
    short axes[(0x1d0 - 0x94) / 2];
    int connected;
};

struct Keys_453640
{
    int axes[3];
    unsigned int boost;
    unsigned int brake;
    unsigned int gear;
    unsigned char flags;
};

struct Mapping_453640
{
    unsigned int input0;
    unsigned int output0;
    unsigned int input1;
    unsigned int output1;
};

struct State_453640
{
    unsigned int down;
    unsigned int previous;
    unsigned int pressed;
    unsigned int released;
};

extern Mapping_453640 g_5a7bc0[7];
extern State_453640 g_7d6770_buttons[];
Raw_453640 *FUN_407930(int);

// Grouped locals preserve the original LTCG loop base and registers.
struct Loop_453640
{
    unsigned int down;
    unsigned int *pointer;
};

void FUN_453640(int player, Keys_453640 *keys)
{
    Loop_453640 value;
    value.down = 0;
    Raw_453640 *raw = FUN_407930(player);
    unsigned int buttons = raw->buttons;
    State_453640 *state = &g_7d6770_buttons[player];
    value.pointer = &g_5a7bc0[0].output1;
    for (int n = 7; n; n--, value.pointer += 4)
    {
        if (value.pointer[-3] & buttons)
            value.down |= value.pointer[-2];
        if (value.pointer[-1] & buttons)
            value.down |= value.pointer[0];
    }
    if (keys->boost & buttons)
        value.down |= 0x80;
    if (keys->brake & buttons)
        value.down |= 0x40;
    if (keys->gear & buttons)
        value.down |= 0x40000;
    state->previous = state->down;
    state->down = value.down;
    state->pressed = value.down & ~state->previous;
    state->released = state->previous & ~value.down;
}


struct AxisState_453860
{
    int flags;
    int value;
    int previous;
    int pressed;
};

struct Steer_5a7c30
{
    int accel;
    int start;
    int decel;
    int decel_div;
    float f10;
    float f14;
};

extern AxisState_453860 g_7d6810_axes[][7];
extern float g_7d6884[];
extern int g_78026c;
extern signed char g_7c24cb;
extern signed char g_7c24ca;
extern int g_7d6880;
extern Steer_5a7c30 g_5a7c30[];
extern Steer_5a7c30 g_5a7cf0;
extern Keys_453640 g_5a7b30[];
extern Keys_453640 g_5a7b50[];
extern const float g_628154;
extern const float g_62817c;
extern const float g_5b0068;
extern const float g_628104;
extern const float g_62806c;
extern const float g_6280c4;

extern "C" double __cdecl fabs(double);
#pragma intrinsic(fabs)

int FUN_4537c0(int target, int cur);
void FUN_406fa0();

struct Float_453860 {
    float data;
    __forceinline operator float() const { return data; }
    __forceinline Float_453860 &operator=(float v) { data = v; return *this; }

};
static __forceinline float NormalizeAxis_453860(int input, float *pzone)
{
    float &deadzone = *pzone;
    Float_453860 result;
    result = g_62806c - deadzone;
    float value = (float)input * g_628154;
    Float_453860 &output = result;
    if (fabs(value) < deadzone)
        output = 0.0f;
    else
    {
        if (value > 0.0f)
            output = (value - deadzone) / output;
        else
            output = (value + deadzone) / output;
    }
    return output;
}


struct Locals_453860
{
    float deadzone;
    float value;
};

// NONMATCHING: VC7.1 floating-point temporary registers and stack allocation differ.
void FUN_453860(int player, Keys_453640 *keys)
{
    Locals_453860 local;
    Raw_453640 *raw = FUN_407930(player);
    AxisState_453860 *state = g_7d6810_axes[player];
    state[0].previous = state[0].value;
    state[1].previous = state[1].value;
    state[2].previous = state[2].value;
    state[3].previous = state[3].value;
    state[4].previous = state[4].value;
    state[5].previous = state[5].value;
    state[6].previous = state[6].value;
    state[1].value = (unsigned short)raw->axes[keys->axes[1]];
    state[2].value = (unsigned short)raw->axes[keys->axes[2]];
    state[1].pressed = ((state[1].previous ^ state[1].value) & state[1].value & ~0x7f) != 0;
    state[2].pressed = ((state[2].previous ^ state[2].value) & state[2].value & ~0x7f) != 0;

    float &deadzone = local.deadzone;
    deadzone = g_62817c;
    if (!(keys->flags & 1))
        deadzone = g_5b0068;
    local.deadzone = deadzone;
    local.value = NormalizeAxis_453860(raw->axes[keys->axes[0]], &local.deadzone);
    float digital = g_7d6884[player];
    Steer_5a7c30 *steer;
    if (g_78026c != 0x10)
        steer = &g_5a7cf0;
    else
        steer = &g_5a7c30[g_7c24cb];
    if (raw->buttons & 0x80)
    {
        digital += steer->f10;
        if (digital > g_62806c)
            digital = g_62806c;
    }
    else if (raw->buttons & 0x100)
    {
        digital -= steer->f10;
        if (digital < g_6280c4)
            digital = g_6280c4;
    }
    else if (digital > 0.0f)
    {
        digital -= steer->f14;
        if (digital < 0.0f)
            digital = 0.0f;
    }
    else if (digital < 0.0f)
    {
        digital += steer->f14;
        if (digital > 0.0f)
            digital = 0.0f;
    }
    g_7d6884[player] = digital;
    if (fabs(digital) > fabs(local.value))
        local.value = digital;
    state[0].value = (int)(g_628104 * local.value);
    state[3].value = (int)(NormalizeAxis_453860(raw->axes[14], &local.deadzone) * g_628104);
    state[4].value = (int)(NormalizeAxis_453860(raw->axes[15], &local.deadzone) * g_628104);
    state[5].value = (int)(NormalizeAxis_453860(raw->axes[21], &local.deadzone) * g_628104);
    state[6].value = (int)(NormalizeAxis_453860(raw->axes[22], &local.deadzone) * g_628104);
    if (!(keys->flags & 1))
        state[0].value = FUN_4537c0(state[0].value, state[0].previous);
}


void FUN_453bb0()
{
    FUN_406fa0();
    Raw_453640 *raw = FUN_407930(0);
    if (raw->connected)
    {
        Keys_453640 *keys = &g_5a7b50[g_7d6880];
        // Keep the zero argument setup inside this branch (no emitted instruction).
        _ReadWriteBarrier();
        FUN_453640(0, keys);
        FUN_453860(0, keys);
    }
    else
    {
        Keys_453640 *keys = &g_5a7b30[g_7c24ca];
        FUN_453640(0, keys);
        FUN_453860(0, keys);
    }
}
