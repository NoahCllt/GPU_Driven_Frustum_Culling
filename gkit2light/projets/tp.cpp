#include "wavefront.h"
#include "texture.h"

#include "draw.h"        
#include "vector"        
#include "app.h"        // classe Application a deriver
#include "app_time.h"

#include "program.h"
#include "uniforms.h"


// utilitaire. creation d'une grille / repere. permet de visualiser l'espace autour des objets.
Mesh make_grid(const int n = 10)
{
    Mesh grid = Mesh(GL_LINES);

    // grille
    grid.color(White());
    for (int x = 0; x < n; x++)
    {
        float px = float(x) - float(n) / 2 + .5f;
        grid.vertex(Point(px, 0, -float(n) / 2 + .5f));
        grid.vertex(Point(px, 0, float(n) / 2 - .5f));
    }

    for (int z = 0; z < n; z++)
    {
        float pz = float(z) - float(n) / 2 + .5f;
        grid.vertex(Point(-float(n) / 2 + .5f, 0, pz));
        grid.vertex(Point(float(n) / 2 - .5f, 0, pz));
    }

    // axes XYZ
    grid.color(Red());
    grid.vertex(Point(0, .1, 0));
    grid.vertex(Point(1, .1, 0));

    grid.color(Green());
    grid.vertex(Point(0, .1, 0));
    grid.vertex(Point(0, 1, 0));

    grid.color(Blue());
    grid.vertex(Point(0, .1, 0));
    grid.vertex(Point(0, .1, 1));

    glLineWidth(2);

    return grid;
}

Mesh make_grid_camera()
{
    Mesh camera = Mesh(GL_LINES);

    // pyramide de vision de la camera
    camera.color(Yellow());
    camera.vertex(0, 0, 0);
    camera.vertex(-0.5, -0.5, -1);
    camera.vertex(0, 0, 0);
    camera.vertex(-0.5, 0.5, -1);
    camera.vertex(0, 0, 0);
    camera.vertex(0.5, 0.5, -1);
    camera.vertex(0, 0, 0);
    camera.vertex(0.5, -0.5, -1);

    camera.vertex(-0.5, -0.5, -1);
    camera.vertex(-0.5, 0.5, -1);

    camera.vertex(-0.5, 0.5, -1);
    camera.vertex(0.5, 0.5, -1);

    camera.vertex(0.5, 0.5, -1);
    camera.vertex(0.5, -0.5, -1);

    camera.vertex(0.5, -0.5, -1);
    camera.vertex(-0.5, -0.5, -1);

    camera.color(Red());
    camera.vertex(Point(0, .1, 0));
    camera.vertex(Point(1, .1, 0));

    camera.color(Green());
    camera.vertex(Point(0, .1, 0));
    camera.vertex(Point(0, 1, 0));

    camera.color(Blue());
    camera.vertex(Point(0, .1, 0));
    camera.vertex(Point(0, .1, 1));

    return camera;
}

bool RayIntersectsTriangle(Point rayOrigin,
    Vector rayVector,
    Point  v1,
    Point  v2,
    Point  v3,
    Point& outIntersectionPoint)
{
    const float EPSILON = 0.0000001;
    Vector edge1(v1, v2);
    Vector edge2(v1, v3);
    Vector h, s, q;
    float a, f, u, v;
    h = cross(rayVector, edge2);
    a = dot(edge1, h);
    if (a > -EPSILON && a < EPSILON)
        return false;

    f = 1.0 / a;
    s = rayOrigin - v1;
    u = f * (dot(s, h));
    if (u < 0.0 || u > 1.0)
        return false;
    q = cross(s, edge1);
    v = f * dot(rayVector, q);
    if (v < 0.0 || u + v > 1.0)
        return false;

    float t = f * dot(edge2, q);
    if (t > EPSILON)
    {
        outIntersectionPoint = rayOrigin + rayVector * t;
        return true;
    }
    else
        return false;
}

bool RayIntersectsTriangleLimited(Point rayOrigin,
    float tmax,
    Vector rayVector,
    Point  v1,
    Point  v2,
    Point  v3,
    Point& outIntersectionPoint)
{
    const float EPSILON = 0.0000001;
    Vector edge1(v1, v2);
    Vector edge2(v1, v3);
    Vector h, s, q;
    float a, f, u, v;
    h = cross(rayVector, edge2);
    a = dot(edge1, h);
    if (a > -EPSILON && a < EPSILON)
        return false;

    f = 1.0 / a;
    s = rayOrigin - v1;
    u = f * (dot(s, h));
    if (u < 0.0 || u > 1.0)
        return false;
    q = cross(s, edge1);
    v = f * dot(rayVector, q);
    if (v < 0.0 || u + v > 1.0)
        return false;

    float t = f * dot(edge2, q);
    if (t > EPSILON && t < tmax)
    {
        outIntersectionPoint = rayOrigin + rayVector * t;
        return true;
    }
    else
        return false;
}

bool raycastSol(const Point& origine, const std::vector<vec3>& verticies, const std::vector<unsigned int>& indices, float& ySol)
{
    Point intersection;
    bool hit = false;
    float minDist = 1e9;

    Vector rayDir = Vector(0, -1, 0);

    for (size_t i = 0; i < verticies.size(); i += 3)
    {
        Point v1 = verticies[i];
        Point v2 = verticies[i + 1];
        Point v3 = verticies[i + 2];
        Point hitPos;
        if (RayIntersectsTriangleLimited(origine, 3, rayDir, v1, v2, v3, hitPos))
        {
            if (hitPos.y < origine.y)
            {
                float dist = origine.y - hitPos.y;
                if (dist < minDist)
                {
                    minDist = dist;
                    ySol = hitPos.y;
                    hit = true;
                }
            }
        }
    }

    return hit;
}

bool point_in_frustum(const Point& P, const Transform& view, const Transform& projection, const Transform& model)
{
    vec4 clip = projection(view(model(P)));

    if (clip.x < -1 || clip.x > 1) return false;
    if (clip.y < -1 || clip.y > 1) return false;
    if (clip.z < 0 || clip.z > 1) return false;

    return true;
}

struct Plane
{
public:
    Point point;
    Vector normal;
};

struct Plane2
{
public:
    vec4  point;
    vec4  normal;
};

struct AABB
{
public:
    vec3 min;
    float pad1;
    vec3 max;
    float pad2;
};

bool blockOutsideFrustum(const AABB& cube, const Plane frustumPlanes[6], const Transform& view, const Transform& projection, const Transform& model)
{
    Point min = cube.min;
    Point max = cube.max;
    for (int i = 0; i < 6; ++i) {
        int outsideCount = 0;
        for (int x = 0; x <= 1; ++x)
            for (int y = 0; y <= 1; ++y)
                for (int z = 0; z <= 1; ++z) {
                    Point v = Point(
                        x ? max.x : min.x,
                        y ? max.y : min.y,
                        z ? max.z : min.z
                    );
                    if (dot(frustumPlanes[i].normal, v - frustumPlanes[i].point) > 0)
                        outsideCount++;
                }
        if (outsideCount == 8) return true;
    }
    return false;
}

bool frustumOutsideCube(const AABB& cube, const Point frustumCorners[8])
{
    const Point& min = cube.min;
    const Point& max = cube.max;

    Plane cubePlanes[6] = {
        { Point(max.x, 0, 0), Vector(1,  0,  0) },
        { Point(min.x, 0, 0), Vector(-1,  0,  0) },
        { Point(0, max.y, 0), Vector(0,  1,  0) },
        { Point(0, min.y, 0), Vector(0, -1,  0) },
        { Point(0, 0, max.z), Vector(0,  0,  1) },
        { Point(0, 0, min.z), Vector(0,  0, -1) }
    };

    for (int i = 0; i < 6; ++i)
    {
        int outsideCount = 0;

        for (int c = 0; c < 8; ++c)
        {
            const Point& p = frustumCorners[c];
            if (dot(cubePlanes[i].normal,
                p - cubePlanes[i].point) > 0)
            {
                outsideCount++;
            }
        }

        if (outsideCount == 8)
            return true;
    }

    return false;
}


bool isBlockVisible(const AABB& cube, const Plane frustumPlanes[6], const Point frustumCorners[8], const Transform& view, const Transform& projection, const Transform& model)
{
    if (blockOutsideFrustum(cube, frustumPlanes, view, projection, model))
        return false;

    /*if (frustumOutsideCube(cube, frustumCorners))
        return false;*/

    return true;
}

bool isBlockVisibleSimple(const Point cubeMin, const Point cubeMax, const Transform& view, const Transform& projection, const Transform& model)
{
    for (int x = 0; x <= 1; ++x)
        for (int y = 0; y <= 1; ++y)
            for (int z = 0; z <= 1; ++z) {
                Point v = Point(
                    x ? cubeMax.x : cubeMin.x,
                    y ? cubeMax.y : cubeMin.y,
                    z ? cubeMax.z : cubeMin.z
                );
                if (point_in_frustum(v, view, projection, model))
                    return true;
            }
    return false;
}

unsigned int getIndiceCube(const Point& pos, const Point& pmin, const vec3& cell_size, const vec3& dim)
{
    int ix = std::min(int((pos.x - pmin.x) / cell_size.x), int(dim.x) - 1);
    int iy = std::min(int((pos.y - pmin.y) / cell_size.y), int(dim.y) - 1);
    int iz = std::min(int((pos.z - pmin.z) / cell_size.z), int(dim.z) - 1);
    return ix + iy * int(dim.x) + iz * int(dim.x) * int(dim.y);
};

void blockBound(const unsigned int i, Point& bmin, Point& bmax, const Point& pmin, const vec3& cell_size, const vec3& dim)
{
    int ix = i % int(dim.x);
    int iy = (i / int(dim.x)) % int(dim.y);
    int iz = i / (int(dim.x) * int(dim.y));

    bmin = Point(
        pmin.x + ix * cell_size.x,
        pmin.y + iy * cell_size.y,
        pmin.z + iz * cell_size.z
    );

    bmax = Point(
        bmin.x + cell_size.x,
        bmin.y + cell_size.y,
        bmin.z + cell_size.z
    );
};

void extractFrustum(const Transform& vp, Plane frustum[6], Point frustumCorners[8])
{
    Point n1 = Point(-1, -1, 0);
    Point n2 = Point(1, -1, 0);
    Point n3 = Point(-1, 1, 0);
    Point n4 = Point(1, 1, 0);
    Point f1 = Point(-1, -1, 1);
    Point f2 = Point(1, -1, 1);
    Point f3 = Point(-1, 1, 1);
    Point f4 = Point(1, 1, 1);

    Transform T = (vp).inverse();

    n1 = T(n1);
    frustumCorners[0] = n1;
    n2 = T(n2);
    frustumCorners[1] = n2;
    n3 = T(n3);
    frustumCorners[2] = n3;
    n4 = T(n4);
    frustumCorners[3] = n4;
    f1 = T(f1);
    frustumCorners[4] = f1;
    f2 = T(f2);
    frustumCorners[5] = f2;
    f3 = T(f3);
    frustumCorners[6] = f3;
    f4 = T(f4);
    frustumCorners[7] = f4;

    frustum[0].point = n1;
    frustum[0].normal = normalize(cross(f1 - n1, n2 - n1));

    frustum[1].point = n1;
    frustum[1].normal = normalize(cross(n3 - n1, f1 - n1));

    frustum[2].point = n1;
    frustum[2].normal = normalize(cross(n2 - n1, n3 - n1));

    frustum[3].point = f4;
    frustum[3].normal = normalize(cross(f3 - f4, n4 - f4));

    frustum[4].point = f4;
    frustum[4].normal = normalize(cross(n4 - f4, f2 - f4));

    frustum[5].point = f4;
    frustum[5].normal = normalize(cross(f2 - f4, f3 - f4));
}


//struct IndirectParam
//{
//    unsigned index_count;
//    unsigned instance_count;
//    unsigned first_index;
//    unsigned vertex_base;
//    unsigned instance_base;
//};

struct IndirectParam
{
    unsigned vertex_count;
    unsigned instance_count;
    unsigned first_vertex;
    unsigned first_instance;
};
struct RegionData
{
    unsigned first;
    unsigned count;
};

class TP : public AppTime
{
public:
    // constructeur : donner les dimensions de l'image, et eventuellement la version d'openGL.
    TP() : AppTime(1024, 640, 4, 3) {}

    struct Light {
        Point position;
        float intensity;
    };

    void commande()
    {
        //======================================== Commande de gestion de la camera ========================================
        bool key_r = key_state(SDLK_r);

        float radX = m_rotation.x * M_PI / 180.0f;
        float radY = -m_rotation.y * M_PI / 180.0f;

        // vecteur "avant" de la caméra
        float dirX = cos(radX) * sin(radY);
        float dirY = sin(radX);
        float dirZ = -cos(radX) * cos(radY);

        // vecteur "droite" de la caméra
        float rightX = cos(radY);
        float rightZ = sin(radY);

        float speed = 0.2;

        vec3 oldPos = m_position;

        if (key_r && !key_prev_r) {
            spect = !spect;
        }
        key_prev_r = key_r;

        if (key_state(SDLK_z)) {
            m_position.x += speed * dirX;
            if (spect) m_position.y += speed * dirY;
            m_position.z += speed * dirZ;
        }
        if (key_state(SDLK_s)) {
            m_position.x -= speed * dirX;
            if (spect) m_position.y -= speed * dirY;
            m_position.z -= speed * dirZ;
        }

        if (key_state(SDLK_q)) {
            m_position.x -= speed * rightX;
            m_position.z -= speed * rightZ;
        }
        if (key_state(SDLK_d)) {
            m_position.x += speed * rightX;
            m_position.z += speed * rightZ;
        }

        if (key_state(SDLK_p)) {
            float x, y, z;
            std::cout << "New pos:\nx: ";
            std::cin >> x;
            std::cout << "\ny: ";
            std::cin >> y;
            std::cout << "\nz: ";
            std::cin >> z;
            m_position = vec3(x, y, z);
        }

        float ySol;

        Point O = Inverse(view)(Point(0, 0, 0));
        if (!spect)
        {
            if (raycastSol(O, m_objet.positions(), m_objet.indices(), ySol))
                m_position.y = ySol + 2;
            else
                m_position.y -= .5;
        }

        if (key_state(SDLK_a))
            m_position.y += 0.25f;
        if (key_state(SDLK_e))
            m_position.y -= 0.25f;

        if (key_state(SDLK_LEFT))
            m_rotation.y = m_rotation.y + 4;
        if (key_state(SDLK_RIGHT))
            m_rotation.y = m_rotation.y - 4;

        if (key_state(SDLK_UP) && m_rotation.x < 85)
            m_rotation.x = m_rotation.x + 4;
        if (key_state(SDLK_DOWN) && m_rotation.x > -70)
            m_rotation.x = m_rotation.x + -4;

        view = (Translation(m_position) * (RotationY(m_rotation.y) * RotationX(m_rotation.x))).inverse();

        //======================================== Option d'affichage ========================================
        bool key_t = key_state(SDLK_t);
        bool key_f = key_state(SDLK_f);
        bool key_g = key_state(SDLK_g);

        if (key_t && !key_prev_t) {
            frusFreez = !frusFreez;
        }
        key_prev_t = key_t;

        if (key_f && !key_prev_f) {
            frustum_affich = !frustum_affich;
        }
        key_prev_f = key_f;

        if (key_g && !key_prev_g) {
            grille_affich = !grille_affich;
        }
        key_prev_g = key_g;
    }

    int init()
    {
        frusFreez = false;

        /* INIT LUMIERES */ {
            int l = 8;
            for (int i = -l; i < l; i++) {
                for (int y = -l; y < l; y++) {
                    Light l;
                    l.position = Point(i * 20, 50, y * 20);
                    l.intensity = 75.0;
                    lumieres.push_back(l);
                }
            }
        }

        /* PROGRAM LOAD */ {
            program = read_program("../data/shader3.glsl");
            programDeferred = read_program("../data/shaderDefered.glsl");
            programCompute = read_program("../data/shaderCompute.glsl");
            programDisplay = read_program("../data/shaderDisplay.glsl");
            programAccum = read_program("../data/shaderAccumulation.glsl");

            program_print_errors(program);
            program_print_errors(programDeferred);
            program_print_errors(programCompute);
            program_print_errors(programDisplay);
            program_print_errors(programAccum);
        }

        /* MESH LOAD AND MATTRIX */ {
            // charge un objet
            m_cube = read_mesh("../data/cube.obj");

             /*m_objet= read_mesh("../data/rungholt.obj");
             m_texture0= read_texture(0, "../data/rungholt-RGBA.png");*/

            m_objet = read_mesh("../data/house.obj");
            m_texture0 = read_texture(0, "../data/house-RGBA.png");

            view = Identity();
            m_position = vec3(0, 8, 0);
            m_rotation = vec2(0, 0);
            projection = Perspective(75, float(window_width()) / float(window_height()), 0.1, 300);
            model = Translation(0, 0, 0);
            prevCamera = m_position;
        }

        glGenSamplers(1, &samplerTexture);
        glSamplerParameteri(samplerTexture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glSamplerParameteri(samplerTexture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glSamplerParameteri(samplerTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glSamplerParameteri(samplerTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

        /* GL INIT */
// Etat OpenGL par défaut
        glClearColor(0.5f, 0.6f, 0.8f, 1.f);        // couleur de fond
        glClearDepth(1.f);                          // profondeur par défaut
        glDepthFunc(GL_LESS);                       // conserver l'intersection la plus proche
        glEnable(GL_DEPTH_TEST);

        w = window_width();
        h = window_height();

        // ------------------- TEXTURES -------------------
        depth = make_depth_texture(0, w, h, GL_DEPTH_COMPONENT24);
        color = make_vec3_texture(0, w, h, GL_RGBA8);
        normal = make_vec3_texture(0, w, h, GL_RGB8_SNORM);

        // Textures pour accumulation
        historyColor = make_texture(0, w, h, GL_RGBA8);
        historyColorNext = make_texture(0, w, h, GL_RGBA8);
        currentColor = make_texture(0, w, h, GL_RGBA8);

        // Textures pour améliorer l'accumulation
        reprojectTex = make_vec2_texture(0, w, h, GL_RG16F);

        // ------------------- GBUFFER FBO -------------------
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebuffer);

        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, normal, 0);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);

        // associer les sorties du fragment shader aux textures du FBO
        GLenum gBuffers[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
        glDrawBuffers(3, gBuffers);

        if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            printf("ERREUR : GBuffer incomplet\n");

        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

        // VAO pour fullscreen quad
        glGenVertexArrays(1, &fullscreen_vao);

        // ------------------- DST FBO (écriture deferred) -------------------
        glGenFramebuffers(1, &dst_fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst_fbo);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, currentColor, 0);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, reprojectTex, 0);


        GLenum singleBuf[] = { GL_COLOR_ATTACHMENT0,  GL_COLOR_ATTACHMENT1};
        glDrawBuffers(2, singleBuf);

        if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            printf("ERREUR : dst_fbo incomplet\n");

        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

        // ------------------- HISTORY FBO (accumulation) -------------------
        glGenFramebuffers(1, &historyFBO);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, historyFBO);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, historyColorNext, 0);
        glDrawBuffers(1, singleBuf);

        if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            printf("ERREUR : historyFBO incomplet\n");

        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

        // ------------------- HISTORY FBO (Display) -------------------
        glGenFramebuffers(1, &historyCopyFBO);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, historyCopyFBO);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, historyColor, 0);

        //glDrawBuffers(1, singleBuf);

        if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            printf("ERREUR : historyCopyFBO incomplet\n");

        glBindFramebuffer(GL_FRAMEBUFFER, 0);


        /*GRID INIT*/
        m_objet.bounds(pmin, pmax);

        int nx = 12, ny = 6, nz = 12;   //Découpage de la grille
        int nbBoxes = nx * ny * nz;
        dim = vec3(nx, ny, nz);

        cell_size = (Point(pmax) - Point(pmin));

        cell_size.x /= float(nx);
        cell_size.y /= float(ny);
        cell_size.z /= float(nz);

        std::vector<unsigned int> triangle_block_ids(m_objet.triangle_count());
        for (int i = 0; i < m_objet.triangle_count(); i++) {
            TriangleData tri = m_objet.triangle(i);
            Point center = (Point(tri.a) + Point(tri.b) + Point(tri.c)) / 3.0f;
            triangle_block_ids[i] = getIndiceCube(center, pmin, cell_size, dim);
        }

        blocks = m_objet.groups(triangle_block_ids);

        anglobs = new AABB[nbBoxes];
        for (int i = 0; i < nbBoxes; i++) {
            Point bmin, bmax;
            blockBound(i, bmin, bmax, pmin, cell_size, dim);
            anglobs[i].min = bmin;
            anglobs[i].max = bmax;
        }

        // Créer le buffer OpenGL
        glGenBuffers(1, &AABBBuffer);

        // Sélectionner le buffer comme storage buffer n°0
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, AABBBuffer);

        // Dimensionner le buffer et l'initialiser
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, AABBBuffer);
        glBufferData(
            GL_SHADER_STORAGE_BUFFER,
            nbBoxes * sizeof(AABB),
            anglobs,
            GL_STATIC_DRAW
        );

        glGenBuffers(1, &isVisibleBuffer);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, isVisibleBuffer);
        glBufferData(
            GL_SHADER_STORAGE_BUFFER,
            sizeof(unsigned int) + nbBoxes * sizeof(unsigned int),
            nullptr,
            GL_DYNAMIC_DRAW
        );
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, isVisibleBuffer);

		// Indirect buffer pour le draw indirect
        glGenBuffers(1, &indirectBuffer);
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, indirectBuffer);
        glBufferData(GL_DRAW_INDIRECT_BUFFER,
            nbBoxes * sizeof(IndirectParam),
            nullptr,
            GL_DYNAMIC_DRAW);

		//Buffer pour le nombre de cubes visibles
        glGenBuffers(1, &indirectCountBuffer);
        glBindBuffer(GL_PARAMETER_BUFFER_ARB, indirectCountBuffer);
        glBufferData(GL_PARAMETER_BUFFER_ARB,
            sizeof(GLuint),
            nullptr,
            GL_DYNAMIC_DRAW);

		//Buffer pour les régions de triangles
        regions.resize(nbBoxes);

        for (int i = 0; i < nbBoxes; ++i)
        {
            regions[i].first = 0;
            regions[i].count = 0;
        }

        // remplir seulement les blocs existants
        for (size_t i = 0; i < blocks.size(); ++i)
        {
            unsigned blockId = blocks[i].index;  // ⚠️ très important
            regions[blockId].first = (unsigned)blocks[i].first;
            regions[blockId].count = (unsigned)blocks[i].n;
        }
        
        glGenBuffers(1, &regionBuffer);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, regionBuffer);
        glBufferData(GL_SHADER_STORAGE_BUFFER,
            regions.size() * sizeof(RegionData),
            regions.data(),
            GL_STATIC_DRAW);

        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, regionBuffer);

		printf("/////////////////  INIT OBJVAO  /////////////////\n");
		objVAO = m_objet.create_buffers(true, true, false, false);
		objVAO == 0 ? printf("Erreur lors de la création du VAO de l'objet\n") : printf("VAO de l'objet cree avec succes\n");
        printf("//////////////// FIN INIT OBJVAO  ///////////////\n");

        Mesh frustumWire = Mesh(GL_LINES); //Mesh des arêtes du frustum


        cubeWire = Mesh(GL_LINES); //Mesh des arêtes de la grille
        cubeWire.color(White());
        for (size_t i = 0; i < nbBoxes; ++i) {
            Point bmin = anglobs[i].min;
            Point bmax = anglobs[i].max;

            cubeWire.vertex(Point(bmin.x, bmin.y, bmin.z)); cubeWire.vertex(Point(bmax.x, bmin.y, bmin.z));
            cubeWire.vertex(Point(bmin.x, bmin.y, bmin.z)); cubeWire.vertex(Point(bmin.x, bmax.y, bmin.z));
            cubeWire.vertex(Point(bmin.x, bmin.y, bmin.z)); cubeWire.vertex(Point(bmin.x, bmin.y, bmax.z));

            cubeWire.vertex(Point(bmax.x, bmax.y, bmax.z)); cubeWire.vertex(Point(bmin.x, bmax.y, bmax.z));
            cubeWire.vertex(Point(bmax.x, bmax.y, bmax.z)); cubeWire.vertex(Point(bmax.x, bmin.y, bmax.z));
            cubeWire.vertex(Point(bmax.x, bmax.y, bmax.z)); cubeWire.vertex(Point(bmax.x, bmax.y, bmin.z));

            cubeWire.vertex(Point(bmin.x, bmax.y, bmin.z)); cubeWire.vertex(Point(bmin.x, bmax.y, bmax.z));
            cubeWire.vertex(Point(bmin.x, bmax.y, bmin.z)); cubeWire.vertex(Point(bmax.x, bmax.y, bmin.z));

            cubeWire.vertex(Point(bmin.x, bmin.y, bmax.z)); cubeWire.vertex(Point(bmax.x, bmin.y, bmax.z));
            cubeWire.vertex(Point(bmin.x, bmin.y, bmax.z)); cubeWire.vertex(Point(bmin.x, bmax.y, bmax.z));

        }

        prevView = view;
        prevProjection = projection;

        return 0;   // pas d'erreur, sinon renvoyer -1
    }

    // destruction des objets de l'application
    int quit()
    {
        m_objet.release();
        m_repere.release();
        m_cube.release();
        cubeWire.release();
        frustumWire.release();
        return 0;   // pas d'erreur
    }

    bool key_prev_t = false;
    bool key_prev_f = false;
    bool key_prev_g = false;
    bool key_prev_r = false;

    // dessiner une nouvelle image
    int render()
    {
        // TAA VALEUR MAJ
        int start = (taaFrame * LIGHTS_PER_FRAME) % lumieres.size();
        int count = LIGHTS_PER_FRAME;
        int maxAccumulation = lumieres.size() / LIGHTS_PER_FRAME;


		// test de reset de l'accumulation
        if (key_state(SDLK_j)) {
            accumulationCount = 1;
            taaFrame = 0;

            float zero[4] = { 0,0,0,0 };
            glClearTexImage(historyColor, 0, GL_RGBA, GL_FLOAT, zero);
        }

        commande();

        // ================= JITTER TAA =================
        float jitterX = ((rand() / (float(RAND_MAX))) - .5f)*4;
        float jitterY = ((rand() / (float(RAND_MAX))) - .5f)*4;

        Transform jitter = Translation(
            jitterX / float(w),
            jitterY / float(h),
            0.0f
        );

        Transform projectionJittered = jitter * projection;

        if (!frusFreez) view2 = view;

        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebuffer);
        glViewport(0, 0, w, h);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if(key_state(SDLK_l)){
            for (int i = 0; i < lumieres.size(); i++) {
                //lumieres[i].position.x += 0.5;
                //if (lumieres[i].position.x > 300.0) lumieres[i].position.x = -200;
                draw(m_cube, Translation(vec3(lumieres[i].position)), view, projectionJittered);
            }
        }

        Transform mvp = projectionJittered * view * model;

        if (!frusFreez) {
            extractFrustum(projectionJittered * view2, frustum, frustumCorners);
            for (int i = 0; i < 6; ++i) {
                frustum2[i].point = vec4(frustum[i].point.x, frustum[i].point.y, frustum[i].point.z, 0.0f);
                frustum2[i].normal = vec4(frustum[i].normal.x, frustum[i].normal.y, frustum[i].normal.z, 0.0f);
            }

            glGenBuffers(1, &FrustumBuffer);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, FrustumBuffer);
            glBufferData(
                GL_SHADER_STORAGE_BUFFER,
                6 * sizeof(Plane2),
                frustum2,
                GL_DYNAMIC_DRAW
            );
            glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, FrustumBuffer);
        }

        // compute shader
        glUseProgram(programCompute);

        // reset du compteur
        unsigned int zero = 0;
        glBindBuffer(GL_PARAMETER_BUFFER_ARB, indirectCountBuffer);
        glBufferSubData(GL_PARAMETER_BUFFER_ARB, 0, sizeof(GLuint), &zero);

        GLuint nbBoxes = dim.x * dim.y * dim.z;
        GLuint groups = (nbBoxes + 63) / 64;

        // uniforms
        program_uniform(programCompute, "numBoxes", (unsigned int)(dim.x * dim.y * dim.z));

        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, indirectBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, indirectCountBuffer);

        // dispatch
        glDispatchCompute(groups, 1, 1);


        // synchronisation GPU
        glMemoryBarrier(GL_COMMAND_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT);


        glUseProgram(program);

		glBindVertexArray(objVAO);

        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, indirectBuffer);
        glBindBuffer(GL_PARAMETER_BUFFER_ARB, indirectCountBuffer);

        program_uniform(program, "modelMatrix", model);
        program_uniform(program, "mvpMatrix", mvp);

        program_use_texture(program, "texture0", 0, m_texture0, samplerTexture);

        glMultiDrawArraysIndirectCountARB(
            GL_TRIANGLES,   // mode
            0,              // offset dans indirectBuffer
            0,              // offset du compteur dans indirectCountBuffer
            nbBoxes,        // max draw commands
            0               // stride (0 = packed)
        );


        /* PASSE DEFFERED */ {
            
            // 1. Deferred pass -> écrire dans currentColor
            glUseProgram(programDeferred);
            //glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst_fbo);

            glViewport(0, 0, w, h);

            GLenum attachments[] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
            glDrawBuffers(2, attachments);

            program_uniform(programDeferred, "gColor", 0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, color);

            program_uniform(programDeferred, "gNormal", 1);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, normal);

            program_uniform(programDeferred, "gDepth", 2);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, depth);

            program_uniform(programDeferred, "lightOffset", start);
            program_uniform(programDeferred, "lightCount", count);

            program_uniform(programDeferred, "invProjection", Inverse(projection));
            program_uniform(programDeferred, "invView", Inverse(view));

            program_uniform(programDeferred, "prevView", prevView);
            program_uniform(programDeferred, "prevProjection", prevProjection);
            program_uniform(programDeferred, "viewport", Viewport(w, h));


            for (int i = 0; i < lumieres.size(); i++) {
                std::string base = "lights[" + std::to_string(i) + "]";
                program_uniform(programDeferred, (base + ".position").c_str(), lumieres[i].position);
                program_uniform(programDeferred, (base + ".intensity").c_str(), lumieres[i].intensity);
            }

            // dessiner fullscreen quad (shaderDeferred)
            glBindVertexArray(fullscreen_vao);
            glDrawArrays(GL_TRIANGLES, 0, 3);

            // 2. Accumulation pass -> écrire dans historyColorNext

            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, historyFBO);

            float cameraSpeed = length(Vector(m_position) - Vector(prevCamera));
            prevCamera = m_position;
            
            glUseProgram(programAccum); // shader accumulation
            program_uniform(programAccum, "cameraSpeed", cameraSpeed);
            program_uniform(programAccum, "nbAccumulation", accumulationCount);
            program_uniform(programAccum, "histTex", 0);
            glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, historyColor);
            program_uniform(programAccum, "currentTex", 1);
            glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, currentColor);
            program_uniform(programAccum, "reprojectionTex", 2);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, reprojectTex);

            glBindVertexArray(fullscreen_vao);
            glDrawArrays(GL_TRIANGLES, 0, 3);

        }

        // 3. swap
        glBindFramebuffer(GL_READ_FRAMEBUFFER, historyFBO);      // contient historyColorNext
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, historyCopyFBO);  // contient historyColor

        glBlitFramebuffer(
            0, 0, w, h,
            0, 0, w, h,
            GL_COLOR_BUFFER_BIT,
            GL_NEAREST
        );

        accumulationCount++;
        if (accumulationCount > 16)
            accumulationCount = 16;

        // ================= AFFICHAGE FINAL =================
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glViewport(0, 0, w, h);
        glDisable(GL_DEPTH_TEST);

        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(programDisplay);

        // Image i
        program_uniform(programDisplay, "tex", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, historyColor);

        program_uniform(programDisplay, "gColor", 1);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, color);

        glBindVertexArray(fullscreen_vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glEnable(GL_DEPTH_TEST);

        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst_fbo);
        glViewport(0, 0, w, h);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);

        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, historyFBO);
        glViewport(0, 0, w, h);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);

        taaFrame++;

		//std::cout << "Frame: " << taaFrame << ", visible blocks: " << visibleCount << "/" << nbBoxes << "accumulation count: " << accumulationCount << "/" << maxAccumulation << "\n";
		//int tmp;
        //std::cin >> tmp;
        
        prevView = view;
        prevProjection = projection;

        /*===================================== Affichage pour debugage =====================================*/ {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, w, h);

            if (frustum_affich) {
                frustumWire = Mesh(GL_LINES);
                frustumWire.color(Yellow());
                Point n1 = Point(-1, -1, 0);
                Point n2 = Point(1, -1, 0);
                Point n3 = Point(-1, 1, 0);
                Point n4 = Point(1, 1, 0);
                Point f1 = Point(-1, -1, .994f);
                Point f2 = Point(1, -1, .994f);
                Point f3 = Point(-1, 1, .994f);
                Point f4 = Point(1, 1, .994f);

                Transform T = (projection * view2).inverse();

                n1 = T(n1);
                n2 = T(n2);
                n3 = T(n3);
                n4 = T(n4);
                f1 = T(f1);
                f2 = T(f2);
                f3 = T(f3);
                f4 = T(f4);

                frustumWire.vertex(n1); frustumWire.vertex(n2);
                frustumWire.vertex(n1); frustumWire.vertex(n3);
                frustumWire.vertex(n4); frustumWire.vertex(n2);
                frustumWire.vertex(n4); frustumWire.vertex(n3);

                frustumWire.vertex(f1); frustumWire.vertex(f2);
                frustumWire.vertex(f1); frustumWire.vertex(f3);
                frustumWire.vertex(f4); frustumWire.vertex(f2);
                frustumWire.vertex(f4); frustumWire.vertex(f3);

                frustumWire.vertex(f1); frustumWire.vertex(n1);
                frustumWire.vertex(f2); frustumWire.vertex(n2);
                frustumWire.vertex(f3); frustumWire.vertex(n3);
                frustumWire.vertex(f4); frustumWire.vertex(n4);

                glDisable(GL_DEPTH_TEST);

                glUseProgram(program);
                draw(frustumWire, Translation(vec3(0, 0, 0)), view, projection);

                glEnable(GL_DEPTH_TEST);
            }

            if (grille_affich) {
                glDisable(GL_DEPTH_TEST);
                glUseProgram(program);

                draw(cubeWire, Identity(), view, projection);

                glEnable(GL_DEPTH_TEST);
            }
        }
        return 1;
    }

protected:
    Mesh m_objet;
    Point pmin, pmax;

    Mesh m_cube;
    Mesh m_repere;

    Mesh cubeWire;
    Mesh frustumWire;

    GLuint m_texture0;

    GLuint program;
    GLuint programDeferred;
    GLuint programCompute;
    GLuint programDisplay;
    GLuint programAccum;
    
    GLuint samplerTexture;

    Transform view;
    Transform view2;
    Transform projection;
    Transform model;

    vec3 m_position;
    vec2 m_rotation;

    bool spect = true;
    bool grille_affich = false;
    bool frustum_affich = false;
    bool frusFreez;

    std::vector<Light> lumieres;

    int w, h;

    GLuint framebuffer;
    GLuint depth;
    GLuint color;
    GLuint normal;
    GLuint fullscreen_vao;
    GLuint reprojectTex;

	GLuint objVAO;
    
    // TAA
    GLuint historyColor;
    GLuint historyColorNext;
    GLuint currentColor;
    GLuint src_fbo;
    GLuint dst_fbo;
    GLuint historyFBO;
	GLuint historyCopyFBO;
    
    const int LIGHTS_PER_FRAME = 32;
    int taaFrame = 0;

    std::vector<TriangleGroup> blocks;
    std::vector<RegionData> regions;
    AABB* anglobs;

    vec3 dim;
    Vector cell_size;
    Plane frustum[6];
    Plane2 frustum2[6];
    Point frustumCorners[8];

    GLuint AABBBuffer;
    GLuint FrustumBuffer;
    GLuint isVisibleBuffer;
    int accumulationCount = 1;

    GLuint indirectBuffer;
    GLuint indirectCountBuffer;
    GLuint regionBuffer;

    Transform prevView;
    Transform prevProjection;
    vec3 prevCamera;
};


int main(int argc, char** argv)
{
    // il ne reste plus qu'a creer un objet application et la lancer 
    TP tp;
    tp.run();

    return 0;
}
