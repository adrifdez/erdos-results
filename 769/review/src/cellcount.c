#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DIM 8
#define MAX_CELLS (1LL << 31)

typedef struct {
    const char *data;
    size_t len;
    size_t pos;
    long line;
} Reader;

static char *slurp(const char *path, size_t *out_len) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    size_t cap = 1 << 20, len = 0;
    char *buf = malloc(cap + 1);
    for (;;) {
        if (len == cap) {
            cap *= 2;
            buf = realloc(buf, cap + 1);
        }
        size_t got = fread(buf + len, 1, cap - len, fp);
        if (got == 0) break;
        len += got;
    }
    fclose(fp);
    buf[len] = '\0';
    *out_len = len;
    return buf;
}

static int read_line_ints(Reader *rd, long long *vals, int max_vals, int *count) {
    if (rd->pos >= rd->len) return 0;
    size_t end = rd->pos;
    while (end < rd->len && rd->data[end] != '\n') end++;
    rd->line++;
    int k = 0;
    size_t i = rd->pos;
    while (i < end) {
        char ch = rd->data[i];
        if (ch == ' ' || ch == '\t' || ch == '\r') {
            i++;
            continue;
        }
        int negative = 0;
        if (ch == '-') {
            negative = 1;
            i++;
        }
        if (i >= end || !isdigit((unsigned char)rd->data[i])) return -1;
        long long v = 0;
        int digits = 0;
        while (i < end && isdigit((unsigned char)rd->data[i])) {
            v = v * 10 + (rd->data[i] - '0');
            if (++digits > 15) return -1;
            i++;
        }
        if (i < end && rd->data[i] != ' ' && rd->data[i] != '\t' && rd->data[i] != '\r') return -1;
        if (k >= max_vals) return -2;
        vals[k++] = negative ? -v : v;
    }
    *count = k;
    rd->pos = end < rd->len ? end + 1 : end;
    return 1;
}

static int fail(const char *path, const char *msg, long line) {
    printf("FAIL %s line=%ld %s\n", path, line, msg);
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "usage: %s <file> <n> <expected_residue>\n", argv[0]);
        return 2;
    }
    const char *path = argv[1];
    int dim = atoi(argv[2]);
    long long expected_residue = atoll(argv[3]);
    if (dim < 1 || dim > MAX_DIM) return fail(path, "bad dimension argument", 0);
    long long modulus = (1LL << dim) - 1;

    size_t len = 0;
    char *data = slurp(path, &len);
    if (!data) return fail(path, "cannot read file", 0);
    Reader rd = {data, len, 0, 0};

    long long header[4];
    int cnt = 0;
    if (read_line_ints(&rd, header, 4, &cnt) != 1 || cnt != 3) return fail(path, "bad header", rd.line);
    long long hdim = header[0], side = header[1], size = header[2];
    if (hdim != dim) return fail(path, "header dimension mismatch", rd.line);
    if (side < 1) return fail(path, "nonpositive side", rd.line);
    if (size < 1) return fail(path, "nonpositive size", rd.line);

    long long cells = 1;
    for (int i = 0; i < dim; i++) {
        cells *= side;
        if (cells > MAX_CELLS) return fail(path, "grid too large for bitmap", rd.line);
    }
    uint8_t *grid = calloc((size_t)cells, 1);
    if (!grid) return fail(path, "out of memory", 0);

    long long stride[MAX_DIM];
    stride[dim - 1] = 1;
    for (int i = dim - 2; i >= 0; i--) stride[i] = stride[i + 1] * side;

    long long cube_count = 0;
    long long volume_sum = 0;
    long long vals[MAX_DIM + 2];
    for (;;) {
        int status = read_line_ints(&rd, vals, MAX_DIM + 2, &cnt);
        if (status == 0) break;
        if (status < 0) return fail(path, "unparsable cube line", rd.line);
        if (cnt == 0) {
            if (rd.pos < rd.len) return fail(path, "blank line before end of file", rd.line);
            break;
        }
        if (cnt != dim + 1) return fail(path, "wrong number of fields", rd.line);
        long long t = vals[dim];
        if (t < 1) return fail(path, "nonpositive cube side", rd.line);
        for (int i = 0; i < dim; i++) {
            if (vals[i] < 0 || vals[i] + t > side) return fail(path, "cube outside [0,s)^n", rd.line);
        }
        cube_count++;
        long long vol = 1;
        for (int i = 0; i < dim; i++) vol *= t;
        volume_sum += vol;

        long long base = 0;
        for (int i = 0; i < dim; i++) base += vals[i] * stride[i];
        int offs[MAX_DIM] = {0};
        for (;;) {
            long long idx = base;
            for (int i = 0; i < dim; i++) idx += offs[i] * stride[i];
            if (grid[idx] == 255) return fail(path, "cell count saturated", rd.line);
            grid[idx]++;
            int j = dim - 1;
            while (j >= 0) {
                if (++offs[j] < t) break;
                offs[j] = 0;
                j--;
            }
            if (j < 0) break;
        }
    }
    if (rd.pos < rd.len) return fail(path, "trailing content", rd.line);

    long long zero_cells = 0, multi_cells = 0;
    for (long long c = 0; c < cells; c++) {
        if (grid[c] == 0) zero_cells++;
        else if (grid[c] > 1) multi_cells++;
    }
    long long residue = size % modulus;
    int ok = 1;
    char why[256] = "";
    if (cube_count != size) {
        ok = 0;
        snprintf(why + strlen(why), sizeof why - strlen(why), " count_mismatch");
    }
    if (residue != expected_residue) {
        ok = 0;
        snprintf(why + strlen(why), sizeof why - strlen(why), " residue_mismatch");
    }
    if (multi_cells) {
        ok = 0;
        snprintf(why + strlen(why), sizeof why - strlen(why), " overlap");
    }
    if (zero_cells) {
        ok = 0;
        snprintf(why + strlen(why), sizeof why - strlen(why), " gap");
    }
    if (volume_sum != cells) {
        ok = 0;
        snprintf(why + strlen(why), sizeof why - strlen(why), " volume_mismatch");
    }
    printf("%s %s n=%d s=%lld header_size=%lld cubes=%lld residue=%lld expected=%lld volume=%lld cells=%lld zero=%lld multi=%lld%s\n",
           ok ? "PASS" : "FAIL", path, dim, side, size, cube_count, residue, expected_residue, volume_sum, cells,
           zero_cells, multi_cells, why);
    free(grid);
    free(data);
    return ok ? 0 : 1;
}
