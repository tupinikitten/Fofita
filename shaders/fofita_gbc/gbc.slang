#version 450
// Fofita: modelo visual original de LCD reflexivo, sem historico.
#pragma parameter fofita_luz "Luz ambiente" 0.50 0.0 1.0 0.01
#pragma parameter fofita_cor "Correcao de cor" 0.75 0.0 1.0 0.01
#pragma parameter fofita_grade "Grade LCD" 0.50 0.0 1.0 0.01
#pragma parameter fofita_transl "Translucidez" 0.50 0.0 1.0 0.01
layout(push_constant) uniform Push {
    vec4 SourceSize; vec4 OutputSize;
    float fofita_luz; float fofita_cor; float fofita_grade; float fofita_transl;
} params;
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
    vec3 raw=texture(Source,uv).rgb;
    // Ajuste por minimos quadrados nao negativos sobre a captura do titulo do Zelda DX
    // (referencia aprovada pelo mantenedor, 5 cores medidas): mistura de canais mais
    // elevacao dos pretos (maior no azul). Em 75% (padrao) reproduz a medida;
    // 100% exagera em cerca de um terco; 0% desliga.
    vec3 lcd=vec3(dot(raw,vec3(0.94,0.00,0.00))+0.06,
                  dot(raw,vec3(0.20,0.49,0.20))+0.11,
                  dot(raw,vec3(0.01,0.00,0.84))+0.15);
    vec3 c=clamp(mix(raw,lcd,params.fofita_cor/0.75),0.0,1.0);
    float l=dot(c,vec3(0.299,0.587,0.114));
    // Base reflexiva do painel LCD; luz ambiente ajusta claros e escuros.
    vec3 panelDark = vec3(0.035,0.040,0.038)*(0.5+1.0*params.fofita_luz);
    vec3 panelLight = clamp(vec3(0.71,0.70,0.71)*(0.55+0.9*params.fofita_luz),0.0,1.0);
    vec3 toned = mix(vec3(l),c,0.85);
    vec3 reflective = mix(panelDark,panelLight,toned);

    // Translucidez dependente da luminancia; preserva os contornos escuros.
    // Curva: 0.5 mantem o ajuste anterior (28%); 1.0 chega a cerca de 79%.
    float translucency = smoothstep(0.35,1.0,l)*0.28*pow(params.fofita_transl*2.0,1.5);
    vec3 ambient = mix(panelDark,panelLight,l);
    reflective = mix(reflective,ambient,translucency);

    vec2 p=uv*params.SourceSize.xy;
    vec2 w=max(params.SourceSize.xy/params.OutputSize.xy,vec2(0.0001));
    vec3 stripes=vec3(coverage(p.x,w.x,0.025,0.31),
                      coverage(p.x,w.x,0.355,0.645),
                      coverage(p.x,w.x,0.69,0.975));
    // Reduz parte do croma da grade para nao tingir fundos claros.
    stripes=mix(stripes,vec3((stripes.r+stripes.g+stripes.b)/3.0),0.35);
    // Integrar cobertura evita cintilacao quando subpixels nao sao resolvidos.
    float fade=smoothstep(2.0,6.0,1.0/w.x);
    // Grade 0.5 equivale ao ajuste anterior (amplitude 0.42, linha 0.08).
    // Curva: 0.5 mantem o ajuste anterior; 1.0 e claramente mais marcada.
    float gcurva=params.fofita_grade*(1.0+params.fofita_grade)/1.5;
    float amp=0.84*gcurva;
    float row_amp=0.16*gcurva;
    vec3 mask=mix(vec3(1.0),vec3(1.0-0.285*amp)+amp*stripes,fade);
    float row=1.0-row_amp*smoothstep(2.0,4.0,1.0/w.y)*coverage(p.y,w.y,0.90,1.0);
    FragColor=vec4(clamp(reflective*mask*row,0.0,1.0),1.0);
}
