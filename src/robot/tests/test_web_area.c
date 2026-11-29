#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>
/* Multi-area cleaning through the agent: exact helper arguments, limits per app-server profile. */
static char status_path[512], log_path[512];

static void status(const char *profile, const char *work) {
    char s[512];
    long now = (long)time(NULL);
    snprintf(s, sizeof s,
             "{\"observed_at\":%ld,\"app_server_profile\":\"%s\",\"working_status\":\"%s\","
             "\"error\":\"NoError\"}",
             now, profile, work);
    assert(atomic_write(status_path, s));
}

static char *calls(void) {
    static char b[1024];
    memset(b, 0, sizeof b);
    FILE *f = fopen(log_path, "r");
    if (!f)
        return b;
    size_t n = fread(b, 1, sizeof b - 1, f);
    (void)n;
    fclose(f);
    unlink(log_path);
    return b;
}

int main(int argc, char **argv) {
    if (argc >= 5 && (argc - 1) % 4 == 0) {
        FILE *f = fopen(getenv("AREA_TEST_LOG"), "a");
        assert(f);
        for (int i = 1; i < argc; i++)
            fprintf(f, "%s%s", argv[i], i + 1 < argc ? " " : "\n");
        fclose(f);
        return 0;
    }
    char dir[] = "/tmp/web-area-XXXXXX";
    assert(mkdtemp(dir));
    snprintf(data_dir, sizeof data_dir, "%s", dir);
    char map_path[512];
    snprintf(map_path, sizeof map_path, "%s/map.json", dir);
    snprintf(status_path, sizeof status_path, "%s/status.json", dir);
    snprintf(log_path, sizeof log_path, "%s/calls", dir);
    setenv("AREA_TEST_LOG", log_path, 1);
    const char *raw = "{\"available\":true,\"map_id\":\"11\",\"width\":205,\"height\":249,\"map_"
                      "origin\":[144,59]}";
    assert(atomic_write(map_path, raw));
    map_file = map_path;
    status_file = status_path;
    mode = "commands";
    area_bin = argv[0];
    state = cJSON_CreateObject();
    cJSON_AddArrayToObject(state, "events");
    char err[256];
    status("zigma-issue04", "PileCharging");
    /* Legacy single rect keeps the exact native arguments. */
    cJSON *body = cJSON_Parse("{\"rect\":{\"x\":10,\"y\":20,\"width\":5,\"height\":6}}");
    cJSON_AddItemToObject(body, "map_context", cJSON_Parse(raw));
    assert(issue("area_clean", body, err, sizeof err));
    assert(!strcmp(calls(), "-134 -39 -129 -33\n"));
    cJSON_Delete(body);
    /* Two rectangles in one helper call, in order. */
    body = cJSON_Parse("{\"rects\":[{\"x\":10,\"y\":20,\"width\":5,\"height\":6},{\"x\":150,\"y\":"
                       "60,\"width\":10,\"height\":4}]}");
    cJSON_AddItemToObject(body, "map_context", cJSON_Parse(raw));
    assert(issue("area_clean", body, err, sizeof err));
    assert(!strcmp(calls(), "-134 -39 -129 -33 6 1 16 5\n"));
    /* One invalid rectangle rejects the whole request. */
    cJSON_AddItemToArray(get(body, "rects"),
                         cJSON_Parse("{\"x\":200,\"y\":0,\"width\":10,\"height\":4}"));
    assert(!issue("area_clean", body, err, sizeof err));
    assert(strstr(err, "Area 3"));
    assert(!*calls());
    cJSON_Delete(body);
    /* Ten accepted, eleven refused. */
    body = cJSON_Parse("{\"rects\":[]}");
    cJSON_AddItemToObject(body, "map_context", cJSON_Parse(raw));
    assert(!issue("area_clean", body, err, sizeof err));
    for (int i = 0; i < 10; i++) {
        cJSON *r = cJSON_CreateObject();
        setnum(r, "x", i * 10);
        setnum(r, "y", i * 10);
        setnum(r, "width", 4);
        setnum(r, "height", 4);
        cJSON_AddItemToArray(get(body, "rects"), r);
    }
    assert(issue("area_clean", body, err, sizeof err));
    {
        char *c = calls();
        int n = 0;
        for (char *p = c; *p; p++)
            n += *p == ' ';
        assert(n == 39);
    }
    cJSON *r = cJSON_CreateObject();
    setnum(r, "x", 120);
    setnum(r, "y", 120);
    setnum(r, "width", 4);
    setnum(r, "height", 4);
    cJSON_AddItemToArray(get(body, "rects"), r);
    assert(!issue("area_clean", body, err, sizeof err));
    assert(strstr(err, "at most 10"));
    assert(!*calls());
    /* Unverified app-server builds keep the single-area contract. */
    status("puron", "PileCharging");
    cJSON_DeleteItemFromArray(get(body, "rects"), 10);
    assert(!issue("area_clean", body, err, sizeof err));
    assert(strstr(err, "one area"));
    cJSON *st = status_json();
    assert(num(get(st, "capabilities"), "area_clean_max", 0) == 1);
    cJSON_Delete(st);
    status("zigma-issue04", "PileCharging");
    st = status_json();
    assert(num(get(st, "capabilities"), "area_clean_max", 0) == 10);
    cJSON_Delete(st);
    /* Busy robot refused before dispatch. */
    status("zigma-issue04", "AutoClean");
    assert(!issue("area_clean", body, err, sizeof err));
    assert(!*calls());
    cJSON_Delete(body);
    cJSON_Delete(state);
    unlink(map_path);
    unlink(status_path);
    rmdir(dir);
    puts("web area PASS: legacy rect, ordered multi-rect arguments, 10-area limit, per-profile "
         "fallback, busy and invalid areas rejected");
    return 0;
}
