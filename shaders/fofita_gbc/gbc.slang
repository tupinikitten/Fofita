#version 450
// Fofita: modelo visual original de LCD reflexivo, sem historico.
layout(push_constant) uniform Push { vec4 SourceSize; vec4 OutputSize; } params;
layout(std140,set=0,binding=0) uniform UBO { mat4 MVP; } global;
#pragma stage vertex
layout(location=0) in vec4 Position;
layout(location=1) in vec2 TexCoord;
layout(location=0) out vec2 uv;
void main(){ gl_Position=global.MVP*Position; uv=TexCoord; }
#pragma stage fragment
layout(location=0) in vec2 uv;
layout(location=0) out vec4 FragColor;
layout(set=0,binding=2) uniform sampler2D Source;
float integral(float x,float a,float b) {
    return floor(x)*(b-a)+clamp(fract(x)-a,0.0,b-a);
}
float coverage(float x,float width,float a,float b) {
    float p=fract(x);
    return clamp((integral(p+width*0.5,a,b)-integral(p-width*0.5,a,b))/width,0.0,1.0);
}
void main(){
    vec3 c=texture(Source,uv).rgb;
    float l=dot(c,vec3(0.299,0.587,0.114));
    // Luz ambiente acinzentada; brancos nao emissivos e pretos nao absolutos.
    vec3 reflective=mix(vec3(0.075,0.085,0.080),vec3(0.74,0.75,0.68),mix(vec3(l),c,0.80));
    vec2 p=uv*params.SourceSize.xy;
    vec2 w=max(params.SourceSize.xy/params.OutputSize.xy,vec2(0.0001));
    vec3 stripes=vec3(coverage(p.x,w.x,0.025,0.31),
                      coverage(p.x,w.x,0.355,0.645),
                      coverage(p.x,w.x,0.69,0.975));
    // Integrar cobertura evita cintilacao quando subpixels nao sao resolvidos.
    float fade=smoothstep(2.0,5.0,1.0/w.x);
    vec3 mask=mix(vec3(1.0),vec3(0.78)+0.66*stripes,fade);
    float row=1.0-0.17*coverage(p.y,w.y,0.88,1.0);
    FragColor=vec4(clamp(reflective*mask*row,0.0,1.0),1.0);
}
