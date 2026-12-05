/* token.h: a crowd takes turns. A foe must hold a token to start an
 * attack, and only a few are out at once, so a gang circles and steps in
 * one or two at a time instead of piling on. A token comes back when its
 * holder is hit, finishes its attack, or leaves. From KEYHOLDER. */
#ifndef WW_TOKEN_H
#define WW_TOKEN_H
#include <stdbool.h>

#define WW_TOKEN_HOLDERS 16

typedef struct {
  int cap;                       /* tokens out at once: 2 */
  int holder[WW_TOKEN_HOLDERS];  /* agent ids holding one */
  int n;
} ww_tokens;

void ww_tokens_init(ww_tokens *t, int cap);
/* ask for a token; true when the agent holds one (it may already) */
bool ww_tokens_take(ww_tokens *t, int agent);
void ww_tokens_give(ww_tokens *t, int agent);
bool ww_tokens_has(const ww_tokens *t, int agent);

#endif
