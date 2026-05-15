#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>

// 通过内联汇编获取当前 s0 寄存器（栈帧基地址 FP）
static __attribute__((always_inline)) uint32_t get_current_fp() {
    uint32_t fp;
    __asm__ __volatile__("mv %0, s0" : "=r"(fp));
    return fp;
}

// 通过内联汇编获取当前 ra 寄存器（返回地址）
static __attribute__((always_inline)) uint32_t get_current_ra() {
    uint32_t ra;
    __asm__ __volatile__("mv %0, ra" : "=r"(ra));
    return ra;
}

static __attribute__((always_inline)) uint32_t get_current_pc() {
    uint32_t pc;
    __asm__ __volatile__("auipc %0, 0" : "=r"(pc));
    return pc;
}

static __attribute__((always_inline)) uint32_t get_current_sp() {
    uint32_t sp;
    __asm__ __volatile__("mv %0, sp" : "=r"(sp));
    return sp;
}
// 解析地址对应的函数名（可选，需链接 -ldl）
const char* get_func_name(uint32_t addr) {
    return "unknown";
}

// 手动栈回溯（RISC-V 32）
static void print_backtrace(void)
{
    int max_depth = 20;
    uint32_t fp = get_current_fp();
    uint32_t ra = get_current_ra();
    uint32_t pc = get_current_pc();
    printf("RISC-V 32 backtrace show:\n");

    // 第 0 层：当前函数的返回地址（ra 寄存器）
    printf(" #%d ra = 0x%08x fp: %x pc: %x (func: %s)\n", 0, ra, fp, pc, get_func_name(ra));

    uint32_t pc_now = get_current_pc();

    printf(" ASLR test. now pc: %x offset: %x\n", pc_now, pc_now - pc);

    for (int i = 1; i < max_depth; i++) {
        // 检查 fp 合法性（根据实际系统调整栈地址范围）
        if (fp == 0 || (fp & 0x3) != 0) {
            break;
        }

        // 从栈中读取父函数的返回地址和 fp
        uint32_t parent_ra = *(uint32_t*)(fp - 4);
        uint32_t parent_fp = *(uint32_t*)(fp - 8);

        if (parent_ra == 0) {
            break;
        }

        printf(" #%d addr = 0x%08x (func: %s)\n", i, parent_ra, get_func_name(parent_ra));

        // 移动到父函数栈帧
        fp = parent_fp;
    }
}

static int get_backtrace(void *backtrace[], int len)
{
    int max_depth = len;
    uint32_t fp = get_current_fp();
    uint32_t ra = get_current_ra();
    uint32_t pc = get_current_pc();
    //uint32_t sp = get_current_sp();
    //printf("RISC-V 32 backtrace show:\n");

    // 第 0 层：当前函数的返回地址（ra 寄存器）
    //printf(" #%d ra = 0x%08x fp: %x sp: %x pc: %x (func: %s)\n", 0, ra, fp, sp, pc, get_func_name(ra));
    backtrace[0] = (void *)ra;

    //uint32_t pc_now = get_current_pc();

    //printf(" ASLR test. now pc: %x offset: %x\n", pc_now, pc_now - pc);

    for (int i = 1; i < max_depth; i++) {
        // 检查 fp 合法性（根据实际系统调整栈地址范围）
        if (fp == 0 || (fp & 0x3) != 0) {
            return -1;
        }

        // 从栈中读取父函数的返回地址和 fp
        uint32_t parent_ra = *(uint32_t*)(fp - 4);
        uint32_t parent_fp = *(uint32_t*)(fp - 8);

        if (parent_ra == 0x0 || parent_ra < 0x0 || parent_ra > 0xc0000000) {
            return -1;
        }

        //printf(" #%d addr = 0x%08x (func: %s)\n", i, parent_ra, get_func_name(parent_ra));

        backtrace[i] = (void *)parent_ra;

        // 移动到父函数栈帧
        fp = parent_fp;
    }

    return 0;
}


#include <unwind.h>
#include <sys/prctl.h>
#include <dlfcn.h>

#define MAX_STACK_FRAME_NUMBER (32)
typedef struct UnwindTraceState {
    size_t frames_to_skip;
    _Unwind_Ptr *current;
    _Unwind_Ptr *end;
}UnwindTraceState;
static _Unwind_Reason_Code UnwindTraceCallback(struct _Unwind_Context* context, void* arg)
{
    // Note: do not write `::_Unwind_GetIP` because it is a macro on some platforms.
    // Use `_Unwind_GetIP` instead!
    UnwindTraceState* const state = (UnwindTraceState*)(arg);
    if (state->frames_to_skip)
    {
        --state->frames_to_skip;
        return _Unwind_GetIP(context) ? _URC_NO_REASON : _URC_END_OF_STACK;
    }

    *state->current = _Unwind_GetIP(context);

    ++state->current;
    //if (!*(state->current - 1) || state->current == state->end)
    if (state->current == state->end)
    {
        return _URC_END_OF_STACK;
    }
    return _URC_NO_REASON;
}

void print_stack_frames(void **stacks, int frames_count)
{
    int ret;
    char buffer[4096];
    int len, max_len;
    len     = 0;
    max_len = sizeof(buffer);

    Dl_info dlinfo;
    memset(&dlinfo, 0, sizeof(dlinfo));
    const char *dname;
    _Unwind_Ptr dbase;
    for (size_t i = 0; i < frames_count; ++ i)
    {
        if (NULL == stacks[i])
        {
            break;
        }
        // stacks[i]是PC，需转换为相对地址和所属二进制文件名
        ret = dladdr((const void*)stacks[i], &dlinfo);
        if(ret != 0)
        {
            //alogd("dladdr ret:%d, base addr:%p", ret, dlinfo.dli_fbase);
            dname = dlinfo.dli_fname;
            /**
              On arm/rv,tina,musl-c platform, when PC is in dynamic library, PC is absolute address.
              when PC is in executable file, PC is relative address.
            */
            if(dlinfo.dli_fbase != (void*)0x10000)
            {
                dbase = (_Unwind_Ptr)dlinfo.dli_fbase;
            }
            else
            {
                dbase = (_Unwind_Ptr)0;
            }
        }
        else
        {
            printf("(%s,%d) fatal error! PC[%d] 0x%08x could not be matched to a shared object!\n", __FUNCTION__, __LINE__, i,
                (_Unwind_Ptr)stacks[i]);
            dname = "(unknown)";
            dbase = (_Unwind_Ptr)0;
        }
        //[ 0]-> PC 0x55d741e4ca50: (+0xd) from [./dumpCallStack]
        //printf("[%2zu]-> PC 0x%-12lx: (+0x%lx) from [%s]\n", i, stacks[i], stacks[i]-dbase, dname);
        len += snprintf(buffer + len, (size_t)(max_len - len), "[%2zu]-> PC 0x%08x: (+0x%08x) from [%s]\n", i,
            (_Unwind_Ptr)stacks[i], (_Unwind_Ptr)stacks[i] - dbase, dname);
        if (len >= max_len - 1)
        {
            printf("(%s,%d) fatal error! buffer len[%d] not enough to contain string, curLen[%d]\n", __FUNCTION__, __LINE__,
                max_len, len);
            break;
        }
    }
    buffer[max_len - 1] = '\0'; /* Ensure null termination. */
    printf("%s\n", buffer);
}

static void print_backtrace2(void)
{
    int ret;
    _Unwind_Ptr stacks[MAX_STACK_FRAME_NUMBER];
    UnwindTraceState state;
    state.frames_to_skip = 0;
    state.current = stacks;
    state.end = stacks + MAX_STACK_FRAME_NUMBER;

    uint32_t ra = get_current_ra();
    uint32_t pc = get_current_pc();
    printf("RISC-V 32 backtrace show:\n");
    // 第 0 层：当前函数的返回地址（ra 寄存器）
    printf(" #%d ra = 0x%08x pc: 0x%08x\n", 0, ra, pc);
    uint32_t pc_now = get_current_pc();
    printf(" ASLR test. now pc: 0x%08x offset: 0x%x\n", pc_now, pc_now - pc);

    _Unwind_Reason_Code unwind_rc = _Unwind_Backtrace(&UnwindTraceCallback, &state);
    size_t frames_count = state.current - (_Unwind_Ptr*)&stacks[0];
    if (_URC_END_OF_STACK == unwind_rc)
    {
        //printf("reason code:%d, frame_cout:%d\n", ret, frames_count);
    }
    else
    {
        printf("(%s,%d) other reason code:%d, frames_count:%d\n", __FUNCTION__, __LINE__, unwind_rc, frames_count);
    }

    char process_name[32];
    /* 获取当前进程名字, 通过prctl */
    memset(process_name, 0, sizeof(process_name));
    if (prctl(PR_GET_NAME, process_name) != 0)
    {
        printf("fatal error! prctl error : %s(%d).\n", strerror(errno), errno);
        snprintf(process_name, sizeof(process_name), "(unknown)");
    }
    printf("backtrace for process[%s]:\n", process_name);

    print_stack_frames((void **)stacks, frames_count);
}

static int get_backtrace2(void *backtrace[], int len)
{
    int result = 0;
    UnwindTraceState state;
    state.frames_to_skip = 0;
    state.current = (_Unwind_Ptr *)backtrace;
    state.end = (_Unwind_Ptr *)backtrace + len;

    _Unwind_Reason_Code ret = _Unwind_Backtrace(&UnwindTraceCallback, &state);
    if (_URC_END_OF_STACK == ret)
    {
        //printf("reason code:%d, frame_cout:%d\n", ret, frames_count);
        result = 0;
    }
    else
    {
        size_t frames_count = state.current - (_Unwind_Ptr*)&backtrace[0];
        printf("other reason code:%d, frames_count:%d\n", ret, frames_count);
        result = -1;
    }
    return result;
}
int backtrace_get(void *backtrace[], int len)
{
    int   ret = 0;

    memset(backtrace, 0, len * sizeof(void *));

    ret = get_backtrace2(backtrace, len);

    return ret;
}

void backtrace_show(void)
{
    print_backtrace2();
}

