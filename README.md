# Reachweft

Reachweft is the repository for **GraphReachability 0.1.0**, a small ISO C11
library for directed-graph reachability closure. The repository name is
Reachweft; the CMake package, target, header path, type, and C symbol namespace
remain `GraphReachability`, `<graph-reachability/reachability.h>`,
`greach_status`, and `greach_` so this publication does not break the library's
existing public API.

The library is a general algorithm unit: the caller supplies a row-major byte
matrix and vertex count, and receives the in-place non-empty-path reachability
closure. It does not extract call edges or symbols from any product, and it
does not depend on source positions, rules, or analysis state.

## Public API

The public header is
[`include/graph-reachability/reachability.h`](include/graph-reachability/reachability.h).
The implementation is [`src/reachability.c`](src/reachability.c) and uses only
the C11 standard headers `<stddef.h>` and `<stdint.h>`.

```c
typedef enum greach_status {
    GREACH_OK = 0,
    GREACH_ERROR_INVALID_ARGUMENT = 1,
    GREACH_ERROR_SIZE_OVERFLOW = 2,
    GREACH_ERROR_BUFFER_TOO_SMALL = 3
} greach_status;

greach_status greach_required_bytes(size_t vertex_count, size_t *out_bytes);
greach_status greach_closure(unsigned char *matrix,
                             size_t vertex_count,
                             size_t matrix_bytes);
const char *greach_status_name(greach_status status);
```

CMake usage:

```cmake
find_package(GraphReachability 0.1.0 EXACT CONFIG REQUIRED)
target_link_libraries(my_tool PRIVATE GraphReachability::GraphReachability)
```

### Contract

- The input is a caller-owned row-major byte matrix: `matrix[i*n+j] != 0` means
  a directed edge `i -> j`; `matrix_bytes` is the caller's usable capacity at
  `matrix`. The matrix is modified in place and closure is by a **non-empty
  path**. A diagonal entry is zero for an acyclic graph; a self-loop or directed
  cycle makes it nonzero. No reflexive (zero-length) reachability is added.
- The implementation keeps the `k/i/j` Warshall matrix-closure loop and byte
  operations. Input elements are truth values; it does not normalize all input
  entries to 0/1 and does not canonicalize bytes the loop does not write.
  Whenever the loop writes an entry, it writes exactly `1`. A 0/1 matrix yields
  an exact 0/1 closure. A pre-existing nonzero byte may remain its original
  value when the loop does not write that pair, and may become `1` when the loop
  writes it. Callers must interpret every result byte as nonzero = reachable and
  must not assume raw nonzero bytes are preserved or that only 0/1 appear.
  Bytes outside `n*n` are never touched.
- `greach_required_bytes(n, out)` computes `n*n` with overflow checking.
  `out == NULL` is rejected first (`GREACH_ERROR_INVALID_ARGUMENT`), then
  overflow (`GREACH_ERROR_SIZE_OVERFLOW`). `*out` is not written on failure.
- `greach_closure` validation order before any read-modify-write:
  1. `GREACH_ERROR_SIZE_OVERFLOW` if `n*n` is not representable as `size_t`
     (even when `matrix == NULL`);
  2. `GREACH_ERROR_INVALID_ARGUMENT` if `n > 0` and `matrix == NULL`;
  3. `GREACH_ERROR_BUFFER_TOO_SMALL` if `matrix_bytes < n*n`.
  **Every non-OK return leaves every caller matrix byte untouched; a failed
  closure must not be interpreted as an acyclic/empty closure.** `n == 0` with
  `matrix == NULL` and `matrix_bytes == 0` succeeds as a no-op; extra capacity
  beyond `n*n` is allowed.
- `greach_status_name` returns a stable non-null human-readable name (`"OK"`,
  `"INVALID_ARGUMENT"`, `"SIZE_OVERFLOW"`, `"BUFFER_TOO_SMALL"`, `"UNKNOWN"` for
  unknown values). It never returns NULL.
- No allocation, global state, callbacks, file access, source text, symbols,
  tokens, JSON, or rules are involved. The functions are reentrant for distinct
  matrices.

## Requirements

- ISO C11 compiler.
- CMake 3.16 or newer; CTest for tests.
- Ninja 1.12.0 is used in the documented commands but is not required.
- No runtime dependencies.

Verified on Windows x86-64 with GCC 15.2.0, CMake 3.29.2, Ninja 1.12.0, and a
Release static build.

## Build, test, and install

From the repository root:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix <prefix>
```

The library target is `GraphReachability`, with build-tree alias
`GraphReachability::GraphReachability`. The installed package is
`GraphReachability 0.1.0` (`ExactVersion`). GNU/Clang builds use
`-Wall -Wextra -Wpedantic -Werror -pedantic-errors`; the core is ISO C11 with
extensions disabled and a static library.

## Consuming an installed prefix

```cmake
find_package(GraphReachability 0.1.0 EXACT CONFIG REQUIRED)
add_executable(my_tool main.c)
target_link_libraries(my_tool PRIVATE GraphReachability::GraphReachability)
```

Configure with `-DCMAKE_PREFIX_PATH=<prefix>`. Installed layout:

```text
<prefix>/include/graph-reachability/reachability.h
<prefix>/lib/libGraphReachability.a
<prefix>/lib/cmake/GraphReachability/GraphReachabilityConfig.cmake
<prefix>/lib/cmake/GraphReachability/GraphReachabilityTargets.cmake
```

The package is relocatable. The example in
[`consumers/closure-consumer`](consumers/closure-consumer) uses an installed
prefix:

```sh
cmake -S consumers/closure-consumer -B build-consumer -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<prefix>
cmake --build build-consumer
ctest --test-dir build-consumer --output-on-failure
```

## Tests

`tests/test_reachability.c` reports:

```text
PASS checks=132224 exhaustive_graphs=66067
```

It covers exhaustive graphs on 0..4 vertices, self-loops and acyclic graphs,
disconnected graphs, nonzero raw byte truth values, large sparse input, safety
and capacity validation, and failure precedence.

Run a single test with:

```sh
ctest --test-dir build -R '^reachweft\.test$' --output-on-failure
```

## Limits

- Only the directed graph's non-empty-path reachability closure over a
  caller-owned byte matrix. No call-graph extraction, SCC/Tarjan grouping,
  reflexive closure, source positions, allocation, I/O, or rule verdicts.
- Raw nonzero bytes are truth values; only bytes written by the loop become
  `1`, and callers interpret nonzero as reachable.
- Only Windows x86-64 with GCC 15.2.0, CMake 3.29.2, Ninja 1.12.0, and a Release
  static build have been verified. MSVC, Clang, shared libraries, and other
  architectures are not verified.

## License

No license has been selected for this repository. No `LICENSE` file is included.
Publication makes the source viewable; it does not by itself grant a license to
use, copy, modify, or redistribute it. No third-party code is bundled.
