/* Zigma Issue04 (app 8084000b, navigation 1b2751ef): the JSON deletion route
 * cannot work. App parse_map_cmd 0x20dec logs the DelHismapIds count and each
 * ID with "%s" but passes integers, so any non-empty list faults in sys_log
 * before dispatch. The crash restarts the app server, whose first sys_log
 * deletes /tmp/app_server.log, so no "cmd = del_local_map" line survives. Even
 * without the fault it would send the bare ID at payload+0, while navigation
 * reads it at payload+4 (zero there means delete-all).
 *
 * Send the navigation frame directly instead, as for Puron: queue ftok("/",14),
 * type 27, uint32 length followed by uint32 target ID, zero-filled remainder.
 * Navigation app_ctrl_msg_receive_func handles type 0x1b by reading the ID at
 * payload+4; a non-zero ID that is not the employed map goes to
 * Relocation_localMapDelete(id). The app's own working ClearMap path sends the
 * same {length, ID} layout, so clearing the active map stays on the app JSON
 * route. Never ID zero; never the active map. */

static const struct navigation_map_pair issue04_map_pair = {
    "Issue04", "8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c",
    "1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664",
    "delivered_to_issue04_navigation_queue"};

static bool native_is_issue04(const char *pid) {
    int fd = native_map_fd(pid);
    if (fd < 0)
        return false;
    const struct map_native_profile *p = map_profile_fd(fd);
    bool yes = p && !strcmp(p->name, "zigma-issue04");
    close(fd);
    return yes;
}

static int issue04_map_dispatch(const char *pid, uint32_t target, uint32_t active) {
    unsigned char text[4096];
    /* Same safety rules and wire layout as Puron: non-zero, non-active ID at +4. */
    if (!puron_delete_message(target, active, text))
        return lib_error("Unsafe map deletion identity; nothing sent");
    return navigation_map_send(pid, &issue04_map_pair, active, text);
}
