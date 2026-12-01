// Cabinet smoke uses straight alpha, unlike the PC alpha-expansion shader.
// Accumulate premultiplied RGB and transmittance in the shared half target.
#version 460
layout(early_fragment_tests) in;
layout(location=0) in vec4 in_d0;
layout(location=2) in vec4 in_t0;
layout(location=0) out vec4 out_colour;
layout(binding=0) uniform sampler2D tex2d0;
void main(){
    vec4 c=clamp(texture(tex2d0,in_t0.xy)*in_d0,0.0,1.0);
    out_colour=vec4(c.rgb*c.a,c.a);
}
