#version 420

#ifdef VERTEX_SHADER

void main()
{
    const vec2 pos[3] = vec2[3](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );

    gl_Position = vec4(pos[gl_VertexID], 0.0, 1.0);
}

#endif

#ifdef FRAGMENT_SHADER

uniform sampler2D gColor;
uniform sampler2D gNormal;
uniform sampler2D gDepth;

uniform mat4 invProjection;
uniform mat4 invView;
uniform mat4 prevView;
uniform mat4 prevProjection;
uniform mat4 viewport;

struct Light {
    vec3 position;
    float intensity;
};

uniform Light lights[256];
uniform int lightOffset;
uniform int lightCount;

// SORTIES
layout(location = 0) out vec4 outCurrentColor; // couleur finale
layout(location = 1) out vec2 outReprojection; // reprojection pour TAA

vec3 reconstruct_position(vec2 uv, float depth)
{
    float z = depth * 2.0 - 1.0;
    vec4 clip = vec4(uv * 2.0 - 1.0, z, 1.0);

    vec4 viewPos = invProjection * clip;
    viewPos /= viewPos.w;

    vec4 worldPos = invView * viewPos;
    return worldPos.xyz;
}

void main()
{
    vec2 uv = gl_FragCoord.xy / textureSize(gColor, 0);

    vec4 albedo = texture(gColor, uv);
    vec3 normal = normalize(texture(gNormal, uv).xyz);
    float depth = texture(gDepth, uv).r;

    if (depth >= 1.0)
    {
        outCurrentColor = vec4(vec3(0.3,.45,0.85), 1.0); //couleur ciel
        outReprojection = vec2(-1.0);
        return;
    }


    vec3 pos = reconstruct_position(uv, depth);

    // calcul des lumières
    vec3 lightAccum = vec3(0.0);
    for (int i = 0; i < lightCount; ++i)
    {
        int id = lightOffset + i;
        Light l = lights[id];

        vec3 L = l.position - pos;
        float d = length(L);
        L /= d;

        float NdotL = max(dot(normal, L), 0.0);
        lightAccum += (l.intensity * NdotL) / (d * d);
    }

    vec3 ambiant = vec3(0.5);


    // calcul de la reprojection pour TAA
    vec4 p_world = vec4(pos, 1.0);
    vec4 p_prev_clip = prevProjection * prevView * p_world;
    p_prev_clip /= p_prev_clip.w;

    vec4 p_prev_screen = viewport * p_prev_clip;
    
    outReprojection = p_prev_screen.xy;
    
    // écriture de la couleur finale
    //outCurrentColor = vec4(lightAccum, 1.0); //TAA sur l'illumination
    outCurrentColor = vec4(albedo.rgb * (lightAccum + ambiant), albedo.a); //TAA sur la couleur finale
}

#endif
