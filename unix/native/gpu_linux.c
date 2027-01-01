/* Linux OpenGL path for the Windows liquid shader in blood.vert and blood.frag. */
#define _GNU_SOURCE
#include "host.h"
#include <EGL/egl.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_RGBA8 0x8058
#endif
#ifndef GL_R32F
#define GL_R32F 0x822E
#endif
#ifndef GL_RGBA32F
#define GL_RGBA32F 0x8814
#endif

typedef GLuint (*CreateShaderFn)(GLenum);
typedef void (*ShaderSourceFn)(GLuint, GLsizei, const char **, const GLint *);
typedef void (*CompileShaderFn)(GLuint);
typedef void (*GetShaderivFn)(GLuint, GLenum, GLint *);
typedef void (*GetShaderInfoLogFn)(GLuint, GLsizei, GLsizei *, char *);
typedef GLuint (*CreateProgramFn)(void);
typedef void (*AttachShaderFn)(GLuint, GLuint);
typedef void (*LinkProgramFn)(GLuint);
typedef void (*GetProgramivFn)(GLuint, GLenum, GLint *);
typedef void (*GetProgramInfoLogFn)(GLuint, GLsizei, GLsizei *, char *);
typedef void (*UseProgramFn)(GLuint);
typedef GLint (*GetUniformLocationFn)(GLuint, const char *);
typedef void (*Uniform1fFn)(GLint, GLfloat);
typedef void (*Uniform2fFn)(GLint, GLfloat, GLfloat);
typedef void (*Uniform4fvFn)(GLint, GLsizei, const GLfloat *);
typedef void (*Uniform1iFn)(GLint, GLint);
typedef void (*GenFramebuffersFn)(GLsizei, GLuint *);
typedef void (*BindFramebufferFn)(GLenum, GLuint);
typedef void (*FramebufferTexture2DFn)(GLenum, GLenum, GLenum, GLuint, GLint);
typedef GLenum (*CheckFramebufferStatusFn)(GLenum);
typedef void (*GenVertexArraysFn)(GLsizei, GLuint *);
typedef void (*BindVertexArrayFn)(GLuint);

static EGLDisplay edpy;
static EGLContext ectx;
static EGLSurface esurf;
static GLuint prog, fbo, tex, vao, free_tex, wall_tex;
static int tw, th, ready, failed;
static CreateShaderFn p_glCreateShader;
static ShaderSourceFn p_glShaderSource;
static CompileShaderFn p_glCompileShader;
static GetShaderivFn p_glGetShaderiv;
static GetShaderInfoLogFn p_glGetShaderInfoLog;
static CreateProgramFn p_glCreateProgram;
static AttachShaderFn p_glAttachShader;
static LinkProgramFn p_glLinkProgram;
static GetProgramivFn p_glGetProgramiv;
static GetProgramInfoLogFn p_glGetProgramInfoLog;
static UseProgramFn p_glUseProgram;
static GetUniformLocationFn p_glGetUniformLocation;
static Uniform1fFn p_glUniform1f;
static Uniform2fFn p_glUniform2f;
static Uniform4fvFn p_glUniform4fv;
static Uniform1iFn p_glUniform1i;
static GenFramebuffersFn p_glGenFramebuffers;
static BindFramebufferFn p_glBindFramebuffer;
static FramebufferTexture2DFn p_glFramebufferTexture2D;
static CheckFramebufferStatusFn p_glCheckFramebufferStatus;
static GenVertexArraysFn p_glGenVertexArrays;
static BindVertexArrayFn p_glBindVertexArray;

static void *glsym(const char *name) {
    void *p = (void *)eglGetProcAddress(name);
    return p;
}

static int load_gl(void) {
    p_glCreateShader = (CreateShaderFn)glsym("glCreateShader");
    p_glShaderSource = (ShaderSourceFn)glsym("glShaderSource");
    p_glCompileShader = (CompileShaderFn)glsym("glCompileShader");
    p_glGetShaderiv = (GetShaderivFn)glsym("glGetShaderiv");
    p_glGetShaderInfoLog = (GetShaderInfoLogFn)glsym("glGetShaderInfoLog");
    p_glCreateProgram = (CreateProgramFn)glsym("glCreateProgram");
    p_glAttachShader = (AttachShaderFn)glsym("glAttachShader");
    p_glLinkProgram = (LinkProgramFn)glsym("glLinkProgram");
    p_glGetProgramiv = (GetProgramivFn)glsym("glGetProgramiv");
    p_glGetProgramInfoLog = (GetProgramInfoLogFn)glsym("glGetProgramInfoLog");
    p_glUseProgram = (UseProgramFn)glsym("glUseProgram");
    p_glGetUniformLocation = (GetUniformLocationFn)glsym("glGetUniformLocation");
    p_glUniform1f = (Uniform1fFn)glsym("glUniform1f");
    p_glUniform2f = (Uniform2fFn)glsym("glUniform2f");
    p_glUniform4fv = (Uniform4fvFn)glsym("glUniform4fv");
    p_glUniform1i = (Uniform1iFn)glsym("glUniform1i");
    p_glGenFramebuffers = (GenFramebuffersFn)glsym("glGenFramebuffers");
    p_glBindFramebuffer = (BindFramebufferFn)glsym("glBindFramebuffer");
    p_glFramebufferTexture2D = (FramebufferTexture2DFn)glsym("glFramebufferTexture2D");
    p_glCheckFramebufferStatus = (CheckFramebufferStatusFn)glsym("glCheckFramebufferStatus");
    p_glGenVertexArrays = (GenVertexArraysFn)glsym("glGenVertexArrays");
    p_glBindVertexArray = (BindVertexArrayFn)glsym("glBindVertexArray");
    return p_glCreateShader && p_glCreateProgram && p_glGenFramebuffers && p_glUseProgram;
}

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > 200000) { fclose(f); return NULL; }
    char *s = malloc((size_t)n + 1);
    if (!s) { fclose(f); return NULL; }
    if (fread(s, 1, (size_t)n, f) != (size_t)n) { free(s); fclose(f); return NULL; }
    s[n] = 0;
    fclose(f);
    return s;
}

static char *shader_text(const char *name) {
    const char *tries[] = { "native/", "unix/native/", NULL };
    char path[512];
    for (int i = 0; tries[i]; i++) {
        snprintf(path, sizeof path, "%s%s", tries[i], name);
        char *s = read_file(path);
        if (s) return s;
    }
    char exe[512];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n > 0) {
        exe[n] = 0;
        char *slash = strrchr(exe, '/');
        if (slash) {
            *slash = 0;
            snprintf(path, sizeof path, "%s/../unix/native/%s", exe, name);
            char *s = read_file(path);
            if (s) return s;
            snprintf(path, sizeof path, "%s/%s", exe, name);
            s = read_file(path);
            if (s) return s;
        }
    }
    return NULL;
}

static GLuint compile(GLenum kind, const char *src) {
    GLuint sh = p_glCreateShader(kind);
    p_glShaderSource(sh, 1, &src, NULL);
    p_glCompileShader(sh);
    GLint ok = 0;
    p_glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        p_glGetShaderInfoLog(sh, sizeof log, NULL, log);
        fprintf(stderr, "blood shader: %s\n", log);
        return 0;
    }
    return sh;
}

static EGLDisplay open_display(void) {
    EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (d != EGL_NO_DISPLAY && eglInitialize(d, NULL, NULL)) return d;
    /* A Wayland session often has no X display. The liquid shader still needs a context. */
    typedef EGLDisplay (*GetPlatformDisplayFn)(EGLenum, void *, const EGLint *);
    GetPlatformDisplayFn get = (GetPlatformDisplayFn)eglGetProcAddress("eglGetPlatformDisplay");
    if (!get) get = (GetPlatformDisplayFn)eglGetProcAddress("eglGetPlatformDisplayEXT");
    if (!get) return EGL_NO_DISPLAY;
    d = get(0x31DD, NULL, NULL); /* EGL_PLATFORM_SURFACELESS_MESA */
    if (d != EGL_NO_DISPLAY && eglInitialize(d, NULL, NULL)) return d;
    return EGL_NO_DISPLAY;
}

static int make_context(void) {
    edpy = open_display();
    if (edpy == EGL_NO_DISPLAY) return 0;
    EGLint cfg_attr[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_NONE
    };
    EGLConfig cfg;
    EGLint n = 0;
    if (!eglChooseConfig(edpy, cfg_attr, &cfg, 1, &n) || n < 1) return 0;
    eglBindAPI(EGL_OPENGL_API);
    EGLint ctx_attr[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3, EGL_NONE };
    ectx = eglCreateContext(edpy, cfg, EGL_NO_CONTEXT, ctx_attr);
    if (ectx == EGL_NO_CONTEXT) {
        ectx = eglCreateContext(edpy, cfg, EGL_NO_CONTEXT, NULL);
    }
    if (ectx == EGL_NO_CONTEXT) return 0;
    EGLint pb[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE };
    esurf = eglCreatePbufferSurface(edpy, cfg, pb);
    if (esurf == EGL_NO_SURFACE) return 0;
    if (!eglMakeCurrent(edpy, esurf, esurf, ectx)) return 0;
    return load_gl();
}

static void blank_textures(void) {
    glGenTextures(1, &free_tex);
    glBindTexture(GL_TEXTURE_2D, free_tex);
    float z = 0;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, 1, 1, 0, GL_RED, GL_FLOAT, &z);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenTextures(1, &wall_tex);
    glBindTexture(GL_TEXTURE_2D, wall_tex);
    float px[4] = { 0.10f, 0.22f, 0.30f, 1.f };
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 1, 1, 0, GL_RGBA, GL_FLOAT, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

static int gpu_ready(int w, int h) {
    if (failed) return 0;
    if (!ready) {
        if (!make_context()) { failed = 1; return 0; }
        char *vs = shader_text("blood.vert");
        char *fs = shader_text("blood.frag");
        if (!vs || !fs) { free(vs); free(fs); failed = 1; return 0; }
        GLuint v = compile(GL_VERTEX_SHADER, vs);
        GLuint f = compile(GL_FRAGMENT_SHADER, fs);
        free(vs); free(fs);
        if (!v || !f) { failed = 1; return 0; }
        prog = p_glCreateProgram();
        p_glAttachShader(prog, v);
        p_glAttachShader(prog, f);
        p_glLinkProgram(prog);
        GLint ok = 0;
        p_glGetProgramiv(prog, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[1024];
            p_glGetProgramInfoLog(prog, sizeof log, NULL, log);
            fprintf(stderr, "blood link: %s\n", log);
            failed = 1;
            return 0;
        }
        if (p_glGenVertexArrays) {
            p_glGenVertexArrays(1, &vao);
            p_glBindVertexArray(vao);
        }
        blank_textures();
        ready = 1;
    }
    if (!eglMakeCurrent(edpy, esurf, esurf, ectx)) return 0;
    if (!fbo || tw != w || th != h) {
        if (!tex) glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        if (!fbo) p_glGenFramebuffers(1, &fbo);
        p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        if (p_glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0;
        tw = w; th = h;
    }
    return 1;
}

static void set4(const char *name, const float *g, int at) {
    GLint loc = p_glGetUniformLocation(prog, name);
    if (loc >= 0) p_glUniform4fv(loc, 1, g + at);
}

static void set4n(const char *name, const float *g, int at, int count) {
    GLint loc = p_glGetUniformLocation(prog, name);
    if (loc >= 0) p_glUniform4fv(loc, count, g + at);
}

int bb_paint_gpu(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, const float *g, uint64_t gn) {
    if (!rgba || !g || gn < 324 || w <= 0 || h <= 0 || rn < (uint64_t)w * (uint64_t)h * 4) return -1;
    if (!gpu_ready(w, h)) return -1;
    p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, w, h);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    p_glUseProgram(prog);
    p_glUniform2f(p_glGetUniformLocation(prog, "R"), (float)w, (float)h);
    p_glUniform1f(p_glGetUniformLocation(prog, "S"), g[2] == 0.f ? 1.f : g[2]);
    p_glUniform1f(p_glGetUniformLocation(prog, "K"), g[3]);
    p_glUniform1f(p_glGetUniformLocation(prog, "G"), g[4]);
    p_glUniform1f(p_glGetUniformLocation(prog, "O"), g[5]);
    p_glUniform1f(p_glGetUniformLocation(prog, "C"), g[6]);
    p_glUniform1f(p_glGetUniformLocation(prog, "W"), g[7]);
    set4n("B", g, 8, 8);
    set4("A", g, 40); set4("F", g, 44); set4("L", g, 48); set4("Q", g, 52); set4("N", g, 56);
    set4("T", g, 60); set4("U", g, 64); set4("M", g, 68); set4("H", g, 72); set4("J", g, 76);
    set4("V", g, 80); set4("P", g, 84); set4("X", g, 88); set4("B8", g, 92); set4("I", g, 96);
    set4("B9", g, 100); set4("Y", g, 104);
    set4n("D", g, 108, 7); set4n("E", g, 136, 7);
    set4("Z", g, 164); set4n("ZA", g, 168, 8); set4n("ZB", g, 200, 3);
    set4("ZT", g, 212); set4n("ZU", g, 216, 8);
    set4("B10", g, 248); set4("GT", g, 252); set4n("WV", g, 256, 16); set4("WS", g, 320);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, free_tex);
    p_glUniform1i(p_glGetUniformLocation(prog, "free_blood"), 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, wall_tex);
    p_glUniform1i(p_glGetUniformLocation(prog, "wall"), 1);
    if (vao && p_glBindVertexArray) p_glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    uint8_t *tmp = malloc((size_t)w * (size_t)h * 4);
    if (!tmp) return -1;
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, tmp);
    /* gl_FragCoord and the Blood buffer both treat the first row as the top after this copy
       because the shader reads y the same way the unix UI does, while GL's origin is the bottom.
       The read is already bottom-up, which matches a top-origin buffer once rows are reversed. */
    for (int y = 0; y < h; y++) {
        memcpy(rgba + (size_t)y * (size_t)w * 4, tmp + (size_t)y * (size_t)w * 4, (size_t)w * 4);
    }
    free(tmp);
    return 0;
}
