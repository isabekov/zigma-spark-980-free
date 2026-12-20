/* Regression test for zigma-map-render. Synthetic fixtures only; no vendor
 * maps or robot access.
 *
 * Includes the robot decoder so every fixture is also run through preview():
 * the renderer must accept exactly the maps the robot preview accepts. A cell
 * above 32767 is invalid: preview() rejects the map, so the renderer must exit
 * non-zero and leave no image (it once clamped such cells to white).
 *
 * Usage: test-map-render PATH/TO/zigma-map-render */
#define main maps_program_main
#include "../../../robot/src/zigma_maps.c"
#undef main
#include <assert.h>
#include <sys/wait.h>

/* Relo v6 map, 2x2 grid, one LZ4 literal block of four u16 cells (same
   layout as fixture() in src/robot/tests/test_map_formats.c). */
static void fixture(unsigned char *b, const uint16_t cells[4]) {
    memset(b, 0, 325);
    memcpy(b, "relo", 4);
    put32(b + 4, 6);
    put32(b + 8, 325);
    put32(b + 20, 1);
    unsigned char *g = b + 196;
    memcpy(g, "GRID", 4);
    put32(g + 4, 2);
    put32(g + 8, 129);
    double resolution = 0.05;
    memcpy(g + 16, &resolution, 8);
    put32(g + 40, 2);
    put32(g + 44, 2);
    put32(g + 76, 4);
    put32(g + 80, 9);
    g[120] = 0x80; /* token: 8 literal bytes, no match */
    for (int i = 0; i < 4; i++) {
        g[121 + 2 * i] = cells[i] & 255;
        g[122 + 2 * i] = cells[i] >> 8;
    }
}

static void write_map(const char *dir, const unsigned char *b) {
    char path[512];
    snprintf(path, sizeof path, "%s/MAP_1", dir);
    FILE *f = fopen(path, "wb");
    assert(f);
    assert(fwrite(b, 1, 325, f) == 325);
    assert(!fclose(f));
}

static bool preview_accepts(const char *dir) {
    int fd = open(dir, O_RDONLY | O_DIRECTORY);
    assert(fd >= 0);
    struct map m;
    assert(read_map(fd, 1, &m));
    close(fd);
    cJSON *p = preview(&m);
    bool accepted = p != NULL;
    free(m.data);
    cJSON_Delete(p);
    return accepted;
}

static int render(const char *bin, const char *dir, const char *out) {
    char map[512];
    snprintf(map, sizeof map, "%s/MAP_1", dir);
    pid_t pid = fork();
    assert(pid >= 0);
    if (!pid) {
        int null = open("/dev/null", O_WRONLY);
        dup2(null, 1);
        dup2(null, 2);
        execl(bin, bin, map, out, (char *)NULL);
        _exit(127);
    }
    int status;
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFEXITED(status));
    return WEXITSTATUS(status);
}

int main(int argc, char **argv) {
    assert(argc == 2);
    char dir[] = "/tmp/zigma-map-render-XXXXXX";
    assert(mkdtemp(dir));
    char out[512];
    snprintf(out, sizeof out, "%s/out.ppm", dir);
    legacy_preview_only = true; /* as zigma-map-render sets it */
    unsigned char b[325];

    /* Valid map: unknown, darkest, midpoint, lightest. */
    fixture(b, (const uint16_t[]){0, 1, 0x4000, 0x7fff});
    write_map(dir, b);
    assert(preview_accepts(dir));
    assert(render(argv[1], dir, out) == 0);
    FILE *f = fopen(out, "rb");
    assert(f);
    char header[16];
    assert(fread(header, 1, 11, f) == 11);
    assert(!memcmp(header, "P6\n2 2\n255\n", 11));
    unsigned char px[12], want[12] = {235, 238, 233, 1, 1, 1, 128, 128, 128, 255, 255, 255};
    assert(fread(px, 1, sizeof px, f) == sizeof px && fgetc(f) == EOF);
    assert(!memcmp(px, want, sizeof px));
    fclose(f);
    unlink(out);

    /* Invalid cells: one value just above the range, one at the top. */
    const uint16_t bad[] = {0x8000, 0xffff};
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        fixture(b, (const uint16_t[]){0, 1, 0x4000, bad[i]});
        write_map(dir, b);
        assert(!preview_accepts(dir));
        assert(render(argv[1], dir, out) == 1);
        assert(access(out, F_OK) != 0);
    }

    char map[512];
    snprintf(map, sizeof map, "%s/MAP_1", dir);
    unlink(map);
    rmdir(dir);
    puts("Map render: valid palette, invalid cells rejected like preview: PASS");
    return 0;
}
