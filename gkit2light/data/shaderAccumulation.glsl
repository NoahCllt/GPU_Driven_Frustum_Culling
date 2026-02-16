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

uniform int nbAccumulation;
uniform float cameraSpeed;
uniform sampler2D histTex;
uniform sampler2D currentTex;
uniform sampler2D reprojectionTex;

out vec4 fragColor;

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    vec2 prevPixel = texelFetch(reprojectionTex, pixel, 0).rg;
    ivec2 prevCoord = ivec2(prevPixel);

    float velocity_pixel = length(vec2(pixel - prevCoord));

    
    float alpha_local = clamp(velocity_pixel, 0.02, 0.4);
    float alpha_camera = clamp(cameraSpeed, 0.02, 0.4);

    float alpha = max(alpha_local, alpha_camera);

    ivec2 size = textureSize(histTex, 0);

    bool invalid =
        prevCoord.x < 0 || prevCoord.y < 0 ||
        prevCoord.x >= size.x || prevCoord.y >= size.y;

    vec4 current = texelFetch(currentTex, pixel, 0);

    if (invalid)
    {
        //fragColor = current*vec4(0.8,0.3,0.7,1.0);//DEBUG
        fragColor = current;
    }
    else {
        vec4 history = texelFetch(histTex, prevCoord, 0);
        float invAcc = 1.0/float(nbAccumulation + 1.0);
        fragColor = (history * (1.0 - alpha) + current * alpha); //TAA avec alpha adaptatif
        //fragColor = (history * nbAccumulation + current) * invAcc; //TAA avec moyenne exponentielle
    }
}
#endif
