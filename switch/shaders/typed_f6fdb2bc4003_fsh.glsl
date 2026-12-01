#version 460
// Shadow volume pixel stage: colour writes are disabled by its material.
layout(location=0) out vec4 out_colour;
void main(){out_colour=vec4(0.0);}
