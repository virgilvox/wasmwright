/* token.c: attack tokens (token.h). */
#include "token.h"

void ww_tokens_init(ww_tokens *t, int cap) {
  t->cap = cap > 0 ? (cap < WW_TOKEN_HOLDERS ? cap : WW_TOKEN_HOLDERS) : 1;
  t->n = 0;
}

bool ww_tokens_has(const ww_tokens *t, int agent) {
  for (int i = 0; i < t->n; i++)
    if (t->holder[i] == agent) return true;
  return false;
}

bool ww_tokens_take(ww_tokens *t, int agent) {
  if (ww_tokens_has(t, agent)) return true;
  if (t->n >= t->cap) return false;
  t->holder[t->n++] = agent;
  return true;
}

void ww_tokens_give(ww_tokens *t, int agent) {
  for (int i = 0; i < t->n; i++)
    if (t->holder[i] == agent) { t->holder[i] = t->holder[--t->n]; return; }
}
