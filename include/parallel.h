// SPDX-FileCopyrightText: Copyright (c) 2025-2026 XSigma
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 OR LicenseRef-Commercial

/**
 * @file parallel.h
 * @brief Single umbrella include for the Parallel library's public API.
 *
 * `#include "include/parallel.h"` pulls in everything a client needs:
 *
 * - parallel_tools   — the main entry point: parallel_for() / parallel_reduce()
 * - multi_threader          — direct thread control (advanced)
 * - threaded_callback_queue — async tasks with dependencies (advanced)
 * - threaded_task_queue     — worker-function stream processing (advanced)
 *
 * See the "Public API" section of the repository README for usage examples of each.
 *
 * Not to be confused with include/tools/parallel.h, which is an internal header (it declares
 * the backend_type enum used by the backend-selection machinery) — this file is the one meant
 * for `#include`.
 */

#pragma once

#include "include/tools/multi_threader.h"
#include "include/tools/parallel_tools.h"
#include "include/tools/threaded_callback_queue.h"
#include "include/tools/threaded_task_queue.h"
