# Parallel

[![CI](https://github.com/KhwarizmiAnalytix/Parallel/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/KhwarizmiAnalytix/Parallel/actions/workflows/ci.yml)
[![Toolchains](https://github.com/KhwarizmiAnalytix/Parallel/actions/workflows/toolchains.yml/badge.svg?branch=main)](https://github.com/KhwarizmiAnalytix/Parallel/actions/workflows/toolchains.yml)
[![Sanitizers](https://github.com/KhwarizmiAnalytix/Parallel/actions/workflows/sanitizers.yml/badge.svg?branch=main)](https://github.com/KhwarizmiAnalytix/Parallel/actions/workflows/sanitizers.yml)
[![Coverage](https://codecov.io/gh/KhwarizmiAnalytix/Parallel/branch/main/graph/badge.svg)](https://app.codecov.io/gh/KhwarizmiAnalytix/Parallel)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](CMakeLists.txt)
[![Platforms: Linux, macOS, Windows](https://img.shields.io/badge/platform-Linux%20%7C%20macOS%20%7C%20Windows-lightgrey.svg)](https://github.com/KhwarizmiAnalytix/Parallel/actions/workflows/ci.yml)
[![License: noncommercial or commercial](https://img.shields.io/badge/license-noncommercial%20%2F%20commercial-blue.svg)](LICENSE)

[Quick start](#quick-start-third-party-integration) · [Examples](Examples) · [Issues](https://github.com/KhwarizmiAnalytix/Parallel/issues)

**C++ parallel execution library**: map-reduce, task queues, thread pools, and pluggable **SMP backends** — **std::thread**, **OpenMP**, or **Intel TBB**.

A standalone, production-grade CMake package for any C++ project. No external runtime dependencies; backends are compile-time selectable.

## Quick Start (Third-Party Integration)

### Add to your CMake project

```cmake
# Option 1: Embedded (git submodule or downloaded)
add_subdirectory(Parallel)
target_link_libraries(MyApp PRIVATE Parallel::Parallel)

# Option 2: Installed package
find_package(Parallel CONFIG REQUIRED)
target_link_libraries(MyApp PRIVATE Parallel::Parallel)
```

### Use in C++

```cpp
#include "include/parallel.h"

// Map: process in parallel
std::vector<int> data(1'000'000);
parallel_tools::parallel_for(0, data.size(), /*grain=*/10'000,
    [&](size_t first, size_t last) {
        for (size_t i = first; i < last; ++i) data[i] *= 2;
    });

// Reduce: gather results in parallel
double sum_sq = parallel_tools::parallel_reduce(
    0, data.size(), /*grain=*/10'000, /*identity=*/0.0,
    [&](size_t first, size_t last, double init) {
        double partial = init;
        for (size_t i = first; i < last; ++i) partial += data[i] * data[i];
        return partial;
    },
    [](double a, double b) { return a + b; });
```

### Choose a backend

Set `PARALLEL_BACKEND` when configuring (default: `std`):

```bash
# Standard library threads (portable, default)
cmake -S . -B build

# Intel TBB work-stealing (recommended for CPU-bound workloads)
cmake -S . -B build -DPARALLEL_BACKEND=tbb

# OpenMP directives (integrate with OpenMP-heavy codebases)
cmake -S . -B build -DPARALLEL_BACKEND=openmp
```

All backends expose the same public API; backend selection is a build-time configuration.

---

## What You Get

**Public API**: Single include `"include/parallel.h"` pulls in all four classes:

| Class | Purpose | When to use |
|-------|---------|------------|
| `parallel_tools` | **Map-reduce on ranges** | 95% of cases; data-parallel iteration or fold |
| `threaded_callback_queue` | Async tasks with futures and dependencies | Fire-and-forget or DAG-structured work |
| `multi_threader` | Direct thread control with user data | Non-uniform work or per-thread state |
| `threaded_task_queue<R,Args>` | Fixed worker + stream I/O | Single function, many invocations |

**Guarantees**:
- **Thread-safe**: `threaded_callback_queue::push()` and `parallel_reduce()` are thread-safe; safe to call from multiple threads.
- **Exception-safe**: Exceptions in user functions propagate to the caller; partial results are cleaned up.
- **Deterministic reduces**: Combining function must be associative & commutative (order-independent); results are unaffected by thread scheduling.
- **Portable**: std::thread backend compiles everywhere; OpenMP and TBB are optional drop-ins.
- **Zero configuration**: Call `parallel_for()` or `parallel_reduce()` immediately—no initialization required (though `initialize(num_threads)` is available).

**Compile-time decisions** (not runtime branching):
- Which backend is active (`std`, `openmp`, `tbb`)
- C++ standard (20 or 23; default 20)
- Exceptions enabled or disabled (Parallel doesn't add exception handling, only respects it)

---

## Public API

```cpp
#include "include/parallel.h"
```

is the one include client code needs — it pulls in every public class (`parallel_tools`,
`multi_threader`, `threaded_callback_queue`, `threaded_task_queue`), described below. Nothing else
under `include/` should be included directly: `include/common/parallel_tools_impl.h`,
`include/common/parallel_tools_api.h`, `include/tools/parallel.h`'s `backend_type` enum (not to be
confused with the umbrella `include/parallel.h` — different file, same base name), and everything
under `include/openmp/`, `include/std_thread/`, `include/tbb/` are backend-selection machinery,
chosen automatically at compile time from `PARALLEL_BACKEND`. They live in the
`parallel::detail::parallel_impl` namespace; `detail` is the convention marker that nothing in it is
part of the public contract, and it can change shape without notice. (`parallel_tools_api`, the
internal singleton `parallel_tools` forwards to, is literally documented as "Internal API" in its own
test file — see [`Testing/Cxx/TestParallelToolsApi.cpp`](Testing/Cxx/TestParallelToolsApi.cpp) — for
exactly this reason.) The only other header worth including directly is
`include/common/parallel_export.h`, and only if you need the `PARALLEL_API`/`PARALLEL_VISIBILITY`
macros yourself (e.g. to export your own symbols consistently across a shared-library boundary).

### The one entry point: `parallel_tools`

Almost everything you want is one class, reached through the include above.

**Run something in parallel** — `parallel_for(first, last, grain, fn)` splits `[first, last)` into chunks
of about `grain` elements and runs `fn(chunk_first, chunk_last)` for each chunk across the active backend's
threads. `fn` is just a lambda:

```cpp
std::vector<int> data(1'000'000);
parallel_tools::parallel_for(0, data.size(), /*grain=*/1000,
    [&](size_t first, size_t last) {
        for (size_t i = first; i < last; ++i) data[i] *= 2;
    });
```

**Get a value back (reduce)** — `parallel_reduce(first, last, grain, identity, chunk_fn, combine_fn)` is the
same idea, but each chunk computes a partial result and every partial result is folded into one final value.
Two lambdas, no class to write:

```cpp
double sum_of_squares = parallel_tools::parallel_reduce(
    0, data.size(), /*grain=*/1000, /*identity=*/0.0,
    [&](size_t first, size_t last, double init) {          // reduce one chunk
        double partial = init;
        for (size_t i = first; i < last; ++i) partial += data[i] * data[i];
        return partial;
    },
    [](double a, double b) { return a + b; });              // combine two chunks' results
```

`combine_fn` must be associative and commutative (order-independent) — chunks finish in whatever order the
backend's scheduler picks. That's the whole map-reduce API: those two calls cover the large majority of use
cases.

A few more statics round out the class: `initialize(num_threads = 0)` (0 = auto-detect; call once, before
first use, if you want a specific thread count), `estimated_number_of_threads()`, `is_parallel_scope()`
(true when called from inside a worker thread), and `local_scope(config, lambda)` to temporarily override
thread count / backend / nested-parallelism for one call (restored afterward, even if `lambda` throws):

```cpp
parallel_tools::local_scope(parallel_tools::config{4}, [] { /* runs with 4 threads */ });
```

There is currently no way to query the active backend's name from `parallel_tools` itself (only the
internal `parallel_tools_api` exposes `get_backend()`) — backend selection is a build-time choice
(`PARALLEL_BACKEND`), not something client code is expected to branch on at runtime.

<details>
<summary><b>Advanced:</b> a functor class instead of a lambda, for per-thread setup or teardown</summary>

`parallel_for` also accepts a functor object instead of a lambda. Use this only when you need
`Initialize()` (called once per worker thread, before that thread's first chunk) or `Reduce()` (called
once, after every chunk everywhere has finished) — for example, per-thread scratch buffers that would be
wasteful to allocate per chunk:

```cpp
struct scale_by_two
{
    std::vector<int>& data;
    void operator()(size_t first, size_t last)
    {
        for (size_t i = first; i < last; ++i) data[i] *= 2;
    }
};

scale_by_two functor{data};
parallel_tools::parallel_for(0, data.size(), 1000, functor);
```

`parallel_reduce` is built entirely on top of `parallel_for` (a small wrapper functor and a mutex around
the combine step) — for most reductions it is simpler than writing this by hand.

</details>

---

## Advanced / other tools

The rest of the library is special-purpose; most callers never need it. All three are independent of
`parallel_tools` and, like it, already included by `include/parallel.h` — the per-class header column
below is only for reference (e.g. if you'd rather include just one class's header directly).

| Header | Class | Use it for |
|--------|-------|------------|
| `include/tools/multi_threader.h` | `multi_threader` | Running one function across N threads directly, or one function per thread |
| `include/tools/threaded_callback_queue.h` | `threaded_callback_queue` | Fire-and-forget or dependent async tasks, each returning a future-like handle |
| `include/tools/threaded_task_queue.h` | `threaded_task_queue<R, Args...>` | A fixed worker function fed a stream of inputs, producing a stream of outputs |

### `multi_threader` — direct thread control

Lower-level than `parallel_tools`: you get an explicit `thread_info` (with `thread_id`, `number_of_threads`,
and your `user_data`) per thread instead of a `[first, last)` range. Useful when the work isn't a uniform
range, or each thread needs to run *different* code (`set_multiple_method`).

```cpp
#include "include/parallel.h"

void worker(void* data)
{
    auto* info    = static_cast<multi_threader::thread_info*>(data);
    auto* counter = static_cast<std::atomic<int>*>(info->user_data);
    counter->fetch_add(1);
}

multi_threader* mt = multi_threader::create();   // heap-allocated; caller owns it
mt->set_number_of_threads(4);
std::atomic<int> counter{0};
mt->set_single_method(worker, &counter);
mt->single_method_execute();                     // blocks until all 4 threads finish
delete mt;
```

`create()` returns a raw, caller-owned pointer (its constructor is protected — this is the only way to
obtain an instance). `spawn_thread()`/`terminate_thread()` manage individual fire-and-forget threads
outside the single/multiple-method model.

### `threaded_callback_queue` — async tasks with dependencies

`push` enqueues any callable (function pointer, lambda, member-function pointer + object, ...) with its
arguments and returns immediately with a `shared_future`-like handle; the call runs on one of the queue's
worker threads. `get()` blocks until that task's result is ready.

```cpp
#include "include/parallel.h"

threaded_callback_queue queue;
queue.set_number_of_threads(4);                  // default is 1 — always set this

auto future = queue.push([](int x) { return x * x; }, 21);
int  result = queue.get(future);                 // blocks until ready; result == 441
```

`push_dependent(futures, f, args...)` enqueues `f` so it only runs after every future in `futures` has
completed — use it to build a task DAG without manual synchronization. `wait(futures)` blocks until a set
of futures are all done without retrieving their values. All public methods are thread-safe: multiple
threads may `push`/`get` on the same queue concurrently.

### `threaded_task_queue<R, Args...>` — worker-function stream processing

For the common case of "one fixed function, many calls, executed off the calling thread": construct once
with the worker function, then `push` inputs and `pop`/`try_pop` outputs.

```cpp
#include "include/parallel.h"

auto worker = [](int x) { return x * 2; };
threaded_task_queue<int, int> queue(worker, /*strict_ordering=*/true, /*buffer_size=*/-1,
                                     /*max_concurrent_tasks=*/4);
queue.push(5);
int result = 0;
queue.pop(result);                               // blocks until ready; result == 10
```

`strict_ordering` (default `true`) makes `pop`/`try_pop` return results in push order, dropping nothing;
set it `false` to always get the *latest* available result, which lets `buffer_size` discard stale queued
(not-yet-started) inputs once the queue backs up. There is a `threaded_task_queue<void, Args...>`
specialization for fire-and-forget workers (no `pop`, only `push`/`is_empty`/`flush`).

---

## Layout

Library sources live under `include/` (the include root stays the repository root, so consumers
use `#include "include/parallel.h"` etc.); `Testing/` stays at the repository root:

- `CMakeLists.txt` — `PARALLEL_ENABLE_*`; backend from `Cmake/parallel_backend.cmake`.
- `BUILD.bazel` — `//:Parallel`; backend sources via `select`.
- `include/parallel.h` — the public umbrella include (see "Public API" above).
- `include/common/`, `include/tools/` — backend-agnostic core.
- `include/std_thread/`, `include/openmp/`, `include/tbb/` — backend code.
- `Testing/Cxx/` — tests and benchmarks (built only standalone).

---

## CMake options

### Backend (single control point)

| CMake variable | Default | Values |
|----------------|---------|--------|
| `PARALLEL_BACKEND` | `std` | `std`, `openmp`, `tbb` — mutually exclusive; drives `PARALLEL_ENABLE_OPENMP` / `PARALLEL_ENABLE_TBB` |

See [`Cmake/parallel_backend.cmake`](Cmake/parallel_backend.cmake) for how flags are forced when switching backend.

### Feature and toolchain

| CMake variable | Default | Summary |
|----------------|---------|---------|
| `PARALLEL_LTO_MODE` | Build-type dependent | `off`, `thin`, `full`, `ipo`, or `auto`; non-Debug performance builds default to `auto` |
| `PARALLEL_ENABLE_COVERAGE` | OFF | Coverage |
| `PARALLEL_ENABLE_TESTING` | ON | Tests |
| `PARALLEL_ENABLE_EXAMPLES` | OFF | Examples |
| `PARALLEL_ENABLE_GTEST` | ON | GoogleTest |
| `PARALLEL_ENABLE_BENCHMARK` | ON | Google Benchmark |
| `PARALLEL_ENABLE_ICECC` / `PARALLEL_ENABLE_CACHE` / `PARALLEL_ENABLE_CLANGTIDY` / … | see `CMakeLists.txt` | Tooling |

### `CACHE STRING`

| CMake variable | Default | Notes |
|----------------|---------|-------|
| `PARALLEL_CXX_STANDARD` | 20 | `20`, `23` |
| `PARALLEL_SANITIZER_TYPE` | address | if sanitizer ON |
| `PARALLEL_LINKER_CHOICE` | default | linker |
| `PARALLEL_CACHE_BACKEND` | none | compiler cache |

CMake requires version 3.24 or newer. Compiler minimums follow the selected
standard, matching LinearAlgebra:

| C++ standard | GCC | LLVM Clang | AppleClang | MSVC |
| --- | --- | --- | --- | --- |
| 17 | 9.1 | 9 | 11 | 19.14 |
| 20 | 10 | 11 | 13 | 19.29 |
| 23 | 11 | 17 | 15 | 19.34 |

Compiler requirements are checked on every configure. Tests default to ON
for standalone builds and follow `BUILD_TESTING` when the host sets it;
`BUILD_TESTING=OFF` disables this project's tests even if its own testing
option is ON. Coverage and sanitizers apply to this project's targets,
and disable LTO while enabled. Compiler caches and Icecream are configured
per target; an explicitly selected cache must be installed.

Run CMake configuration regression checks with
`python3 Testing/CMake/check_configurations.py`.


Thread API macros (`PARALLEL_HAS_PTHREADS` / `PARALLEL_HAS_WIN32_THREADS`) are set from `threads.cmake`.

---

## CI

[`.github/workflows/`](.github/workflows/): `ci.yml` — a `cmake` job covering Debug **and** Release on every
platform (gcc + clang on Linux, AppleClang on macOS, MSVC on Windows; 8 jobs), a `cmake-backends` job covering the
OpenMP and TBB backends across all three platforms and both build types (12 jobs, each asserting via
`CMakeCache.txt` that the backend was actually enabled rather than silently falling back to `std`), and a Bazel
build+test job (Linux only). `coverage.yml` (gcov/gcovr line-coverage report, threshold-gated, uploaded to
Codecov), `lint.yml` (codespell, `clang-format --dry-run`, and a `clang-tidy` build — see below), and
`sanitizers.yml` (ASan/UBSan; advisory — see note below).

Reproduce coverage locally:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DPARALLEL_ENABLE_COVERAGE=ON -DPARALLEL_ENABLE_BENCHMARK=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
gcovr --root . --exclude '.*/ThirdParty/.*' --exclude '.*/Testing/.*' --exclude '.*/build/.*' --html --html-details -o build/coverage/index.html
```

### Linting

[`lintrunner`](https://github.com/suo/lintrunner) (config: [`.lintrunner.toml`](.lintrunner.toml)) is
the single entry point for every lint in this repo — clang-format, clang-tidy, codespell, cmake-format,
cmakelint, GitHub Actions validation (`actionlint`), Bazel `WORKSPACE`/`.bzl` checks, trailing
whitespace/tabs/final-newline, quoted-vs-angle-bracket third-party includes, and `ruff` for `Scripts/`:

```sh
pip install lintrunner lint-tool
lintrunner init   # downloads/pins clang-format, actionlint, and the pip-based linters
lintrunner        # check everything
lintrunner -a     # apply every auto-fixable finding (formatters) in place
```

`CLANGTIDY` needs a build first (it reads `compile_commands.json`):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DPARALLEL_ENABLE_TESTING=ON -DPARALLEL_ENABLE_BENCHMARK=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build --parallel
lintrunner --take CLANGTIDY
```

[`.clang-format`](.clang-format) (Google-based, 4-space indent, Allman braces, 100-column) and
[`.clang-tidy`](.clang-tidy) (bugprone/modernize/readability/misc, curated) are also wired directly into
the CMake build via `PARALLEL_ENABLE_CLANGTIDY` (`-fix-errors -fix` too, with `PARALLEL_ENABLE_FIX=ON` —
review the diff before committing), independent of lintrunner, so clang-tidy runs as part of any build
that turns it on, not just CI.

> **Note:** `sanitizers.yml` is advisory (non-blocking, timeout-bounded). AddressSanitizer builds
> cleanly but a full `ParallelCxxTests` run has been observed to hang (a spin-wait likely made
> pathological by ASan's instrumentation slowdown) — UndefinedBehaviorSanitizer is clean. This is
> a known open issue to investigate separately; it is not currently blocking CI.

---

## Bazel flags

Starlark: [`bazel/parallel.bzl`](bazel/parallel.bzl). `config_setting` names live in [`bazel/BUILD.bazel`](bazel/BUILD.bazel).

### SMP backends (CMake `PARALLEL_BACKEND` parity)

| Define | `config_setting` | Effect |
|--------|------------------|--------|
| `parallel_backend` | `openmp` → `//bazel:parallel_backend_openmp`; `tbb` → `//bazel:parallel_backend_tbb` | Same role as CMake `PARALLEL_BACKEND`: selects OpenMP vs TBB vs the default **std** thread backend (no `config_setting` matches → each `select()`'s `//conditions:default` branch). |
| `parallel_enable_openmp` | `//bazel:enable_openmp` | **Legacy** alias: `PARALLEL_HAS_OPENMP=1` when `parallel_backend` is not already `openmp`. |
| `parallel_enable_tbb` | `//bazel:parallel_enable_tbb` | **Legacy** alias: `PARALLEL_HAS_TBB=1` when `parallel_backend` is not already `tbb`. |

`parallel.bzl` and `BUILD.bazel` use Skylib `selects.with_or` so **`parallel_backend=*` OR the matching legacy `parallel_enable_*`** turns on the same backend. If both OpenMP and TBB flags were true, TBB source selection wins (avoid that — match CMake exclusivity).

`.bazelrc` provides named configs so backend selection reads the same way as CMake's `-DPARALLEL_BACKEND=`: **`bazel build --config=openmp`** sets `parallel_backend=openmp`; **`bazel build --config=tbb`** sets `parallel_backend=tbb`.

### Platform threads

`PARALLEL_HAS_PTHREADS` / `PARALLEL_HAS_WIN32_THREADS` are chosen in `parallel.bzl` from `@platforms//os:windows` vs default (no `define`).

### CMake-only

Benchmarks and tests aren't gated behind a define on the Bazel side — benchmark targets are generated per `Benchmark*.cpp` file and built on request (`bazel build //Testing/Cxx:benchmark_<name>`), and the GoogleTest-based `ParallelCxxTests` target always links gtest. `PARALLEL_CXX_STANDARD` is fixed at `c++20` in `parallel.bzl` rather than configurable. LTO, coverage, sanitizers, linker/cache, spell, Valgrind — **CMake only**.

### Reproducing CI with the setup helper

CI and local builds use the documented dotted actions and named options from
`python Scripts/setup.py --help`:

```sh
python Scripts/setup.py config.build.test.release.ninja.clang --build-dir build
python Scripts/setup.py install.release --build-dir build --install-prefix install
python Scripts/setup.py config.build.test --build-dir build-debug --compiler clang-cl --build-type Debug --testing on --benchmark off
```

Only declared options are accepted. Tool commands, raw build-system arguments,
and a `--` argument separator are rejected. Paths, backend selections, GPU
architectures, test filters, and installation settings have named options in
the usage text. `--source-dir` selects a dependency or installed-package consumer
project. `verifycache --build-dir build --target TARGET` checks the launcher and
clean-rebuild cache hits. `verifytoolchain` checks the compiler selected by Ninja.
Run Windows Ninja builds in a Visual Studio developer environment.

Bazel CI uses the same action style and the options listed by
`python Scripts/setup_bazel.py --help`, for example:

```sh
python Scripts/setup_bazel.py build.test --target //Testing/... --compiler default --test-output errors
```

## Related projects

- [Graph](https://github.com/KhwarizmiAnalytix/Graph): dependency graphs and parallel execution
- [Vectorization](https://github.com/KhwarizmiAnalytix/Vectorization): vectorized expressions on CPU and GPU
- [ParallelCommunicator](https://github.com/KhwarizmiAnalytix/ParallelCommunicator): communication between processes

## License

<!-- license:begin (managed by lint-tool license) -->
Dual licensed:

- **Free for noncommercial use**, including research, study and academic work, under [PolyForm-Noncommercial-1.0.0](LICENSE).
- **Commercial use requires a commercial licence** from XSigma: <licensing@xsigma.co.uk>.

Third-party material keeps its own licence.
<!-- license:end -->
