#version 450
// Stencil-only traffic volumes: no colour, alpha test, textures or depth output.
layout(early_fragment_tests) in;
void main(){}
