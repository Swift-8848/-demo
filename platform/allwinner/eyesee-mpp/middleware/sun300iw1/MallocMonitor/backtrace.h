#ifndef _BACKTRACE_H_
#define _BACKTRACE_H_

#ifdef __cplusplus
extern "C" {
#endif

int backtrace_get(void *backtrace[], int len);
void backtrace_show(void);
void print_stack_frames(void **stacks, int frames_count);

#ifdef __cplusplus
}
#endif

#endif  /* _BACKTRACE_H_ */

