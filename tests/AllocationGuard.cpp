#include "AllocationGuard.h"

#include <cstdlib>
#include <new>

namespace
{
    thread_local bool counting = false;
    thread_local int count = 0;

    [[maybe_unused]] void note() noexcept
    {
        if (counting)
            ++count;
    }
}

AllocationGuard::AllocationGuard() noexcept  { count = 0; counting = true; }
AllocationGuard::~AllocationGuard() noexcept { counting = false; }
int AllocationGuard::getCount() const noexcept { return count; }

#if KS_SANITIZE

bool AllocationGuard::isSupported() noexcept { return false; }

#elif defined (__GLIBC__)

// Replacing malloc itself also catches C allocations and JUCE's HeapBlock.
bool AllocationGuard::isSupported() noexcept { return true; }

extern "C"
{
    void* __libc_malloc (size_t);
    void* __libc_calloc (size_t, size_t);
    void* __libc_realloc (void*, size_t);
    void __libc_free (void*);

    void* malloc (size_t size) noexcept                { note(); return __libc_malloc (size); }
    void* calloc (size_t n, size_t size) noexcept      { note(); return __libc_calloc (n, size); }
    void* realloc (void* old, size_t size) noexcept    { note(); return __libc_realloc (old, size); }
    void free (void* p) noexcept                       { if (p != nullptr) note(); __libc_free (p); }
}

#else

// Elsewhere only C++ allocations are seen.
bool AllocationGuard::isSupported() noexcept { return true; }

void* operator new (std::size_t size)
{
    note();
    if (auto* p = std::malloc (size != 0 ? size : 1))
        return p;
    throw std::bad_alloc();
}

void operator delete (void* p) noexcept              { note(); std::free (p); }
void operator delete (void* p, std::size_t) noexcept { note(); std::free (p); }

#endif
