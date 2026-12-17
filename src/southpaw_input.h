#ifndef UFC6_SOUTHPAW_INPUT_H
#define UFC6_SOUTHPAW_INPUT_H
#include <stddef.h>
#include <stdint.h>
#ifdef UFC4_OVERLAY
static inline int southpaw_input_is_host(void){return 0;}
static inline int southpaw_input_install(void){return 0;}
static inline void southpaw_input_block(int enabled){(void)enabled;}
static inline uint32_t southpaw_input_masks(void){return 0;}
static inline void southpaw_input_describe(void (*line)(const char *)){(void)line;}
#else
int southpaw_input_is_host(void);
/* 0: another host, 1: verified hooks installed, -1: unsupported Southpaw build. */
int southpaw_input_install(void);
void southpaw_input_block(int enabled);
uint32_t southpaw_input_masks(void);
/* Reports how the two pad functions were searched for and how they start. Call before installing. */
void southpaw_input_describe(void (*line)(const char *));
#endif
#ifdef SOUTHPAW_INPUT_TEST
typedef int (__attribute__((sysv_abi)) *SouthpawReadState)(int,void*);
typedef int (__attribute__((sysv_abi)) *SouthpawRead)(int,void*,int);
void southpaw_input_test_originals(SouthpawReadState state,SouthpawRead read);
int southpaw_input_test_state(int handle,void *data);
int southpaw_input_test_read(int handle,void *data,int count);
/* Copied bytes of the state function (17 or 20), or 0 for an unknown build. */
int southpaw_input_test_find(void *text,size_t size,size_t *state,size_t *read);
#endif
#endif
