/* look.c: draw a frame through a game's look (look.h). */
#include "look.h"
#include <string.h>

static const char *VS =
  "#version 300 es\n"
  "out vec2 uv;\n"
  "void main(){ vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));\n"
  "  uv = p; gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0); }\n";

static void say(const ww_look *look, const char *what, const char *log) {
  char m[640];
  strcpy(m, "look ");
  strncat(m, look->name ? look->name : "?", 48);
  strncat(m, ": ", 3);
  strncat(m, what, 32);
  strncat(m, log, 512);
  wc_log(m, (unsigned)strlen(m));
}

static GLuint sh(const ww_look *look, GLenum type, const char *src) {
  GLuint s = glCreateShader(type);
  glShaderSource(s, 1, &src, NULL);
  glCompileShader(s);
  GLint ok = 0;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) { char log[512]; log[0] = 0; glGetShaderInfoLog(s, 512, NULL, log); say(look, "shader ", log); }
  return s;
}

static void build(ww_look *look) {
  look->prog = glCreateProgram();
  GLuint v = sh(look, GL_VERTEX_SHADER, VS), f = sh(look, GL_FRAGMENT_SHADER, look->fs);
  glAttachShader(look->prog, v); glAttachShader(look->prog, f); glLinkProgram(look->prog);
  GLint ok = 0;
  glGetProgramiv(look->prog, GL_LINK_STATUS, &ok);
  if (!ok) { char log[512]; log[0] = 0; glGetProgramInfoLog(look->prog, 512, NULL, log); say(look, "link ", log); }
  glDeleteShader(v); glDeleteShader(f);
  glUseProgram(look->prog);
  glUniform1i(glGetUniformLocation(look->prog, "tex"), 0);
  look->u_size = glGetUniformLocation(look->prog, "size");
  look->u_out = glGetUniformLocation(look->prog, "outsz");
  glGenVertexArrays(1, &look->vao);
}

void ww_look_draw(ww_look *look, GLuint tex, int lw, int lh, GLuint dst, int dw, int dh) {
  if (!look->prog) build(look);
  glBindFramebuffer(GL_FRAMEBUFFER, dst);
  glViewport(0, 0, dw, dh);
  glDisable(GL_SCISSOR_TEST); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  glUseProgram(look->prog);
  glUniform2f(look->u_size, (float)lw, (float)lh);
  glUniform2f(look->u_out, (float)dw, (float)dh);
  if (look->bind) look->bind(look->prog);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, tex);
  glBindVertexArray(look->vao);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glBindVertexArray(0);
}
