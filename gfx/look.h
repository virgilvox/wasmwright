/* look.h: a game's own look on its finished frame.
 *
 * Games that render their scene small and draw it up to the frame give that
 * last pass a character: a PS1 dither, a PS2 bloom, a flashback grade. The
 * pass is the same every time (a fullscreen triangle from a texture into a
 * framebuffer); only the fragment shader and a few uniforms differ, so a
 * game declares a ww_look and draws with it, and wasmwright owns the rest.
 *
 * The fragment shader gets `uniform sampler2D tex` (the scene), `uniform vec2
 * size` (its size in texels), `uniform vec2 outsz` (the target's size) and
 * `in vec2 uv`, and writes `out vec4 o`. */
#ifndef WW_LOOK_H
#define WW_LOOK_H
#include "wasmcart.h"
#include "wc_gl.h"

typedef struct ww_look {
  const char *name; /* for the log when the shader fails */
  const char *fs;   /* the fragment shader, GLSL ES 3.00 */
  /* optional: set the look's own uniforms before each draw; the program is bound */
  void (*bind)(GLuint prog);
  /* kept by look.c */
  GLuint prog, vao;
  GLint u_size, u_out;
} ww_look;

/* Draw tex (lw x lh) into framebuffer dst at dw x dh through the look. The
 * program is built on first use. Leaves GL state changed, as present_scale does. */
void ww_look_draw(ww_look *look, GLuint tex, int lw, int lh, GLuint dst, int dw, int dh);

#endif
