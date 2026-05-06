// ============================================================
//  OpenGL 2D & 3D Demo — Tugas Grafika Komputer
//  - 2D : Bintang 5 sudut berwarna gradasi
//  - 3D : Kubus warna-warni berputar
//  Tanpa dependency GLM (matrix dihitung manual)
// ============================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>

// ----------------------------------------------------------
//  Mini math library (pengganti GLM)
// ----------------------------------------------------------
#define PI 3.14159265358979323846f

struct Vec3 { float x, y, z; };
struct Mat4 { float m[16]; }; // column-major

static Mat4 mat4Identity() {
    Mat4 r = {};
    r.m[0]=1; r.m[5]=1; r.m[10]=1; r.m[15]=1;
    return r;
}

static Mat4 mat4Mul(const Mat4& a, const Mat4& b) {
    Mat4 r = {};
    for (int col = 0; col < 4; col++)
        for (int row = 0; row < 4; row++)
            for (int k = 0; k < 4; k++)
                r.m[col*4+row] += a.m[k*4+row] * b.m[col*4+k];
    return r;
}

static Mat4 mat4Perspective(float fovY, float aspect, float near_, float far_) {
    float f = 1.0f / tanf(fovY / 2.0f);
    Mat4 r = {};
    r.m[0]  =  f / aspect;
    r.m[5]  =  f;
    r.m[10] =  (far_ + near_) / (near_ - far_);
    r.m[11] = -1.0f;
    r.m[14] =  (2.0f * far_ * near_) / (near_ - far_);
    return r;
}

static Mat4 mat4LookAt(Vec3 eye, Vec3 center, Vec3 up) {
    Vec3 f = { center.x-eye.x, center.y-eye.y, center.z-eye.z };
    float fl = sqrtf(f.x*f.x+f.y*f.y+f.z*f.z);
    f = {f.x/fl, f.y/fl, f.z/fl};

    Vec3 s = { f.y*up.z - f.z*up.y, f.z*up.x - f.x*up.z, f.x*up.y - f.y*up.x };
    float sl = sqrtf(s.x*s.x+s.y*s.y+s.z*s.z);
    s = {s.x/sl, s.y/sl, s.z/sl};

    Vec3 u = { s.y*f.z - s.z*f.y, s.z*f.x - s.x*f.z, s.x*f.y - s.y*f.x };

    Mat4 r = mat4Identity();
    r.m[0]=s.x; r.m[4]=s.y; r.m[8]=s.z;
    r.m[1]=u.x; r.m[5]=u.y; r.m[9]=u.z;
    r.m[2]=-f.x; r.m[6]=-f.y; r.m[10]=-f.z;
    r.m[12]=-(s.x*eye.x+s.y*eye.y+s.z*eye.z);
    r.m[13]=-(u.x*eye.x+u.y*eye.y+u.z*eye.z);
    r.m[14]= (f.x*eye.x+f.y*eye.y+f.z*eye.z);
    return r;
}

static Mat4 mat4Rotate(float angle, Vec3 axis) {
    float c = cosf(angle), s = sinf(angle), t = 1-c;
    float x=axis.x, y=axis.y, z=axis.z;
    float l = sqrtf(x*x+y*y+z*z);
    x/=l; y/=l; z/=l;
    Mat4 r = mat4Identity();
    r.m[0]=t*x*x+c;   r.m[4]=t*x*y-s*z; r.m[8] =t*x*z+s*y;
    r.m[1]=t*x*y+s*z; r.m[5]=t*y*y+c;   r.m[9] =t*y*z-s*x;
    r.m[2]=t*x*z-s*y; r.m[6]=t*y*z+s*x; r.m[10]=t*z*z+c;
    return r;
}

// ----------------------------------------------------------
//  Shader helpers
// ----------------------------------------------------------
static GLuint compileShader(const char* src, GLenum type) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    int ok; char log[512];
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(sh,512,nullptr,log); std::cerr<<"Shader err: "<<log<<"\n"; }
    return sh;
}

static GLuint createProgram(const char* vs, const char* fs) {
    GLuint v=compileShader(vs,GL_VERTEX_SHADER);
    GLuint f=compileShader(fs,GL_FRAGMENT_SHADER);
    GLuint p=glCreateProgram();
    glAttachShader(p,v); glAttachShader(p,f);
    glLinkProgram(p);
    int ok; char log[512];
    glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if (!ok){ glGetProgramInfoLog(p,512,nullptr,log); std::cerr<<"Link err: "<<log<<"\n"; }
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

// ----------------------------------------------------------
//  Shader sumber
// ----------------------------------------------------------

// === 2D Shader (with per-vertex color) ===
const char* VS2D = R"glsl(
    #version 330 core
    layout(location=0) in vec2 aPos;
    layout(location=1) in vec3 aColor;
    out vec3 vColor;
    void main(){
        gl_Position = vec4(aPos, 0.0, 1.0);
        vColor = aColor;
    }
)glsl";

const char* FS2D = R"glsl(
    #version 330 core
    in  vec3 vColor;
    out vec4 FragColor;
    void main(){ FragColor = vec4(vColor, 1.0); }
)glsl";

// === 3D Shader (with per-vertex color + MVP) ===
const char* VS3D = R"glsl(
    #version 330 core
    layout(location=0) in vec3 aPos;
    layout(location=1) in vec3 aColor;
    uniform mat4 MVP;
    out vec3 vColor;
    void main(){
        gl_Position = MVP * vec4(aPos, 1.0);
        vColor = aColor;
    }
)glsl";

const char* FS3D = R"glsl(
    #version 330 core
    in  vec3 vColor;
    out vec4 FragColor;
    void main(){ FragColor = vec4(vColor, 1.0); }
)glsl";

// ----------------------------------------------------------
//  Buat vertex bintang 5 sudut
//  Menghasilkan triangle fan (titik pusat + tepi)
// ----------------------------------------------------------
static void buildStar(float* buf, int& vCount,
                      float cx, float cy,
                      float outerR, float innerR, int points)
{
    // setiap titik sudut: outer & inner bergantian
    // total segitiga = points * 2
    vCount = 0;
    auto push = [&](float x, float y, float r, float g, float b){
        buf[vCount*5+0] = x;
        buf[vCount*5+1] = y;
        buf[vCount*5+2] = r;
        buf[vCount*5+3] = g;
        buf[vCount*5+4] = b;
        vCount++;
    };

    for (int i = 0; i < points * 2; i++) {
        float angle0 = (float)i       / (points*2) * 2*PI - PI/2;
        float angle1 = (float)(i+1)   / (points*2) * 2*PI - PI/2;
        float r0 = (i%2==0) ? outerR : innerR;
        float r1 = ((i+1)%2==0) ? outerR : innerR;

        // center
        push(cx, cy,  1.0f, 0.85f, 0.0f);
        // two edge points
        float x0 = cx + r0 * cosf(angle0);
        float y0 = cy + r0 * sinf(angle0);
        float x1 = cx + r1 * cosf(angle1);
        float y1 = cy + r1 * sinf(angle1);

        // Color: outer = gold, inner = orange
        float c0 = (i%2==0) ? 1.0f : 0.9f;
        float g0 = (i%2==0) ? 0.8f : 0.4f;
        float c1 = ((i+1)%2==0) ? 1.0f : 0.9f;
        float g1 = ((i+1)%2==0) ? 0.8f : 0.4f;

        push(x0, y0, c0, g0, 0.0f);
        push(x1, y1, c1, g1, 0.0f);
    }
}

// ----------------------------------------------------------
//  Data kubus (6 sisi × 2 segitiga × 3 vertex = 36 vertex)
//  Format: x y z  r g b
// ----------------------------------------------------------
static const float cubeVerts[] = {
    // Sisi DEPAN   (biru terang)
    -0.5f,-0.5f, 0.5f,  0.2f,0.6f,1.0f,
     0.5f,-0.5f, 0.5f,  0.2f,0.6f,1.0f,
     0.5f, 0.5f, 0.5f,  0.4f,0.8f,1.0f,
    -0.5f,-0.5f, 0.5f,  0.2f,0.6f,1.0f,
     0.5f, 0.5f, 0.5f,  0.4f,0.8f,1.0f,
    -0.5f, 0.5f, 0.5f,  0.4f,0.8f,1.0f,
    // Sisi BELAKANG (merah)
    -0.5f,-0.5f,-0.5f,  1.0f,0.2f,0.2f,
     0.5f, 0.5f,-0.5f,  1.0f,0.4f,0.4f,
     0.5f,-0.5f,-0.5f,  1.0f,0.2f,0.2f,
    -0.5f,-0.5f,-0.5f,  1.0f,0.2f,0.2f,
    -0.5f, 0.5f,-0.5f,  1.0f,0.4f,0.4f,
     0.5f, 0.5f,-0.5f,  1.0f,0.4f,0.4f,
    // Sisi KIRI    (hijau)
    -0.5f, 0.5f, 0.5f,  0.2f,1.0f,0.4f,
    -0.5f, 0.5f,-0.5f,  0.2f,1.0f,0.4f,
    -0.5f,-0.5f,-0.5f,  0.1f,0.7f,0.2f,
    -0.5f,-0.5f,-0.5f,  0.1f,0.7f,0.2f,
    -0.5f,-0.5f, 0.5f,  0.1f,0.7f,0.2f,
    -0.5f, 0.5f, 0.5f,  0.2f,1.0f,0.4f,
    // Sisi KANAN   (kuning)
     0.5f, 0.5f, 0.5f,  1.0f,0.9f,0.2f,
     0.5f,-0.5f,-0.5f,  1.0f,0.7f,0.1f,
     0.5f, 0.5f,-0.5f,  1.0f,0.9f,0.2f,
     0.5f,-0.5f,-0.5f,  1.0f,0.7f,0.1f,
     0.5f, 0.5f, 0.5f,  1.0f,0.9f,0.2f,
     0.5f,-0.5f, 0.5f,  1.0f,0.7f,0.1f,
    // Sisi BAWAH   (magenta)
    -0.5f,-0.5f,-0.5f,  1.0f,0.2f,1.0f,
     0.5f,-0.5f,-0.5f,  1.0f,0.2f,1.0f,
     0.5f,-0.5f, 0.5f,  0.8f,0.1f,0.8f,
     0.5f,-0.5f, 0.5f,  0.8f,0.1f,0.8f,
    -0.5f,-0.5f, 0.5f,  0.8f,0.1f,0.8f,
    -0.5f,-0.5f,-0.5f,  1.0f,0.2f,1.0f,
    // Sisi ATAS    (cyan)
    -0.5f, 0.5f,-0.5f,  0.2f,1.0f,1.0f,
     0.5f, 0.5f, 0.5f,  0.2f,1.0f,1.0f,
     0.5f, 0.5f,-0.5f,  0.1f,0.8f,0.8f,
     0.5f, 0.5f, 0.5f,  0.2f,1.0f,1.0f,
    -0.5f, 0.5f,-0.5f,  0.2f,1.0f,1.0f,
    -0.5f, 0.5f, 0.5f,  0.1f,0.8f,0.8f,
};

// ----------------------------------------------------------
//  main
// ----------------------------------------------------------
int main() {
    std::cout << "=== OpenGL 2D & 3D Demo ===\n";
    std::cout << "Tekan 1 : tampilkan 2D saja\n";
    std::cout << "Tekan 2 : tampilkan 3D saja\n";
    std::cout << "Tekan 3 : tampilkan keduanya (default)\n";
    std::cout << "Tekan ESC / tutup jendela untuk keluar\n\n";

    if (!glfwInit()) { std::cerr << "GLFW init gagal\n"; return -1; }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    const int W = 1200, H = 700;
    GLFWwindow* win = glfwCreateWindow(W, H, "OpenGL — 2D Bintang & 3D Kubus | Tekan 1/2/3", NULL, NULL);
    if (!win) { std::cerr << "Window gagal\n"; glfwTerminate(); return -1; }

    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);

    if (!gladLoadGL()) { std::cerr << "GLAD gagal\n"; return -1; }

    std::cout << "OpenGL " << glGetString(GL_VERSION) << "\n";

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.05f, 0.12f, 1.0f); // latar gelap biru tua

    // ---- Build 2D star geometry ----
    const int MAX_STAR_V = 300;
    float starBuf[MAX_STAR_V * 5]; // x y r g b
    int   starVCount = 0;
    buildStar(starBuf, starVCount, 0.0f, 0.0f, 0.75f, 0.32f, 5);

    GLuint VAO2D, VBO2D;
    glGenVertexArrays(1, &VAO2D);
    glGenBuffers(1, &VBO2D);
    glBindVertexArray(VAO2D);
    glBindBuffer(GL_ARRAY_BUFFER, VBO2D);
    glBufferData(GL_ARRAY_BUFFER, starVCount*5*sizeof(float), starBuf, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(2*sizeof(float)));
    glEnableVertexAttribArray(1);

    GLuint prog2D = createProgram(VS2D, FS2D);

    // ---- Build 3D cube geometry ----
    GLuint VAO3D, VBO3D;
    glGenVertexArrays(1, &VAO3D);
    glGenBuffers(1, &VBO3D);
    glBindVertexArray(VAO3D);
    glBindBuffer(GL_ARRAY_BUFFER, VBO3D);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVerts), cubeVerts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6*sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);

    GLuint prog3D = createProgram(VS3D, FS3D);
    GLint  mvpLoc = glGetUniformLocation(prog3D, "MVP");

    // ---- State ----
    int  mode = 3; // 1=2D, 2=3D, 3=keduanya
    bool key1P=false, key2P=false, key3P=false;
    float angle = 0.0f;

    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();

        // ---- key debounce ----
        bool k1 = glfwGetKey(win,GLFW_KEY_1)==GLFW_PRESS;
        bool k2 = glfwGetKey(win,GLFW_KEY_2)==GLFW_PRESS;
        bool k3 = glfwGetKey(win,GLFW_KEY_3)==GLFW_PRESS;
        if (k1 && !key1P) { mode=1; std::cout<<"Mode: 2D\n"; }
        if (k2 && !key2P) { mode=2; std::cout<<"Mode: 3D\n"; }
        if (k3 && !key3P) { mode=3; std::cout<<"Mode: Keduanya\n"; }
        key1P=k1; key2P=k2; key3P=k3;
        if (glfwGetKey(win,GLFW_KEY_ESCAPE)==GLFW_PRESS) break;

        angle += 0.008f;
        if (angle > 2*PI) angle -= 2*PI;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // ---- 2D Bintang ----
        if (mode==1 || mode==3) {
            int vpW = (mode==3) ? W/2 : W;
            glViewport(0, 0, vpW, H);
            glDisable(GL_DEPTH_TEST);
            glUseProgram(prog2D);
            glBindVertexArray(VAO2D);
            glDrawArrays(GL_TRIANGLES, 0, starVCount);
            glEnable(GL_DEPTH_TEST);
        }

        // ---- 3D Kubus ----
        if (mode==2 || mode==3) {
            int vpX = (mode==3) ? W/2 : 0;
            int vpW = (mode==3) ? W/2 : W;
            glViewport(vpX, 0, vpW, H);

            float aspect = (float)vpW / H;
            Mat4 proj  = mat4Perspective(PI/4.0f, aspect, 0.1f, 100.0f);
            Mat4 view  = mat4LookAt({2.5f,2.0f,3.0f}, {0,0,0}, {0,1,0});
            Mat4 model = mat4Rotate(angle,        {1,1,0});
            Mat4 model2= mat4Rotate(angle*0.7f,   {0,1,0.5f});
            Mat4 m     = mat4Mul(mat4Mul(proj, view), mat4Mul(model, model2));

            glUseProgram(prog3D);
            glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, m.m);
            glBindVertexArray(VAO3D);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glfwSwapBuffers(win);
    }

    // Cleanup
    glDeleteVertexArrays(1,&VAO2D); glDeleteBuffers(1,&VBO2D);
    glDeleteVertexArrays(1,&VAO3D); glDeleteBuffers(1,&VBO3D);
    glDeleteProgram(prog2D); glDeleteProgram(prog3D);
    glfwDestroyWindow(win);
    glfwTerminate();
    std::cout << "Program selesai.\n";
    return 0;
}