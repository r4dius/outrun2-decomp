// Exact signed INT8 dot arithmetic for devices without an accelerated
// packed-dot instruction. Each halfword holds one independent two-byte sum.
// A byte product is in [-16256,16384]; a pair is in [-32512,32768].
// Biasing a wrapped pair by 32512 maps it exactly into unsigned [0,65280],
// including the exceptional (-128)*(-128) endpoints. No model weight or
// floating-point operation is changed. Native accelerated devices retain
// the original intrinsic through their original shader variant.
// Background: BC250 FSR4 paired-halfword work by dmorazasanchez / daniel-h-0:
// https://github.com/daniel-h-0/bc250-fsr4-fork/tree/528f13b17e48bfba5b153f17ec4ebdfb3afa5bcb
// This is an independent HLSL implementation of the integer identity above.
#ifndef OR2_PACKED_INT8_DOT
#define OR2_PACKED_INT8_DOT
#ifdef OR2_FSR4_DOT_MODE
static const bool or2_pair_signed_dot = OR2_FSR4_DOT_MODE != 0;
#else
// Used only by the small arithmetic test. Production shaders compile both
// choices separately so no per-dot branch reaches the driver's compiler.
[[vk::constant_id(2)]] const bool or2_pair_signed_dot = false;
#endif
int or2_signed_byte_dot(uint a, uint b, int accumulator){
    if(!or2_pair_signed_dot)return dot4add_i8packed(a,b,accumulator);
    int16_t2 halves_a=int16_t2(int16_t(a),int16_t(a>>16));
    int16_t2 halves_b=int16_t2(int16_t(b),int16_t(b>>16));
    int16_t2 even_a=(halves_a<<8)>>8,odd_a=halves_a>>8;
    int16_t2 even_b=(halves_b<<8)>>8,odd_b=halves_b>>8;
    int16_t2 sums=even_a*even_b+odd_a*odd_b;
    uint16_t2 biased=uint16_t2(sums+int16_t2(32512,32512));
    return (int(biased.x)+int(biased.y)-65024)+accumulator;
}
#define dot4add_i8packed or2_signed_byte_dot
#endif
