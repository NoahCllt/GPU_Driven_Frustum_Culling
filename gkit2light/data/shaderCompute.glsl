#version 430
#ifdef COMPUTE_SHADER

layout(local_size_x = 64) in;

struct Plane {
    vec4  point;
    vec4  normal;
};

struct AABB {
    vec3 min;
    vec3 max;
};

struct IndirectParam
{
    uint index_count;
    uint instance_count;
    uint first_vertex;
    uint first_instance;
};

struct RegionData
{
    uint first;
    uint count;
};

layout(std430, binding = 0) readonly buffer AABBBuffer {
    AABB boxes[];
};

layout(std430, binding = 1) readonly buffer FrustumBuffer {
    Plane planes[6];
};

layout(std430, binding = 3) buffer DrawCommands
{
    IndirectParam commands[];
};

layout(std430, binding = 4) buffer DrawCount
{
    uint drawCount;
};

layout(std430, binding = 5) readonly buffer RegionBuffer
{
    RegionData regions[];
};

uniform uint numBoxes;

bool aabbOutsidePlane(AABB box, Plane p)
{
    int outside = 0;
    for(int x=0;x<=1;x++)
    for(int y=0;y<=1;y++)
    for(int z=0;z<=1;z++)
    {
        vec3 v = vec3(
            x==1 ? box.max.x : box.min.x,
            y==1 ? box.max.y : box.min.y,
            z==1 ? box.max.z : box.min.z
        );
        if(dot(p.normal.xyz, v - p.point.xyz) > 0)
            outside++;
    }
    return outside == 8;
}

void main()
{
    uint id = gl_GlobalInvocationID.x;
    if (id >= numBoxes) return;

    for (int i = 0; i < 6; ++i) {
        if (aabbOutsidePlane(boxes[id], planes[i])) {
            return; // invisible
        }
    }

    uint cmdIndex = atomicAdd(drawCount, 1);

    commands[cmdIndex].index_count = regions[id].count;   // g.n
    commands[cmdIndex].instance_count = 1;
    commands[cmdIndex].first_vertex   = regions[id].first;
    commands[cmdIndex].first_instance = 0;
}

#endif