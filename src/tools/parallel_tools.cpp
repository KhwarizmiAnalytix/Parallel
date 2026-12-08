// SPDX-FileCopyrightText: Copyright (c) 2025-2026 XSigma
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 OR LicenseRef-Commercial
// SPDX-License-Identifier: BSD-3-Clause

/*
 * Portions of this code are based on VTK (Visualization Toolkit):
 *
 *   Licensed under BSD-3-Clause
 */

#include "../../include/tools/parallel_tools.h"

//------------------------------------------------------------------------------
void parallel_tools::initialize(int num_threads)
{
    auto& SMPToolsAPI = parallel::detail::parallel_impl::parallel_tools_api::instance();
    SMPToolsAPI.initialize(num_threads);
}

//------------------------------------------------------------------------------
int parallel_tools::estimated_number_of_threads()
{
    auto& SMPToolsAPI = parallel::detail::parallel_impl::parallel_tools_api::instance();
    return SMPToolsAPI.estimated_number_of_threads();
}

//------------------------------------------------------------------------------
int parallel_tools::estimated_default_number_of_threads()
{
    auto& SMPToolsAPI = parallel::detail::parallel_impl::parallel_tools_api::instance();
    return SMPToolsAPI.estimated_default_number_of_threads();
}

//------------------------------------------------------------------------------
void parallel_tools::set_nested_parallelism(bool is_nested)
{
    auto& SMPToolsAPI = parallel::detail::parallel_impl::parallel_tools_api::instance();
    SMPToolsAPI.set_nested_parallelism(is_nested);
}

//------------------------------------------------------------------------------
bool parallel_tools::nested_parallelism()
{
    auto& SMPToolsAPI = parallel::detail::parallel_impl::parallel_tools_api::instance();
    return SMPToolsAPI.nested_parallelism();
}

//------------------------------------------------------------------------------
bool parallel_tools::is_parallel_scope()
{
    auto& SMPToolsAPI = parallel::detail::parallel_impl::parallel_tools_api::instance();
    return SMPToolsAPI.is_parallel_scope();
}

//------------------------------------------------------------------------------
bool parallel_tools::single_thread()
{
    auto& SMPToolsAPI = parallel::detail::parallel_impl::parallel_tools_api::instance();
    return SMPToolsAPI.single_thread();
}
