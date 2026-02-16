#version 420
 

uniform float time;

uniform mat4 mvpMatrix;
uniform mat4 modelMatrix;
uniform mat4 normalMatrix;

#ifdef VERTEX_SHADER

layout(location= 0) in vec3 position;
layout(location= 1) in vec2 texcoord;
layout(location= 2) in vec3 normal;
layout(location= 3) in vec4 color; 

out vec2 vTexcoord;
out vec3 vNormal;
out vec3 vFragPos;

// doit calculer la position d'un sommet dans le repere projectif
// indice du sommet : gl_VertexID
void main( )
{
        vec4 worldPos = modelMatrix * vec4(position, 1.0);

        gl_Position = mvpMatrix * vec4(position,1.0);
        vNormal = mat3(modelMatrix) * normal;
        vTexcoord = texcoord;
        vFragPos = worldPos.xyz;
}

#endif
 
#ifdef FRAGMENT_SHADER
uniform sampler2D texture0;
in vec2 vTexcoord;
in vec3 vNormal;
in vec3 vFragPos;
layout(location = 0) out vec4 outColor;
layout(location = 1) out vec3 outNormal;
uniform int taaFrame;
out vec4 fragColor;

uint hash(uint x)
{
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

float random(vec2 p, int frame)
{
    uint seed = uint(p.x) * 1973u + uint(p.y) * 9277u + uint(frame) * 26699u;
    return float(hash(seed)) / float(0xffffffffu);
}


void main()
{
    vec4 texColor = texture(texture0, vTexcoord);
    
    float r = random(gl_FragCoord.xy, taaFrame);

    if(0.3 > texColor.a)
        discard;

    outColor = texColor;
    outNormal = normalize(vNormal);
    
}
#endif 