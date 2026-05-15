/** @file
    overload new, new[], delete, delete[] global.
*/
#include <new>

#include <stdio.h>
#include <stdlib.h>

// 普通分配
void* operator new(std::size_t size)
{
    //printf("Global new: %zu bytes\n", size);
    void* ptr = malloc(size);
    if (!ptr)
    {
        printf("fatal error! malloc %zu bytes fail\n", size);
        throw std::bad_alloc{};
    }
    return ptr;
}

// 普通释放
void operator delete(void* ptr) noexcept
{
    //printf("Global delete\n");
    free(ptr);
}

// 数组分配
void* operator new[](std::size_t size)
{
    //printf("Global new[]: %zu bytes\n", size);
    void* ptr = malloc(size);
    if (!ptr)
    {
        printf("fatal error! malloc %zu bytes fail\n", size);
        throw std::bad_alloc{};
    }
    return ptr;
}

// 数组释放
void operator delete[](void* ptr) noexcept
{
    //printf("Global delete[]\n");
    free(ptr);
}

