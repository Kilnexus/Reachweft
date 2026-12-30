/*
 * GraphReachability 0.1.0 public API, published in the Reachweft repository.
 * The repository name does not change the CMake package, header path or
 * greach_ symbol namespace. See README.md.
 */
#ifndef KILNEXUS_GRAPH_REACHABILITY_H
#define KILNEXUS_GRAPH_REACHABILITY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif /* KILNEXUS_GRAPH_REACHABILITY_H */

/*
 * Independent C11 directed-graph reachability closure.
 *
 * Input is only a caller-owned byte matrix and a vertex count:
 *   matrix[i * vertex_count + j] != 0  means directed edge i -> j.
 * The matrix is row-major and is modified in place.  Input elements are truth
 * values.  The implementation keeps the original k/i/j matrix-closure loop
 * and its byte operations; it does not normalize all input entries to 0/1
 * before running and does not canonicalize entries the loop does not write.
 * The loop writes exactly 1 whenever it writes an entry, so:
 *   - a 0/1 adjacency matrix produces an exact 0/1 closure matrix;
 *   - a pre-existing nonzero byte may remain its original value when the loop
 *     does not write that pair (e.g. n=2, [0,7,0,0] stays [0,7,0,0]);
 *   - a pre-existing nonzero byte may be overwritten with 1 when the loop does
 *     write that pair (e.g. n=1, [7] becomes [1]).
 * Callers must interpret every result byte with nonzero = reachable; do not
 * require all reachable bytes to equal 1 and do not assume raw nonzero bytes
 * (including self-loop bytes) are byte-preserved.  Bytes the loop does not
 * write are left unchanged; bytes outside n*n are never touched.  A self-loop's
 * truth value is preserved: a nonzero input diagonal stays nonzero (possibly
 * normalized to 1 when written), while a zero diagonal can become nonzero only
 * through a genuine directed cycle.
 *
 * The operation is exactly the Warshall-style matrix closure:
 *
 *   for k: for i if reach[i,k]: for j if reach[k,j]: reach[i,j] = 1
 *
 * It computes reachability by a non-empty path.  A diagonal entry is nonzero
 * only when the input matrix already contains that self-loop or the vertex lies
 * on a directed cycle; this function never adds reflexive (zero-length)
 * reachability.  Caller-supplied self-loop truth is preserved as described
 * above.
 *
 * No allocation, globals, callbacks, file access, source text, symbols,
 * tokens, JSON or rules are involved.  The functions are reentrant for
 * distinct matrices and thread-safe.
 *
 * Status contract and failure precedence:
 *   OK                    closure computed; matrix_bytes was at least n*n.
 *   SIZE_OVERFLOW         n*n cannot be represented as size_t.
 *   INVALID_ARGUMENT      NULL output pointer, or NULL matrix with n > 0.
 *   BUFFER_TOO_SMALL      matrix_bytes < n*n.
 *
 * greach_closure validates before any read-modify-write of matrix,
 * in this fixed order:
 *   1. SIZE_OVERFLOW     n*n is not representable (even when matrix == NULL);
 *   2. INVALID_ARGUMENT  n > 0 and matrix == NULL;
 *   3. BUFFER_TOO_SMALL  matrix_bytes < n*n.
 * In particular, closure(NULL, n=2^32, bytes=0) returns SIZE_OVERFLOW on a
 * 64-bit size_t (2^32 * 2^32 overflows), while closure(NULL, 1, 0) returns
 * INVALID_ARGUMENT.  A non-OK status leaves every caller matrix byte untouched;
 * a caller must not interpret a failed return as an acyclic/empty closure.
 * For vertex_count == 0, matrix may be NULL, matrix_bytes may be 0, and the call
 * succeeds as a no-op (extra capacity is also allowed).
 *
 * For greach_required_bytes, out_bytes == NULL is checked first
 * (INVALID_ARGUMENT), then n*n overflow (SIZE_OVERFLOW); *out_bytes is not
 * written on failure.
 */

typedef enum greach_status {
    GREACH_OK = 0,
    GREACH_ERROR_INVALID_ARGUMENT = 1,
    GREACH_ERROR_SIZE_OVERFLOW = 2,
    GREACH_ERROR_BUFFER_TOO_SMALL = 3
} greach_status;

/*
 * Compute n*n with overflow checking.  out_bytes == NULL is rejected as
 * INVALID_ARGUMENT before the n*n overflow check.  On OK, *out_bytes is set to
 * the required matrix capacity.  *out_bytes is not written on failure.
 */
greach_status greach_required_bytes(size_t vertex_count,
                                                          size_t *out_bytes);

/*
 * Compute the non-empty-path reachability closure in place.
 * matrix_bytes is the caller's usable capacity at matrix.  See the status
 * contract and fixed failure precedence above (overflow, then NULL matrix, then
 * capacity).  Validation happens before any read-modify-write of matrix, and
 * success does not imply all reachable result bytes equal 1 for non-0/1 input;
 * interpret results by nonzero.
 */
greach_status greach_closure(unsigned char *matrix,
                                                  size_t vertex_count,
                                                  size_t matrix_bytes);

/* Stable human-readable name for a status; never NULL. */
const char *greach_status_name(greach_status status);

#ifdef __cplusplus
}
#endif

#endif
