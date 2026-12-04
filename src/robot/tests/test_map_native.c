/* Synthetic process memory; no robot processes or IPC. */
#define main maps_program_main
#include "../src/zigma_maps.c"
#undef main
#include <assert.h>

static void word(int fd, off_t at, uint32_t n) {
    unsigned char b[4];
    put32(b, n);
    assert(pwrite(fd, b, 4, at) == 4);
}

static cJSON *request_dry(const char *request, bool clear) {
    FILE *out = tmpfile();
    assert(out);
    fflush(stdout);
    int saved = dup(STDOUT_FILENO);
    assert(saved >= 0);
    assert(dup2(fileno(out), STDOUT_FILENO) >= 0);
    assert(native_delete_command("146", request, true, clear) == 0);
    fflush(stdout);
    assert(dup2(saved, STDOUT_FILENO) >= 0);
    close(saved);
    rewind(out);
    char b[2048] = {0};
    assert(fread(b, 1, sizeof(b) - 1, out) > 0);
    fclose(out);
    cJSON *o = cJSON_Parse(b);
    assert(o);
    return o;
}

static cJSON *deletion(const char *request) {
    return request_dry(request, false);
}

int main(void) {
    uint32_t clear_reference;
    cJSON *clear_request = cJSON_Parse(
        "{\"confirm\":true,\"confirmation_text\":\"CLEAR "
        "ALL\",\"active_id\":\"12\",\"operation_uid\":\"0123456789abcdef0123456789abcdef\"}");
    assert(issue15_clear_request(clear_request, &clear_reference) && clear_reference == 12);
    cJSON_ReplaceItemInObject(clear_request, "active_id", cJSON_CreateString("0"));
    assert(issue15_clear_request(clear_request, &clear_reference) && clear_reference == 0);
    cJSON_ReplaceItemInObject(clear_request, "confirmation_text", cJSON_CreateString("CLEAR"));
    assert(!issue15_clear_request(clear_request, &clear_reference));
    cJSON_ReplaceItemInObject(clear_request, "confirmation_text", cJSON_CreateString("CLEAR ALL"));
    cJSON_AddStringToObject(clear_request, "backup", "false");
    assert(!issue15_clear_request(clear_request, &clear_reference));
    cJSON_Delete(clear_request);
    char inventory_dir[] = "/tmp/issue15-inventory-XXXXXX";
    assert(mkdtemp(inventory_dir));
    cJSON *inventory = issue15_inventory(inventory_dir);
    assert(inventory && cJSON_GetArraySize(inventory) == 0);
    cJSON_Delete(inventory);
    char badfile[160];
    snprintf(badfile, sizeof badfile, "%s/MAP_0", inventory_dir);
    FILE *bad = fopen(badfile, "wb");
    assert(bad);
    fputs("truncated", bad);
    fclose(bad);
    assert(!issue15_inventory(inventory_dir));
    unlink(badfile);
    assert(!symlink("/dev/null", badfile));
    assert(!issue15_inventory(inventory_dir));
    unlink(badfile);
    rmdir(inventory_dir);

    char legacy[] = "/tmp/issue15-map-native-XXXXXX";
    int lf = mkstemp(legacy);
    assert(lf >= 0);
    unlink(legacy);
    assert(pwrite(lf, issue15_map_prefix, sizeof issue15_map_prefix, issue15_map_profile.getter) ==
           sizeof issue15_map_prefix);
    word(lf, issue15_map_profile.initialized, 1);
    unsigned char status[88] = {1};
    assert(pwrite(lf, status, sizeof status, issue15_map_profile.status) == sizeof status);
    assert(map_profile_fd(lf) == &issue15_map_profile && map_idle_fd(lf));
    word(lf, issue15_map_profile.status + 40, 9);
    assert(!map_idle_fd(lf));
    word(lf, issue15_map_profile.status + 40, 0);
    const unsigned char code15[] = {0xd0, 0xf8, 0x94, 0x02, 0xd2, 0xf7, 0x4c, 0xbe};
    assert(pwrite(lf, code15, 8, 0x233f30) == 8);
    word(lf, 0x718ad8, 1);
    word(lf, 0x718ae0 + 0x294, 12);
    uint32_t logical;
    assert(issue15_map_identity_fd(lf, &logical) && logical == 12);
    assert(!map_identity_fd(lf, &logical));
    word(lf, 0x718ad8, 0);
    assert(!issue15_map_identity_fd(lf, &logical));
    close(lf);
    setenv("TZ", "UTC", 1);
    tzset();
    assert(restore_log_time("[2026-11-24 03:22:25 I] result", "CST-8") == 1795461745);
    assert(restore_log_time("[2026-11-23 20:22:25 I] result", "CET-1") == 1795461745);
    assert(!strcmp(getenv("TZ"), "UTC"));
    assert(restore_log_time("not a timestamp", "UTC") == 0);

    char file[] = "/tmp/zigma-map-native-XXXXXX";
    int fd = mkstemp(file);
    assert(fd >= 0);
    unlink(file);
    for (size_t i = 0; i < sizeof(map_profiles) / sizeof(*map_profiles); i++) {
        assert(ftruncate(fd, 0) == 0);
        const struct map_native_profile *p = &map_profiles[i];
        unsigned char code[12] = {1, 0x4b, 0x98, 0x6c, 0x70, 0x47, 0, 0xbf};
        put32(code + 8, p->base);
        assert(pwrite(fd, code, 12, p->getter) == 12);
        word(fd, p->initialized, 1);
        word(fd, p->base + 0x48, 18);
        unsigned char state[100] = {0};
        assert(pwrite(fd, state, p->status_size, p->status) == (ssize_t)p->status_size);
        assert(p->clear_supported);
        assert(p->restore_supported == (strcmp(p->name, "puron") != 0));
        assert(map_profile_fd(fd) == p);
        uint32_t id = 0;
        assert(map_identity_fd(fd, &id) && id == 18);
        unsigned idle[] = {1, 2, 4, 30, 31};
        for (size_t j = 0; j < 5; j++) {
            word(fd, p->status, idle[j]);
            assert(map_idle_fd(fd));
        }
        word(fd, p->status, 11);
        assert(!map_idle_fd(fd));
        word(fd, p->status, 31);
        word(fd, p->status + 44, 23);
        assert(!map_idle_fd(fd));
        word(fd, p->status + 44, 0);
        word(fd, p->initialized, 0);
        assert(!map_identity_fd(fd, &id) && !map_idle_fd(fd));
        word(fd, p->initialized, 1);
        word(fd, p->base + 0x48, 0xffffffff);
        assert(!map_identity_fd(fd, &id));
        word(fd, p->base + 0x48, 0);
        assert(map_identity_fd(fd, &id) && id == 0);
        code[0] ^= 1;
        assert(pwrite(fd, code, 12, p->getter) == 12);
        assert(!map_profile_fd(fd) && !map_identity_fd(fd, &id) && !map_idle_fd(fd));
    }
    assert(ftruncate(fd, 0) == 0);
    unsigned char ng[] = {0x68, 0x6c, 2, 0xb0, 0x70, 0xbd},
                  ns[] = {0x70, 0xb5, 0x14, 0x4c, 0x14, 0x4b, 0x7c, 0x44, 0xe5,
                          0x58, 0x2b, 0x78, 0xbf, 0xf3, 0x5b, 0x8f, 0xdb, 7,
                          3,    0xd5, 0x11, 0x4b, 0xe6, 0x58, 0x30, 0x46};
    assert(pwrite(fd, ng, sizeof ng, 0x13fba6) == sizeof ng);
    assert(pwrite(fd, ns, sizeof ns, 0x5c474) == sizeof ns);
    word(fd, 0x3a5a24, 0x3c26d0);
    word(fd, 0x3a5d80, 0x3c26d4);
    word(fd, 0x3c26d0, 1);
    word(fd, 0x3c2718, 21);
    uint32_t nid;
    assert(puron_navigation_identity_fd(fd, &nid) && nid == 21);
    word(fd, 0x3c2718, 0);
    assert(puron_navigation_identity_fd(fd, &nid) && nid == 0);
    word(fd, 0x3c26d0, 0);
    assert(!puron_navigation_identity_fd(fd, &nid));
    word(fd, 0x3c26d0, 1);
    word(fd, 0x3a5d80, 0);
    assert(!puron_navigation_identity_fd(fd, &nid));
    assert(ftruncate(fd, 0) == 0);
    assert(pwrite(fd, robojet_import_prefix, sizeof robojet_import_prefix, 0x1c67c) ==
           sizeof robojet_import_prefix);
    word(fd, 0x43e08, 1);
    unsigned char rs[92] = {0};
    put32(rs, 4);
    assert(pwrite(fd, rs, sizeof rs, 0x4395c) == sizeof rs);
    assert(map_profile_fd(fd) == &robojet_map_profile && map_idle_fd(fd));
    assert(!map_identity_fd(fd, &nid));
    assert(robojet_map_profile.clear_supported);
    word(fd, 0x4395c + 44, 1);
    assert(!map_idle_fd(fd));
    word(fd, 0x4395c + 44, 0);
    word(fd, 0x43e08, 0);
    assert(!map_idle_fd(fd));
    assert(ftruncate(fd, 0) == 0);
    unsigned char rn[] = {0x41, 0xf6, 0x34, 0x30, 0x08, 0xb5, 0xc0, 0xf2, 0xa2, 0x00,
                          0x03, 0x78, 0xbf, 0xf3, 0x5b, 0x8f, 0xdb, 0x07, 0x04, 0xd5,
                          0x41, 0xf6, 0x38, 0x30, 0xc0, 0xf2, 0xa2, 0x00},
                  rg[] = {0x60, 0x6c, 0x03, 0xb0, 0x30, 0xbd};
    assert(pwrite(fd, rn, sizeof rn, 0x27bdf0) == sizeof rn);
    assert(pwrite(fd, rg, sizeof rg, 0x379dec) == sizeof rg);
    word(fd, 0xa21b34, 1);
    word(fd, 0xa21b7c, 11);
    assert(robojet_navigation_identity_fd(fd, &nid) && nid == 11);
    word(fd, 0xa21b7c, 0xffffffff);
    assert(!robojet_navigation_identity_fd(fd, &nid));
    word(fd, 0xa21b7c, 0);
    assert(robojet_navigation_identity_fd(fd, &nid) && nid == 0);
    word(fd, 0xa21b34, 0);
    assert(!robojet_navigation_identity_fd(fd, &nid));
    word(fd, 0xa21b34, 1);
    rn[0] ^= 1;
    assert(pwrite(fd, rn, sizeof rn, 0x27bdf0) == sizeof rn);
    assert(!robojet_navigation_identity_fd(fd, &nid));
    assert(ftruncate(fd, 0) == 0);
    assert(!map_identity_fd(fd, &(uint32_t){0}) && !map_idle_fd(fd));
    close(fd);
    cJSON *o = deletion("{\"id\":\"18\",\"active_id\":\"18\",\"confirm\":true}");
    assert(item(o, "error") && !item(o, "cmd"));
    cJSON_Delete(o);
    o = deletion("{\"id\":\"16\",\"active_id\":\"18\",\"confirm\":false}");
    assert(item(o, "error"));
    cJSON_Delete(o);
    o = deletion("{\"id\":\"16\",\"active_id\":\"18\",\"confirm\":true}");
    assert(!strcmp(string(o, "cmd"), "del_local_map"));
    cJSON *ids = item(o, "DelHismapIds");
    assert(cJSON_GetArraySize(ids) == 1 && !strcmp(cJSON_GetArrayItem(ids, 0)->valuestring, "16"));
    cJSON_Delete(o);
    o = request_dry(
        "{\"id\":\"21\",\"active_id\":\"21\",\"confirm\":true,\"confirmation_text\":\"CLEAR\"}",
        true);
    assert(!strcmp(string(o, "WorkStatus"), "ClearMap") && !item(o, "DelHismapIds") &&
           !item(o, "cmd"));
    cJSON_Delete(o);
    o = request_dry(
        "{\"id\":\"18\",\"active_id\":\"21\",\"confirm\":true,\"confirmation_text\":\"CLEAR\"}",
        true);
    assert(item(o, "error"));
    cJSON_Delete(o);
    o = request_dry("{\"id\":\"21\",\"active_id\":\"21\",\"confirm\":true}", true);
    assert(item(o, "error"));
    cJSON_Delete(o);
    unsigned char payload[4096];
    assert(!puron_delete_message(0, 21, payload));
    assert(!puron_delete_message(21, 21, payload));
    assert(puron_delete_message(16, 0, payload));
    assert(u32(payload + 4) == 16);
    assert(!puron_delete_message(0xffffffff, 21, payload));
    assert(puron_delete_message(16, 21, payload));
    assert(u32(payload) == 8 && u32(payload + 4) == 16);
    for (size_t i = 8; i < sizeof payload; i++)
        assert(payload[i] == 0);
    /* Match the real ARM receiver: r5 points to mtype, ID is at r5+8. */
    unsigned char received[4100] = {0};
    put32(received, 27);
    memcpy(received + 4, payload, 4096);
    assert(u32(received) == 27 && u32(received + 4) == 8 && u32(received + 8) == 16);
    assert(u32(received + 8) != 0 && u32(received + 8) != 21);
    assert(puron_clear_message(21, 21, payload));
    assert(u32(payload) == 8 && u32(payload + 4) == 21);
    assert(!puron_clear_message(0, 0, payload));
    assert(!puron_clear_message(18, 21, payload));
    assert(!puron_delete_message(21, 21, payload));
    /* Issue04 navigation reads the type-27 ID at payload+4, exactly like Puron;
     * the app's own working ClearMap frame is {4, id}, so the length is unread. */
    assert(!strcmp(issue04_map_pair.family, "Issue04"));
    assert(!strcmp(issue04_map_pair.app_sha256,
                   "8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c"));
    assert(!strcmp(issue04_map_pair.navigation_sha256,
                   "1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664"));
    assert(strcmp(issue04_map_pair.app_sha256, puron_map_pair.app_sha256));
    /* Unrecognized processes never reach the direct navigation route. */
    assert(!native_is_issue04("1") && !native_is_issue04("not-a-pid"));
    unsigned char issue04[4100] = {0};
    put32(issue04, 27);
    assert(puron_delete_message(7, 21, issue04 + 4));
    assert(u32(issue04) == 27 && u32(issue04 + 8) == 7);
    assert(!puron_delete_message(0, 21, issue04 + 4) && !puron_delete_message(21, 21, issue04 + 4));
    unsigned char rj[4096];
    assert(!robojet_delete_message(0, 0, true, rj));
    assert(!robojet_delete_message(11, 11, false, rj));
    assert(!robojet_delete_message(22, 11, true, rj));
    assert(!robojet_delete_message(UINT32_MAX, 11, false, rj));
    assert(!robojet_delete_message(22, UINT32_MAX, false, rj));
    assert(robojet_delete_message(22, 11, false, rj));
    assert(u32(rj) == 8 && u32(rj + 4) == 22);
    for (size_t i = 8; i < sizeof rj; i++)
        assert(!rj[i]);
    assert(robojet_delete_message(11, 11, true, rj));
    unsigned char wire[4100] = {0};
    put32(wire, 27);
    memcpy(wire + 4, rj, sizeof rj);
    assert(u32(wire) == 27 && u32(wire + 8) == 11);
    assert(robojet_delete_message(22, 0, false, rj));
    puts("Zigma/Puron map identity, state, errors and unsupported memory: PASS");
    return 0;
}
