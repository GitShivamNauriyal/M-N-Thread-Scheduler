#pragma once

#include <new>
#include <cstdlib>

// The blueprints strictly mandate "completely eliminating manual raw pointer allocations (new/delete)".
// We poison the global new and delete operators to ensure compilation fails if anyone attempts to use them.
// Developers MUST use stack allocation or std::make_unique / std::make_shared.

// Note: We leave placement new intact because it doesn't allocate memory and is often needed by the STL 
// internally (e.g. std::vector, std::make_unique).
// However, standard allocations are poisoned via deletion.

void* operator new(std::size_t) = delete;
void* operator new[](std::size_t) = delete;
void operator delete(void*) noexcept = delete;
void operator delete[](void*) noexcept = delete;
void operator delete(void*, std::size_t) noexcept = delete;
void operator delete[](void*, std::size_t) noexcept = delete;
