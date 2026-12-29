#include "GLSceneRenderer.hpp"
#include <Geode/Geode.hpp>
#if defined(GEODE_IS_ANDROID)
#include <GLES2/gl2.h>
#include <cstddef>
#include <vector>
#endif

namespace realdash {
#if defined(GEODE_IS_ANDROID)
namespace {
constexpr char const* VERTEX_SHADER =
    "#version 100\n"
    "attribute vec2 a_position; attribute vec2 a_uv; attribute vec4 a_color;\n"
    "uniform vec2 u_viewport; varying vec2 v_uv; varying vec4 v_color;\n"
    "void main(){ vec2 p=vec2(a_position.x/u_viewport.x*2.0-1.0,"
    "1.0-a_position.y/u_viewport.y*2.0); gl_Position=vec4(p,0.0,1.0);"
    "v_uv=a_uv; v_color=a_color; }\n";
constexpr char const* FRAGMENT_SHADER =
    "#version 100\nprecision mediump float;\n"
    "uniform sampler2D u_texture; varying vec2 v_uv; varying vec4 v_color;\n"
    "void main(){ gl_FragColor=texture2D(u_texture,v_uv)*v_color; }\n";

GLuint compile(GLenum type, char const* source) {
    GLuint shader=glCreateShader(type);
    if (!shader) return 0;
    glShaderSource(shader,1,&source,nullptr);
    glCompileShader(shader);
    GLint ok=GL_FALSE; glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (ok!=GL_TRUE) {
        GLint n=0; glGetShaderiv(shader,GL_INFO_LOG_LENGTH,&n);
        std::vector<char> log(static_cast<size_t>(n>1?n:1));
        glGetShaderInfoLog(shader,n,nullptr,log.data());
        geode::log::error("RealDash scene shader compile failed: {}",log.data());
        glDeleteShader(shader); return 0;
    }
    return shader;
}
struct Vertex { float x,y,u,v,r,g,b,a; };
}
#endif

GLSceneRenderer::~GLSceneRenderer(){ reset(); }

void GLSceneRenderer::abandon() {
    m_program=0; m_vertexBuffer=0;
    m_position=m_uv=m_color=m_sampler=m_viewport=-1;
}

void GLSceneRenderer::reset() {
#if defined(GEODE_IS_ANDROID)
    if (m_vertexBuffer) glDeleteBuffers(1,reinterpret_cast<GLuint*>(&m_vertexBuffer));
    if (m_program) glDeleteProgram(static_cast<GLuint>(m_program));
#endif
    abandon();
}

bool GLSceneRenderer::initialize() {
#if defined(GEODE_IS_ANDROID)
    if (ready() && glIsProgram(m_program) && glIsBuffer(m_vertexBuffer)) return true;
    abandon();
    GLuint vs=compile(GL_VERTEX_SHADER,VERTEX_SHADER);
    GLuint fs=compile(GL_FRAGMENT_SHADER,FRAGMENT_SHADER);
    if (!vs || !fs) { if(vs)glDeleteShader(vs); if(fs)glDeleteShader(fs); return false; }
    GLuint program=glCreateProgram();
    glAttachShader(program,vs); glAttachShader(program,fs);
    glBindAttribLocation(program,0,"a_position");
    glBindAttribLocation(program,1,"a_uv");
    glBindAttribLocation(program,2,"a_color");
    glLinkProgram(program);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint linked=GL_FALSE; glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if(linked!=GL_TRUE){ glDeleteProgram(program); return false; }
    GLuint buffer=0; glGenBuffers(1,&buffer);
    if(!buffer){glDeleteProgram(program);return false;}
    m_program=program; m_vertexBuffer=buffer;
    m_position=0; m_uv=1; m_color=2;
    m_sampler=glGetUniformLocation(program,"u_texture");
    m_viewport=glGetUniformLocation(program,"u_viewport");
    return true;
#else
    return false;
#endif
}

bool GLSceneRenderer::draw(SceneSnapshot const& scene) {
#if defined(GEODE_IS_ANDROID)
    if (!initialize() || !scene.width || !scene.height || scene.sprites.empty()) return false;

    GLint oldProgram=0, oldBuffer=0, oldActive=0, oldTexture=0;
    glGetIntegerv(GL_CURRENT_PROGRAM,&oldProgram);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&oldBuffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&oldActive);
    glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D,&oldTexture);

    GLboolean blend=glIsEnabled(GL_BLEND), depth=glIsEnabled(GL_DEPTH_TEST);
    GLboolean cull=glIsEnabled(GL_CULL_FACE), scissor=glIsEnabled(GL_SCISSOR_TEST);
    glUseProgram(m_program);
    glUniform1i(m_sampler,0);
    glUniform2f(m_viewport,static_cast<float>(scene.width),static_cast<float>(scene.height));
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    glBindBuffer(GL_ARRAY_BUFFER,m_vertexBuffer);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void const*>(offsetof(Vertex,x)));
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void const*>(offsetof(Vertex,u)));
    glVertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void const*>(offsetof(Vertex,r)));

    bool ok=true;
    std::vector<Vertex> batch;
    batch.reserve(6);
    std::uint32_t boundTexture=0;
    auto flush=[&]() {
        if(batch.empty()) return;
        glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(batch.size()*sizeof(Vertex)),batch.data(),GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(batch.size()));
        batch.clear();
    };

    for(auto const& sprite:scene.sprites) {
        if(!sprite.texture){ok=false;continue;}
        if(boundTexture!=sprite.texture){flush();boundTexture=sprite.texture;glBindTexture(GL_TEXTURE_2D,boundTexture);}
        auto const& v=sprite.vertices;
        const int indices[6]={0,1,2,0,2,3};
        for(int index:indices) {
            auto const& p=v[index];
            batch.push_back({p.x,p.y,p.u,p.v,p.r,p.g,p.b,p.a});
        }
    }
    flush();

    glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER,static_cast<GLuint>(oldBuffer));
    glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(oldTexture));
    glActiveTexture(static_cast<GLenum>(oldActive));
    glUseProgram(static_cast<GLuint>(oldProgram));
    if(blend)glEnable(GL_BLEND);else glDisable(GL_BLEND);
    if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);
    if(cull)glEnable(GL_CULL_FACE);else glDisable(GL_CULL_FACE);
    if(scissor)glEnable(GL_SCISSOR_TEST);else glDisable(GL_SCISSOR_TEST);
    return ok;
#else
    (void)scene; return false;
#endif
}

} // namespace realdash
