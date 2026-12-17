#ifndef UFC6_EXACT_HOOKS_H
#define UFC6_EXACT_HOOKS_H
#include <windows.h>
#include <stddef.h>

/* Only for checked, position-independent prologues. One exception for install_exact_hooks: the last
 * copied instruction may be `mov rax,[rip+disp32]`, which the trampoline loads by absolute address. */
typedef struct {
    unsigned char *target;
    void *detour;
    void **original;
    const unsigned char *expected;
    size_t length;
} ExactHook;
int install_exact_hooks(ExactHook *hooks, size_t count, const char **error);
int install_parsec_hooks(ExactHook *hooks,size_t count,unsigned char *padding,const char **error);
#endif
