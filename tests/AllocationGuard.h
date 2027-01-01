#pragma once

/** Counts heap allocations made by the current thread while in scope, which is
    how the tests prove that the audio path never allocates. */
class AllocationGuard
{
public:
    AllocationGuard() noexcept;
    ~AllocationGuard() noexcept;

    int getCount() const noexcept;

    /** False when the build cannot observe allocations (sanitizers). */
    static bool isSupported() noexcept;
};
