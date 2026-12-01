#version 460
// Colour writes and alpha testing are disabled for this depth/stencil-only pass.
layout(early_fragment_tests) in;
layout(location=0) out vec4 out_colour;
void main(){out_colour=vec4(0.0);}
