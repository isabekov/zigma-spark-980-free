/* Host-side renderer for saved Zigma Spark 980 maps (relo files).
 *
 * Reuses the robot's own decoder (src/robot/src/zigma_maps.c, the
 * zigma-maps-arm program) by including it with its main() renamed, so the
 * format checks, checksum validation, LZ4 and Grid2D protobuf decoding are
 * exactly the ones the robot uses. Unlike `zigma-maps preview`, which
 * downsamples to at most 400x400 hex JSON, this writes the full-resolution
 * grid as a binary PPM (P6) image using the web UI's palette:
 *   value 0 (unknown)  -> rgb(235,238,233)
 *   value 1..32767     -> grey 1..255 (dark = occupied, light = free)
 *   value > 32767      -> invalid: the map is rejected, as `zigma-maps
 *                         preview` rejects it, and no image is written
 *
 * Usage: zigma-map-render MAPFILE OUT.ppm [SCALE]
 * Prints one line of metadata to stdout. Read-only; no robot access. */
#define main zigma_maps_program_main
#include "../../robot/src/zigma_maps.c"
#undef main
#include <libgen.h>

static bool read_header_id(const char *path, uint32_t *id, uint32_t *version) {
    unsigned char h[24];
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    bool ok = fread(h, 1, sizeof h, f) == sizeof h && !memcmp(h, "relo", 4);
    fclose(f);
    if (ok) {
        *version = u32(h + 4);
        *id = u32(h + 20);
    }
    return ok;
}

int main(int argc, char **argv) {
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: %s MAPFILE OUT.ppm [SCALE]\n", argv[0]);
        return 2;
    }
    unsigned scale = argc == 4 ? (unsigned)atoi(argv[3]) : 1;
    if (scale < 1 || scale > 16) {
        fprintf(stderr, "SCALE must be 1..16\n");
        return 2;
    }
    uint32_t id, version;
    if (!read_header_id(argv[1], &id, &version)) {
        fprintf(stderr, "%s: not a relo map file\n", argv[1]);
        return 1;
    }
    /* Accept every format the robot can preview (v0/v1/v4 included). */
    legacy_preview_only = true;

    char dpath[4096], bpath[4096];
    snprintf(dpath, sizeof dpath, "%s", argv[1]);
    snprintf(bpath, sizeof bpath, "%s", argv[1]);
    int dir = open(dirname(dpath), O_RDONLY | O_DIRECTORY);
    if (dir < 0) {
        perror("open dir");
        return 1;
    }
    struct map m;
    bool ok = read_named_map(dir, basename(bpath), id, &m);
    close(dir);
    if (!ok) {
        fprintf(stderr, "%s: decoder rejected file (relo v%u, header id %u)\n", argv[1], version,
                id);
        return 1;
    }

    size_t cells = (size_t)m.w * m.h;
    unsigned char *raw = malloc(cells * 2);
    if (!raw || !(m.protobuf ? v2_cells(&m, raw)
                             : lz4(m.data + m.grid + GRID_HEADER, m.packed, raw, cells * 2))) {
        fprintf(stderr, "%s: grid decode failed\n", argv[1]);
        return 1;
    }
    /* Same cell check as preview() in zigma_maps.c: a value above 32767 is
       not an occupancy, so reject the map instead of drawing it. Check the
       whole grid before opening OUT so a rejected map leaves no image. */
    for (size_t i = 0; i < cells; i++) {
        unsigned v = raw[2 * i] | (unsigned)raw[2 * i + 1] << 8;
        if (v > 32767) {
            fprintf(stderr, "%s: invalid cell value %u at x=%zu y=%zu\n", argv[1], v, i % m.w,
                    i / m.w);
            return 1;
        }
    }

    FILE *out = fopen(argv[2], "wb");
    if (!out) {
        perror(argv[2]);
        return 1;
    }
    fprintf(out, "P6\n%u %u\n255\n", m.w * scale, m.h * scale);
    unsigned char *row = malloc((size_t)m.w * scale * 3);
    size_t known = 0;
    for (uint32_t y = 0; y < m.h; y++) {
        for (uint32_t x = 0; x < m.w; x++) {
            size_t at = ((size_t)y * m.w + x) * 2;
            unsigned v = raw[at] | (unsigned)raw[at + 1] << 8;
            unsigned char rgb[3] = {235, 238, 233};
            if (v) {
                unsigned char g = (unsigned char)(1 + (v - 1) * 254u / 32766u);
                rgb[0] = rgb[1] = rgb[2] = g;
                known++;
            }
            for (unsigned s = 0; s < scale; s++)
                memcpy(row + ((size_t)x * scale + s) * 3, rgb, 3);
        }
        for (unsigned s = 0; s < scale; s++)
            fwrite(row, 3, (size_t)m.w * scale, out);
    }
    bool write_ok = !ferror(out);
    write_ok = !fclose(out) && write_ok;

    printf("version=%u id=%u saved_at=%u size=%ux%u resolution_m=%g known_cells=%zu "
           "revision=%s\n",
           version, id, m.stamp, m.w, m.h, m.resolution, known, m.revision);
    free(row);
    free(raw);
    free(m.data);
    return write_ok ? 0 : 1;
}
