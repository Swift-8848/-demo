wrap_malloc提供检测内存泄漏、内存越界功能。原理是GNU Linker提供的--wrap=symbol功能。可以man ld，查看--wrap=symbol的说明。

需要劫持以下5个函数:
void *malloc(size_t size);
void free(void *_Nullable ptr);
void *calloc(size_t nmemb, size_t size);
void *realloc(void *_Nullable ptr, size_t size);
void *reallocarray(void *_Nullable ptr, size_t nmemb, size_t size);

链接参数: -Wl,--wrap=malloc -Wl,--wrap=free -Wl,--wrap=realloc -Wl,--wrap=calloc -Wl,--wrap=reallocarray

我们实现
void *__wrap_malloc(size_t size)
void *__wrap_realloc(void *ptr, size_t size)
void __wrap_free(void *ptr)
void *__wrap_calloc(size_t nmemb, size_t size);
void *__wrap_reallocarray(void *ptr, size_t nmemb, size_t size);
5个函数。
在里面组织链表，为每个链表节点记录调用堆栈，每个节点扩展几个字节填写固定字符，在free()时检查以确定是否内存写越界。也可以
检查重复free()。应用程序退出时检查未释放的节点，

为记录调用堆栈，CFLAGS如果加入-fno-omit-frame-pointer，可以在栈帧中压入caller的fp(frame pointer)，便于回溯调用堆栈。在
m menuconfig中的CONFIG_EXTRA_OPTIMIZATION加入-fno-omit-frame-pointer，这样全局生效。但是代码中靠fp回溯栈帧很危险，如果有
的代码没有-fno-omit-frame-pointer，回溯会导致崩溃。所以一般不用它，menuconfig中不加入-fno-omit-frame-pointer。改用以下方
法记录调用堆栈：
CFLAGS加入-funwind-tables生成帧展开信息表，_Unwind_Backtrace()利用帧展开信息来回溯栈帧。这个方法比较安全。

编译时最好加入-g，从而在编译服务器上保留带符号表的库和可执行文件，便于追踪函数名、文件名、行号。设备上的可执行文件和库可
以strip。m menuconfig中的CONFIG_DEBUG=y，全局加入-g3参数。

使用时，在链接阶段加入-Wl,--wrap=malloc -Wl,--wrap=free -Wl,--wrap=realloc -Wl,--wrap=calloc -Wl,--wrap=reallocarray就可
以了，所以app的Makefile修改一下，库的Makefile无需修改。

本模块编译为静态库，app需要在Makefile中链接它。


