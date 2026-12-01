#version 460
// Composite the compact CMAA2 result before the native-output HUD.
layout(location=0) out vec4 outColor;
layout(binding=0) uniform sampler2D scene;
layout(std140,binding=0) uniform Params { vec4 metrics; vec4 dst; };
void main(){outColor=vec4(textureLod(scene,(gl_FragCoord.xy-dst.xy)/dst.zw,0.0).rgb,1.0);}
