#version 450
// Shader de teste escrito para o Fofita. Escurece a borda inferior e direita
// de cada pixel do jogo; usa SourceSize e a resolucao final da tela.

layout(push_constant) uniform Push
{
    vec4 SourceSize;
    vec4 OutputSize;
} params;

layout(std140, set = 0, binding = 0) uniform UBO
{
    mat4 MVP;
} global;

#pragma stage vertex
layout(location = 0) in vec4 Position;
layout(location = 1) in vec2 TexCoord;
layout(location = 0) out vec2 vTexCoord;

void main()
{
    gl_Position = global.MVP * Position;
    vTexCoord = TexCoord;
}

#pragma stage fragment
layout(location = 0) in vec2 vTexCoord;
layout(location = 0) out vec4 FragColor;
layout(set = 0, binding = 2) uniform sampler2D Source;

// Integral da faixa escura periodica [0.7, 1.0) em unidades de texel.
float integral_grade(float x)
{
    return floor(x) * 0.3 + max(fract(x) - 0.7, 0.0);
}

// Cobertura da faixa no pixel de saida, inclusive em escala fracionaria.
float cobertura(float centro, float largura)
{
    float p = fract(centro);
    return clamp((integral_grade(p + largura * 0.5) -
                  integral_grade(p - largura * 0.5)) / largura, 0.0, 1.0);
}

void main()
{
    vec3 cor = texture(Source, vTexCoord).rgb;
    vec2 centro = vTexCoord * params.SourceSize.xy;
    vec2 largura = params.SourceSize.xy / params.OutputSize.xy;
    float linha = 1.0 - 0.5 * cobertura(centro.y, largura.y);
    float coluna = 1.0 - 0.25 * cobertura(centro.x, largura.x);
    FragColor = vec4(cor * linha * coluna, 1.0);
}
