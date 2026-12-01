#version 460
layout(location=0) in vec4 in_d0;
layout(location=0) out vec4 out_colour;
void main(){out_colour=clamp(in_d0,0.0,1.0);}
