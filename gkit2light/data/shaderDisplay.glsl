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
uniform sampler2D tex;

out vec4 fragColor;

void main()
{
    vec2 uv = gl_FragCoord.xy / textureSize(tex, 0);

    vec4 acc = texture(tex, uv);
    vec3 ambiant =  vec3(0.3,0.3,0.3);
    vec4 albedo = texture(gColor, uv);

    //vec4 color = vec4(albedo.rgb * (ambiant + acc.rgb), albedo.a); //TAA sur l'illumination
    vec4 color = acc; //TAA sur la couleur finale
    //vec4 color = vec4(albedo.rgb, 0.5); //TAA sur la couleur finale

    fragColor = color;
}
#endif