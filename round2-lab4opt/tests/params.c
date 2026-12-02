/* Mutable definitions of the Lab4 prefetcher parameters for the unit tests. The prefetcher
   sources see them as `extern const`; defining them here (a separate translation unit that
   never includes the param header) lets each test set them. */
#include <string.h>
#include "globals/global_types.h"
#include "globals/global_defs.h"

#define DEF_PARAM(name, variable, type, func, def, const) type variable = def;
#include "prefetcher/pref_lab4.param.def"
#undef DEF_PARAM
uns DCACHE_LINE_SIZE = 64;
uns NUM_CORES = 1;

typedef struct { const char* name; void* ptr; int size; } Param_Ref;
#define DEF_PARAM(name, variable, type, func, def, const) {#variable, &variable, sizeof(type)},
static Param_Ref params[] = {
#include "prefetcher/pref_lab4.param.def"
  {NULL, NULL, 0}};
#undef DEF_PARAM

static unsigned char defaults_buf[4096];
static int saved = 0;

void param_set(const char* name, unsigned v) {
  for (Param_Ref* p = params; p->name; p++)
    if (!strcmp(p->name, name)) {
      if (p->size == 1) *(unsigned char*)p->ptr = (unsigned char)v;
      else *(unsigned*)p->ptr = v;
      return;
    }
  __builtin_trap();  // unknown parameter
}

void params_save_defaults(void) {
  int off = 0;
  for (Param_Ref* p = params; p->name; p++) { memcpy(defaults_buf + off, p->ptr, p->size); off += p->size; }
  saved = 1;
}

#include <stdlib.h>
/* LAB4_PARAMS="IPCP_FIX_RR=1,TMP_FIX_RT=1" */
void param_apply_env(void) {
  const char* s = getenv("LAB4_PARAMS");
  if (!s || !*s) return;
  char buf[1024];
  strncpy(buf, s, sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = 0;
  for (char* tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
    char* eq = strchr(tok, '=');
    if (!eq) __builtin_trap();
    *eq = 0;
    param_set(tok, (unsigned)atoi(eq + 1));
  }
}
