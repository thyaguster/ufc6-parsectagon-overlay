#ifndef UFC6_SOUTHPAW_AVATAR_H
#define UFC6_SOUTHPAW_AVATAR_H
#include <windows.h>
#include <stddef.h>
#ifdef UFC4_OVERLAY
static inline BOOL southpaw_avatar_request(HWND game,HMODULE module,int mode,wchar_t *error,size_t count){(void)game;(void)module;(void)mode;(void)error;(void)count;return FALSE;}
static inline BOOL southpaw_restart_request(HWND game,HMODULE module){(void)game;(void)module;return FALSE;}
#else
BOOL southpaw_avatar_is_dir(const wchar_t *directory);
int southpaw_avatar_mode(const wchar_t *directory);
BOOL southpaw_avatar_request(HWND game,HMODULE module,int mode,wchar_t *error,size_t count);
BOOL southpaw_restart_request(HWND game,HMODULE module);
int southpaw_avatar_helper(int argc,wchar_t **argv);
/* Exposed for isolated configuration fixtures; callers must close Southpaw first. */
BOOL southpaw_avatar_apply(const wchar_t *directory,const wchar_t *ini,int mode,wchar_t *error,size_t count);
#endif
#endif
