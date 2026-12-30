#include <graph-reachability/reachability.h>

#include <stdint.h>

greach_status greach_required_bytes(size_t vertex_count,
                                                          size_t *out_bytes) {
    if (!out_bytes) return GREACH_ERROR_INVALID_ARGUMENT;
    if (vertex_count != 0 && vertex_count > SIZE_MAX / vertex_count) {
        return GREACH_ERROR_SIZE_OVERFLOW;
    }
    *out_bytes = vertex_count * vertex_count;
    return GREACH_OK;
}

greach_status greach_closure(unsigned char *matrix,
                                                  size_t vertex_count,
                                                  size_t matrix_bytes) {
    size_t required = 0;
    greach_status status =
        greach_required_bytes(vertex_count, &required);
    if (status != GREACH_OK) return status;
    if (vertex_count != 0 && !matrix) {
        return GREACH_ERROR_INVALID_ARGUMENT;
    }
    if (matrix_bytes < required) {
        return GREACH_ERROR_BUFFER_TOO_SMALL;
    }
    if (vertex_count == 0) return GREACH_OK;

    /* Keep the original matrix-closure loop order and byte semantics; no
       Tarjan/SCC or reflexive-closure step belongs in this algorithm unit. */
    for (size_t k = 0; k < vertex_count; ++k) {
        for (size_t i = 0; i < vertex_count; ++i) {
            if (!matrix[i * vertex_count + k]) continue;
            for (size_t j = 0; j < vertex_count; ++j) {
                if (matrix[k * vertex_count + j]) {
                    matrix[i * vertex_count + j] = 1;
                }
            }
        }
    }
    return GREACH_OK;
}

const char *greach_status_name(greach_status status) {
    switch (status) {
    case GREACH_OK: return "OK";
    case GREACH_ERROR_INVALID_ARGUMENT: return "INVALID_ARGUMENT";
    case GREACH_ERROR_SIZE_OVERFLOW: return "SIZE_OVERFLOW";
    case GREACH_ERROR_BUFFER_TOO_SMALL: return "BUFFER_TOO_SMALL";
    default: return "UNKNOWN";
    }
}
