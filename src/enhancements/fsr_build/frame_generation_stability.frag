#version 450
// Geometry without reliable history and composited particles cannot be
// interpolated from the opaque surface's depth/motion. Keep their real-frame
// colour locally; preserve AMD interpolation for the reliable opaque scene.
layout(set=0,binding=3) uniform sampler2D current_colour;
layout(set=0,binding=4) uniform sampler2D current_reactive;
layout(set=0,binding=5) uniform sampler2D previous_reactive;
layout(location=0) out vec4 pixel;
void main(){
    vec2 uv=gl_FragCoord.xy/vec2(textureSize(current_colour,0));
    vec2 step_uv=2.0/vec2(textureSize(current_reactive,0));
    float rejection=0.0;
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
        vec2 p=uv+vec2(x,y)*step_uv;
        rejection=max(rejection,max(texture(current_reactive,p).r,texture(previous_reactive,p).r));
    }
    pixel=vec4(texture(current_colour,uv).rgb,smoothstep(0.03,0.18,rejection));
}
