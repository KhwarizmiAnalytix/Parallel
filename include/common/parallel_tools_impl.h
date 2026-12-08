// SPDX-FileCopyrightText: Copyright (c) 2025-2026 XSigma
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 OR LicenseRef-Commercial
// SPDX-License-Identifier: BSD-3-Clause

/*
 * Portions of this code are based on VTK (Visualization Toolkit):
 *
 *   Licensed under BSD-3-Clause
 */

/**
 * @internal
 * @brief Per-backend parallel_for/thread-state implementation — not part of the public API.
 *
 * parallel_tools_impl<Backend> is specialized once per Backend (see include/std_thread/,
 * include/openmp/, include/tbb/); only the one matching PARALLEL_BACKEND is compiled in.
 * Client code should use parallel_tools (include/tools/parallel_tools.h) instead.
 */

#pragma once

#include <atomic>
#include <cstddef>

#include "include/common/parallel_export.h"
#include "include/tools/parallel.h"

namespace parallel
{
namespace detail
{
namespace parallel_impl
{

template <backend_type Backend>
class parallel_tools_impl
{
public:
    //--------------------------------------------------------------------------------
    void initialize(int num_threads = 0);

    //--------------------------------------------------------------------------------
    int estimated_number_of_threads();

    //--------------------------------------------------------------------------------
    static int estimated_default_number_of_threads();

    //--------------------------------------------------------------------------------
    void set_nested_parallelism(bool is_nested);

    //--------------------------------------------------------------------------------
    bool nested_parallelism();

    //--------------------------------------------------------------------------------
    bool is_parallel_scope();

    //--------------------------------------------------------------------------------
    bool single_thread();

    //--------------------------------------------------------------------------------
    template <typename FunctorInternal>
    void parallel_for(size_t first, size_t last, size_t grain, FunctorInternal& fi);

    //--------------------------------------------------------------------------------
    parallel_tools_impl();

    //--------------------------------------------------------------------------------
    parallel_tools_impl(const parallel_tools_impl& other);

    //--------------------------------------------------------------------------------
    void operator=(const parallel_tools_impl& other);

private:
    bool              nested_activated_ = false;
    std::atomic<bool> is_parallel_{false};
};

template <backend_type Backend>
void parallel_tools_impl<Backend>::set_nested_parallelism(bool is_nested)
{
    nested_activated_ = is_nested;
}

template <backend_type Backend>
bool parallel_tools_impl<Backend>::nested_parallelism()
{
    return nested_activated_;
}

template <backend_type Backend>
bool parallel_tools_impl<Backend>::is_parallel_scope()
{
    return is_parallel_;
}

template <backend_type Backend>
parallel_tools_impl<Backend>::parallel_tools_impl() : nested_activated_(true), is_parallel_(false)
{
}

template <backend_type Backend>
parallel_tools_impl<Backend>::parallel_tools_impl(const parallel_tools_impl& other)
    : nested_activated_(other.nested_activated_), is_parallel_(other.is_parallel_.load())
{
}

template <backend_type Backend>
void parallel_tools_impl<Backend>::operator=(const parallel_tools_impl& other)
{
    nested_activated_ = other.nested_activated_;
    is_parallel_      = other.is_parallel_.load();
}

using execute_functor_ptr_type = void (*)(void*, size_t, size_t, size_t);

}  // namespace parallel_impl
}  // namespace detail
}  // namespace parallel
