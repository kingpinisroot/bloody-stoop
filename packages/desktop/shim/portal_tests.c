// Standalone shim tests: cc portal_tests.c $(pkg-config --cflags --libs gio-2.0)
#include "portal.c"
#include <dirent.h>

static unsigned control_polls;
static gint notify_seen;
static int32_t interrupt_code;
int32_t bs_poll_turn(uint64_t handle) {
    (void)handle;
    control_polls++;
    return g_atomic_int_get(&notify_seen) ? interrupt_code : 0;
}
int32_t bs_pw_broken(uint64_t handle) { (void)handle; return 0; }

static void close_before_response(GDBusConnection *bus, const gchar *sender,
                                  const gchar *path, const gchar *iface,
                                  const gchar *method, GVariant *args,
                                  GDBusMethodInvocation *call, gpointer data) {
    (void)path; (void)iface; (void)method; (void)data;
    g_autoptr(GVariant) opts = g_variant_get_child_value(args, 0);
    const char *token = NULL;
    g_assert_true(g_variant_lookup(opts, "session_handle_token", "&s", &token));
    g_autofree char *client = g_strdup(sender + 1);
    g_strdelimit(client, ".", '_');
    g_autofree char *session = g_strdup_printf(PORTAL_PATH "/session/%s/%s", client, token);
    g_dbus_method_invocation_return_value(call, g_variant_new("(o)", PORTAL_PATH "/request/no_response"));
    GVariantBuilder closed;
    g_variant_builder_init(&closed, G_VARIANT_TYPE_VARDICT);
    g_assert_true(g_dbus_connection_emit_signal(bus, sender, session, SESSION_IFACE,
        "Closed", g_variant_new("(a{sv})", &closed), NULL));
}

static gboolean finish_notify(gpointer data) {
    const char *method = g_dbus_method_invocation_get_method_name(data);
    g_dbus_method_invocation_return_value(g_object_ref(data),
        strcmp(method, "Register") == 0 ? NULL : g_variant_new("(u)", 42));
    return G_SOURCE_REMOVE;
}

static void oversized_start(GDBusConnection *bus, const gchar *sender,
                            const gchar *path, const gchar *iface,
                            const gchar *method, GVariant *args,
                            GDBusMethodInvocation *call, gpointer data) {
    (void)path; (void)iface; (void)method; (void)args; (void)data;
    const char *request = PORTAL_PATH "/request/start";
    GVariantBuilder results, streams, props;
    g_variant_builder_init(&results, G_VARIANT_TYPE_VARDICT);
    g_variant_builder_init(&streams, G_VARIANT_TYPE("a(ua{sv})"));
    g_variant_builder_init(&props, G_VARIANT_TYPE_VARDICT);
    g_autofree char *mapping = g_strnfill(33000, 'a');
    g_variant_builder_add(&props, "{sv}", "mapping_id", g_variant_new_string(mapping));
    g_variant_builder_add(&props, "{sv}", "position", g_variant_new("(ii)", 300, 500));
    g_variant_builder_add(&streams, "(ua{sv})", 1, &props);
    g_variant_builder_add(&results, "{sv}", "streams", g_variant_builder_end(&streams));
    g_dbus_method_invocation_return_value(call, g_variant_new("(o)", request));
    g_assert_true(g_dbus_connection_emit_signal(bus, sender, request, REQUEST_IFACE,
        "Response", g_variant_new("(ua{sv})", 0, &results), NULL));
}

static void slow_notify(GDBusConnection *bus, const gchar *sender,
                        const gchar *path, const gchar *iface,
                        const gchar *method, GVariant *args,
                        GDBusMethodInvocation *call, gpointer data) {
    (void)bus; (void)sender; (void)path; (void)iface; (void)method; (void)args;
    GSource *later = g_timeout_source_new(600);
    g_source_set_callback(later, finish_notify, call, g_object_unref);
    g_source_attach(later, data);
    g_source_unref(later);
    g_atomic_int_set(&notify_seen, 1);
}

static void open_test_fd(GDBusConnection *bus, const gchar *sender,
                         const gchar *path, const gchar *iface,
                         const gchar *method, GVariant *args,
                         GDBusMethodInvocation *call, gpointer data);

static void early_response(GDBusConnection *bus, const gchar *sender,
                           const gchar *path, const gchar *iface,
                           const gchar *method, GVariant *args,
                           GDBusMethodInvocation *call, gpointer data) {
    if (strcmp(method, "OpenPipeWireRemote") == 0) {
        open_test_fd(bus, sender, path, iface, method, args, call, data);
        return;
    }
    const char *actual = "/org/freedesktop/portal/desktop/request/alternate";
    GVariantBuilder results;
    g_variant_builder_init(&results, G_VARIANT_TYPE_VARDICT);
    g_assert_true(g_dbus_connection_emit_signal(bus, sender,
        "/org/freedesktop/portal/desktop/request/unrelated", REQUEST_IFACE,
        "Response", g_variant_new("(ua{sv})", 1, &results), NULL));
    g_variant_builder_init(&results, G_VARIANT_TYPE_VARDICT);
    if (strcmp(method, "CreateSession") == 0) {
        GVariantBuilder closed;
        g_variant_builder_init(&closed, G_VARIANT_TYPE_VARDICT);
        g_assert_true(g_dbus_connection_emit_signal(bus, sender, "/fake_session",
            SESSION_IFACE, "Closed", g_variant_new("(a{sv})", &closed), NULL));
        g_variant_builder_add(&results, "{sv}", "session_handle", g_variant_new_object_path("/fake_session"));
    }
    g_assert_true(g_dbus_connection_emit_signal(bus, sender, actual, REQUEST_IFACE,
        "Response", g_variant_new("(ua{sv})", 0, &results), NULL));
    g_assert_true(g_dbus_connection_flush_sync(bus, NULL, NULL));
    g_usleep(35000);
    g_dbus_method_invocation_return_value(call, g_variant_new("(o)", actual));
}

static gpointer serve(gpointer data) {
    g_main_loop_run(data);
    return NULL;
}

static void send_test_fd(GDBusMethodInvocation *call, char byte) {
    int pipefd[2];
    g_assert_cmpint(pipe2(pipefd, O_CLOEXEC), ==, 0);
    g_assert_cmpint(write(pipefd[1], &byte, 1), ==, 1);
    close(pipefd[1]);
    g_autoptr(GUnixFDList) list = g_unix_fd_list_new();
    int index = g_unix_fd_list_append(list, pipefd[0], NULL);
    close(pipefd[0]);
    g_assert_cmpint(index, >=, 0);
    g_dbus_method_invocation_return_value_with_unix_fd_list(call, g_variant_new("(h)", index), list);
}

static void open_test_fd(GDBusConnection *bus, const gchar *sender,
                         const gchar *path, const gchar *iface,
                         const gchar *method, GVariant *args,
                         GDBusMethodInvocation *call, gpointer data) {
    (void)bus; (void)sender; (void)path; (void)iface; (void)args;
    GDBusMethodInvocation **capture = data;
    if (strcmp(method, "OpenPipeWireRemote") == 0) {
        *capture = call;
    } else {
        g_assert_nonnull(*capture);
        send_test_fd(call, 'e');
        send_test_fd(*capture, 'p');
        *capture = NULL;
    }
}

static void assert_fd_result(uint64_t request, char expected) {
    g_assert_cmpuint(request, !=, 0);
    PortalFdRequest *req = (PortalFdRequest *)(uintptr_t)request;
    while (!req->done) g_main_context_iteration(req->ctx, TRUE);
    int fd = -1;
    g_assert_cmpint(bs_portal_fd_poll(request, &fd), ==, 1);
    bs_portal_fd_close(request);
    g_assert_cmpint(fcntl(fd, F_GETFD), ==, FD_CLOEXEC);
    char actual = 0;
    g_assert_cmpint(read(fd, &actual, 1), ==, 1);
    g_assert_cmpint(actual, ==, expected);
    close(fd);
}

static void test_early_alternate_response(void) {
    g_autoptr(GTestDBus) test_bus = g_test_dbus_new(G_TEST_DBUS_NONE);
    g_test_dbus_up(test_bus);
    const char *address = g_test_dbus_get_bus_address(test_bus);
    GDBusConnectionFlags flags = G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
        G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION;
    g_autoptr(GDBusConnection) server = g_dbus_connection_new_for_address_sync(address, flags, NULL, NULL, NULL);
    g_autoptr(GDBusConnection) client = g_dbus_connection_new_for_address_sync(address, flags, NULL, NULL, NULL);
    g_assert_nonnull(server);
    g_assert_nonnull(client);
    g_autoptr(GVariant) name = g_dbus_connection_call_sync(server,
        "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
        "RequestName", g_variant_new("(su)", PORTAL_BUS, 0), G_VARIANT_TYPE("(u)"),
        G_DBUS_CALL_FLAGS_NONE, 1000, NULL, NULL);
    g_assert_nonnull(name);
    g_autoptr(GDBusNodeInfo) node = g_dbus_node_info_new_for_xml(
        "<node><interface name='" SCREENCAST_IFACE "'><method name='Test'>"
        "<arg type='o' direction='out'/></method><method name='CreateSession'>"
        "<arg type='a{sv}' direction='in'/><arg type='o' direction='out'/>"
        "</method><method name='OpenPipeWireRemote'><arg type='o' direction='in'/>"
        "<arg type='a{sv}' direction='in'/><arg type='h' direction='out'/></method>"
        "</interface><interface name='" REMOTEDESKTOP_IFACE "'><method name='ConnectToEIS'>"
        "<arg type='o' direction='in'/><arg type='a{sv}' direction='in'/>"
        "<arg type='h' direction='out'/></method></interface></node>", NULL);
    const GDBusInterfaceVTable vtable = { .method_call = early_response };
    const GDBusInterfaceVTable fd_vtable = { .method_call = open_test_fd };
    GDBusMethodInvocation *capture = NULL;
    g_autoptr(GMainContext) ctx = g_main_context_new();
    g_main_context_push_thread_default(ctx);
    guint object = g_dbus_connection_register_object(server, PORTAL_PATH,
        node->interfaces[0], &vtable, &capture, NULL, NULL);
    guint remote = g_dbus_connection_register_object(server, PORTAL_PATH,
        node->interfaces[1], &fd_vtable, &capture, NULL, NULL);
    g_main_context_pop_thread_default(ctx);
    g_assert_cmpuint(object, !=, 0);
    g_assert_cmpuint(remote, !=, 0);
    g_autoptr(GMainLoop) loop = g_main_loop_new(ctx, FALSE);
    GThread *thread = g_thread_new("fake-portal", serve, loop);
    uint8_t error[128] = {0};
    bs_turn_bind(1);
    int rc = portal_call_request(client, SCREENCAST_IFACE, "Test", NULL,
        "/org/freedesktop/portal/desktop/request/predicted", 250, NULL, error, sizeof(error));
    bs_turn_bind(0);
    uint8_t session[128] = {0};
    size_t session_len = 0;
    uint64_t watch = 0;
    g_assert_cmpint(bs_portal_create_session((const uint8_t *)SCREENCAST_IFACE,
        strlen(SCREENCAST_IFACE), 250, session, sizeof(session), &session_len, &watch), ==, 0);
    g_assert_cmpuint(watch, !=, 0);
    g_assert_cmpint(bs_portal_session_closed_poll(watch), ==, 1);
    bs_portal_session_closed_close(watch);
    uint64_t pw = bs_portal_fd_begin(session, session_len, FALSE);
    uint64_t eis = bs_portal_fd_begin(session, session_len, TRUE);
    assert_fd_result(eis, 'e');
    assert_fd_result(pw, 'p');
    g_main_loop_quit(loop);
    g_thread_join(thread);
    g_assert_cmpint(rc, ==, 0);
    g_assert_cmpuint(control_polls, >, 0);
    g_dbus_connection_unregister_object(server, object);
    g_dbus_connection_unregister_object(server, remote);
    g_assert_true(g_dbus_connection_close_sync(client, NULL, NULL));
    g_assert_true(g_dbus_connection_close_sync(server, NULL, NULL));
}

static void test_null_c_string(void) {
    g_assert_null(dup_cstr(NULL, 1));
    g_autofree char *empty = dup_cstr(NULL, 0);
    g_assert_cmpstr(empty, ==, "");
}

static int write_test_token(const char *base) {
    uint8_t err[128];
    return bs_secure_token_write((const uint8_t *)base, strlen(base),
        (const uint8_t *)"private", 7, (const uint8_t *)"token", 5,
        (const uint8_t *)"fixture", 7, err, sizeof(err));
}

static void test_r2_state_path_anchoring(void) {
    g_autofree char *root = g_dir_make_tmp("bloody-stoop-state-XXXXXX", NULL);
    g_assert_nonnull(root);
    g_autofree char *local = g_build_filename(root, ".local", NULL);
    g_autofree char *state = g_build_filename(local, "state", NULL);
    g_assert_cmpint(symlink(root, local), ==, 0);
    g_assert_cmpint(write_test_token(state), <, 0);
    g_autofree char *escaped = g_build_filename(root, "state", NULL);
    g_assert_false(g_file_test(escaped, G_FILE_TEST_EXISTS));
    g_assert_cmpint(unlink(local), ==, 0);

    g_assert_cmpint(mkdir(local, 0700), ==, 0);
    g_assert_cmpint(chmod(local, 0777), ==, 0);
    g_assert_cmpint(write_test_token(state), ==, -EPERM);
    g_assert_false(g_file_test(state, G_FILE_TEST_EXISTS));
    g_assert_cmpint(chmod(local, 0700), ==, 0);
    g_assert_cmpint(write_test_token(state), ==, 0);
    g_autofree char *private = g_build_filename(state, "private", NULL);
    g_autofree char *token = g_build_filename(private, "token", NULL);
    g_assert_cmpint(unlink(token), ==, 0);
    g_assert_cmpint(rmdir(private), ==, 0);
    g_assert_cmpint(rmdir(state), ==, 0);
    g_assert_cmpint(rmdir(local), ==, 0);
    g_assert_cmpint(rmdir(root), ==, 0);
}

static int read_test_token(const char *base, size_t *len) {
    uint8_t out[32];
    uint8_t err[128];
    return bs_secure_token_read((const uint8_t *)base, strlen(base),
        (const uint8_t *)"private", 7, (const uint8_t *)"token", 5,
        out, sizeof(out), len, err, sizeof(err));
}

static void test_r4_secure_token_metadata_and_links(void) {
    g_autofree char *root = g_dir_make_tmp("bloody-stoop-token-XXXXXX", NULL);
    g_assert_nonnull(root);
    g_assert_cmpint(write_test_token(root), ==, 0);
    g_autofree char *private = g_build_filename(root, "private", NULL);
    g_autofree char *token = g_build_filename(private, "token", NULL);
    g_autofree char *alias = g_build_filename(private, "alias", NULL);
    size_t len;
    g_assert_cmpint(read_test_token(root, &len), ==, 0);
    g_assert_cmpuint(len, ==, 7);

    struct stat metadata;
    uint8_t err[128] = {0};
    g_assert_cmpint(stat(token, &metadata), ==, 0);
    g_assert_cmpint(secure_token_metadata(&metadata, getuid(), err, sizeof(err)), ==, 0);
    metadata.st_uid ^= 1U;
    g_assert_cmpint(secure_token_metadata(&metadata, getuid(), err, sizeof(err)), ==, -EPERM);

    g_assert_cmpint(chmod(token, 0644), ==, 0);
    g_assert_cmpint(read_test_token(root, &len), ==, -EPERM);
    g_assert_cmpuint(len, ==, 0);
    g_assert_cmpint(chmod(token, 0600), ==, 0);

    g_assert_cmpint(link(token, alias), ==, 0);
    g_assert_cmpint(read_test_token(root, &len), ==, -EPERM);
    g_assert_cmpuint(len, ==, 0);
    g_assert_cmpint(unlink(alias), ==, 0);

    g_assert_cmpint(rename(token, alias), ==, 0);
    g_assert_cmpint(symlink("alias", token), ==, 0);
    g_assert_cmpint(read_test_token(root, &len), ==, -ELOOP);
    g_assert_cmpuint(len, ==, 0);
    g_assert_cmpint(unlink(token), ==, 0);
    g_assert_cmpint(unlink(alias), ==, 0);
    g_assert_cmpint(rmdir(private), ==, 0);
    g_assert_cmpint(rmdir(root), ==, 0);
}

static void test_r2_blocking_calls(gconstpointer data) {
    g_autoptr(GTestDBus) test_bus = g_test_dbus_new(G_TEST_DBUS_NONE);
    g_test_dbus_up(test_bus);
    g_autoptr(GDBusConnection) server = g_dbus_connection_new_for_address_sync(
        g_test_dbus_get_bus_address(test_bus), G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
        G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION, NULL, NULL, NULL);
    g_assert_nonnull(server);
    const int mode = GPOINTER_TO_INT(data);
    const char *name = mode ? PORTAL_BUS : NOTIFY_BUS;
    g_autoptr(GVariant) claimed = g_dbus_connection_call_sync(server,
        "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
        "RequestName", g_variant_new("(su)", name, 0), G_VARIANT_TYPE("(u)"),
        G_DBUS_CALL_FLAGS_NONE, 1000, NULL, NULL);
    g_assert_nonnull(claimed);
    g_autoptr(GDBusNodeInfo) node = g_dbus_node_info_new_for_xml(
        "<node><interface name='" SCREENCAST_IFACE "'><method name='CreateSession'>"
        "<arg type='a{sv}' direction='in'/><arg type='o' direction='out'/>"
        "</method><method name='Start'><arg type='o'/><arg type='s'/><arg type='a{sv}'/>"
        "<arg type='o' direction='out'/></method></interface>"
        "<interface name='" NOTIFY_BUS "'><method name='Notify'>"
        "<arg type='s'/><arg type='u'/><arg type='s'/><arg type='s'/><arg type='s'/>"
        "<arg type='as'/><arg type='a{sv}'/><arg type='i'/><arg type='u' direction='out'/>"
        "</method></interface><interface name='" REGISTRY_IFACE "'><method name='Register'>"
        "<arg type='s'/><arg type='a{sv}'/></method></interface></node>", NULL);
    const GDBusInterfaceVTable vtable = { .method_call =
        mode == 1 ? close_before_response : mode == 3 ? oversized_start : slow_notify };
    g_autoptr(GMainContext) ctx = g_main_context_new();
    g_main_context_push_thread_default(ctx);
    guint object = g_dbus_connection_register_object(server, mode ? PORTAL_PATH : NOTIFY_PATH,
        node->interfaces[mode == 2 ? 2 : mode ? 0 : 1], &vtable, ctx, NULL, NULL);
    g_main_context_pop_thread_default(ctx);
    g_assert_cmpuint(object, !=, 0);
    g_autoptr(GMainLoop) loop = g_main_loop_new(ctx, FALSE);
    GThread *thread = g_thread_new("fake-service", serve, loop);
    if (mode == 1) {
        uint8_t session[128] = {0};
        size_t len = 0;
        uint64_t watch = 0;
        uint64_t start = bs_clock_monotonic_us();
        g_assert_cmpint(bs_portal_create_session((const uint8_t *)SCREENCAST_IFACE,
            strlen(SCREENCAST_IFACE), 900, session, sizeof(session), &len, &watch), <, 0);
        g_assert_cmpuint(bs_clock_monotonic_us() - start, <, 400000);
        g_assert_cmpuint(watch, !=, 0);
        g_assert_cmpint(bs_portal_session_closed_poll(watch), ==, 1);
        bs_portal_session_closed_close(watch);
    } else if (mode == 2) {
        int polls = control_polls;
        g_atomic_int_set(&notify_seen, 0);
        interrupt_code = 1;
        uint8_t error[128] = {0};
        const uint64_t start = bs_clock_monotonic_us();
        bs_turn_bind(1);
        int rc = bs_portal_register_app((const uint8_t *)"test", 4, error, sizeof(error));
        bs_turn_bind(0);
        g_clear_object(&registered_bus);
        g_assert_cmpuint(control_polls, >, polls);
        g_assert_true(g_atomic_int_get(&notify_seen));
        g_assert_cmpint(rc, <, 0);
        g_assert_cmpuint(bs_clock_monotonic_us() - start, <, 400000);
    } else if (mode == 3) {
        uint8_t out[32768] = {0};
        size_t len = 0;
        const int rc = bs_portal_start((const uint8_t *)SCREENCAST_IFACE, strlen(SCREENCAST_IFACE),
            (const uint8_t *)"/fake", 5, 800, out, sizeof(out), &len);
        g_assert_cmpint(rc, ==, 2);
        g_assert_cmpuint(len, ==, 0);
    } else {
        for (int32_t code = 0; code <= 2; code++) {
            uint32_t id = 0;
            interrupt_code = code;
            g_atomic_int_set(&notify_seen, 0);
            uint64_t start = bs_clock_monotonic_us();
            bs_turn_bind(1);
            int rc = bs_notify_ask(NULL, 0, NULL, 0, NULL, 0, NULL, 0,
                NULL, 0, 0, -1, code ? 2000 : 60, -1, NULL, 0, &id);
            bs_turn_bind(0);
            g_assert_true(g_atomic_int_get(&notify_seen));
            g_assert_cmpuint(bs_clock_monotonic_us() - start, <, 400000);
            g_assert_cmpint(rc, ==, 2);
            g_assert_cmpuint(id, ==, 0);
        }
    }
    g_main_loop_quit(loop);
    g_thread_join(thread);
    g_dbus_connection_unregister_object(server, object);
    g_assert_true(g_dbus_connection_close_sync(server, NULL, NULL));
}

static int count_open_fds(void) {
    DIR *dir = opendir("/proc/self/fd");
    g_assert_nonnull(dir);
    int count = 0;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (ent->d_name[0] != '.') count++;
    }
    closedir(dir);
    return count;
}

static void finish_r3_delayed(GDBusMethodInvocation *call) {
    const char *method = g_dbus_method_invocation_get_method_name(call);
    if (strcmp(method, "GetCurrentState") == 0) {
        GVariantBuilder mons, logical, props;
        g_variant_builder_init(&mons, G_VARIANT_TYPE("a((ssss)a(siiddada{sv})a{sv})"));
        g_variant_builder_init(&logical, G_VARIANT_TYPE("a(iiduba(ssss)a{sv})"));
        g_variant_builder_init(&props, G_VARIANT_TYPE("a{sv}"));
        g_dbus_method_invocation_return_value(call,
            g_variant_new("(ua((ssss)a(siiddada{sv})a{sv})a(iiduba(ssss)a{sv})a{sv})",
                1u, &mons, &logical, &props));
    } else if (strcmp(method, "SelectionRead") == 0) {
        send_test_fd(call, 'x');
    } else {
        g_dbus_method_invocation_return_value(call, NULL);
    }
}

static void emit_r3_barrier(GDBusConnection *bus, const char *recipient) {
    g_assert_true(g_dbus_connection_emit_signal(bus, recipient, "/fake/session",
        SESSION_IFACE, "TestBarrier", NULL, NULL));
}

static void r3_delayed_call(GDBusConnection *bus, const gchar *sender,
                            const gchar *path, const gchar *iface,
                            const gchar *method, GVariant *args,
                            GDBusMethodInvocation *call, gpointer data) {
    (void)path; (void)iface; (void)args;
    GPtrArray *pending = data;
    if (strcmp(method, "Close") == 0) {
        // The client calls Close only after all five cancellations finish.
        // Its reply follows the late replies on the same connection.
        g_assert_cmpuint(pending->len, ==, 5);
        for (guint i = 0; i < pending->len; i++) {
            finish_r3_delayed(g_ptr_array_index(pending, i));
        }
        g_ptr_array_set_size(pending, 0);
        g_autofree char *recipient = g_strdup(sender);
        g_dbus_method_invocation_return_value(call, NULL);
        emit_r3_barrier(bus, recipient);
        return;
    }
    g_ptr_array_add(pending, call);
    g_atomic_int_set(&notify_seen, 1);
}

static GDBusMessage *observe_r3_reply(GDBusConnection *bus, GDBusMessage *message,
                                     gboolean incoming, gpointer data) {
    (void)bus;
    if (!incoming) return message;
    GDBusMessageType type = g_dbus_message_get_message_type(message);
    GUnixFDList *fds = g_dbus_message_get_unix_fd_list(message);
    if (type == G_DBUS_MESSAGE_TYPE_METHOD_RETURN && fds != NULL) {
        g_assert_cmpint(g_unix_fd_list_get_length(fds), ==, 1);
        g_async_queue_push(data, GINT_TO_POINTER(type));
    } else if (type == G_DBUS_MESSAGE_TYPE_SIGNAL &&
               g_strcmp0(g_dbus_message_get_interface(message), SESSION_IFACE) == 0 &&
               g_strcmp0(g_dbus_message_get_member(message), "TestBarrier") == 0) {
        g_async_queue_push(data, GINT_TO_POINTER(type));
    }
    return message;
}

static void test_r3_interruptible_dbus_calls(void) {
    g_autoptr(GTestDBus) test_bus = g_test_dbus_new(G_TEST_DBUS_NONE);
    g_test_dbus_up(test_bus);
    g_autoptr(GDBusConnection) server = g_dbus_connection_new_for_address_sync(
        g_test_dbus_get_bus_address(test_bus), G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
        G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION, NULL, NULL, NULL);
    g_assert_nonnull(server);
    // Keep the shim's shared session-bus client alive across both FD snapshots.
    g_autoptr(GDBusConnection) client = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    g_assert_nonnull(client);
    g_autoptr(GAsyncQueue) observed = g_async_queue_new();
    guint filter = g_dbus_connection_add_filter(client, observe_r3_reply,
        g_async_queue_ref(observed), (GDestroyNotify)g_async_queue_unref);
    for (int i = 0; i < 2; i++) {
        const char *bus_name = i == 0 ? PORTAL_BUS : MUTTER_BUS;
        g_autoptr(GVariant) claimed = g_dbus_connection_call_sync(server,
            "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
            "RequestName", g_variant_new("(su)", bus_name, 0), G_VARIANT_TYPE("(u)"),
            G_DBUS_CALL_FLAGS_NONE, 1000, NULL, NULL);
        g_assert_nonnull(claimed);
    }
    g_autoptr(GDBusNodeInfo) node = g_dbus_node_info_new_for_xml(
        "<node>"
        "<interface name='" CLIPBOARD_IFACE "'>"
        "  <method name='RequestClipboard'><arg type='o'/><arg type='a{sv}'/></method>"
        "  <method name='SetSelection'><arg type='o'/><arg type='a{sv}'/></method>"
        "  <method name='SelectionRead'><arg type='o'/><arg type='s'/><arg type='h' direction='out'/></method>"
        "  <method name='SelectionWriteDone'><arg type='o'/><arg type='u'/><arg type='b'/></method>"
        "</interface>"
        "<interface name='" MUTTER_BUS "'>"
        "  <method name='GetCurrentState'>"
        "    <arg type='u' direction='out'/>"
        "    <arg type='a((ssss)a(siiddada{sv})a{sv})' direction='out'/>"
        "    <arg type='a(iiduba(ssss)a{sv})' direction='out'/>"
        "    <arg type='a{sv}' direction='out'/>"
        "  </method>"
        "</interface>"
        "<interface name='" SESSION_IFACE "'>"
        "  <method name='Close'/>"
        "</interface>"
        "</node>", NULL);
    const GDBusInterfaceVTable vtable = { .method_call = r3_delayed_call };
    g_autoptr(GPtrArray) pending = g_ptr_array_new();
    g_autoptr(GMainContext) ctx = g_main_context_new();
    g_main_context_push_thread_default(ctx);
    guint clip_obj = g_dbus_connection_register_object(server, PORTAL_PATH,
        node->interfaces[0], &vtable, pending, NULL, NULL);
    guint mutter_obj = g_dbus_connection_register_object(server, MUTTER_PATH,
        node->interfaces[1], &vtable, pending, NULL, NULL);
    guint sess_obj = g_dbus_connection_register_object(server, "/fake/session",
        node->interfaces[2], &vtable, pending, NULL, NULL);
    g_main_context_pop_thread_default(ctx);
    g_assert_cmpuint(clip_obj, !=, 0);
    g_assert_cmpuint(mutter_obj, !=, 0);
    g_assert_cmpuint(sess_obj, !=, 0);
    g_autoptr(GMainLoop) loop = g_main_loop_new(ctx, FALSE);
    GThread *thread = g_thread_new("fake-r3-dbus", serve, loop);

    const uint8_t *sp = (const uint8_t *)"/fake/session";
    const size_t sp_len = strlen("/fake/session");
    uint8_t err[256] = {0};
    uint8_t out[256] = {0};
    size_t out_len = 0;

    emit_r3_barrier(server, g_dbus_connection_get_unique_name(client));
    g_assert_cmpint(GPOINTER_TO_INT(g_async_queue_timeout_pop(observed, 2 * G_TIME_SPAN_SECOND)),
        ==, G_DBUS_MESSAGE_TYPE_SIGNAL);
    int fds_before = count_open_fds();

    for (int which = 0; which < 5; which++) {
        unsigned polls = control_polls;
        g_atomic_int_set(&notify_seen, 0);
        interrupt_code = (which % 2) + 1;
        uint64_t start = bs_clock_monotonic_us();
        bs_turn_bind(1);
        int rc = 0;
        if (which == 0) {
            rc = bs_mutter_monitors(out, sizeof(out), &out_len);
        } else if (which == 1) {
            rc = bs_portal_request_clipboard(sp, sp_len, err, sizeof(err));
        } else if (which == 2) {
            rc = bs_clip_set_selection(sp, sp_len, (const uint8_t *)"text/plain", 10, err, sizeof(err));
        } else if (which == 3) {
            rc = bs_clip_selection_read(sp, sp_len, (const uint8_t *)"text/plain", 10, err, sizeof(err));
        } else {
            rc = bs_clip_selection_write_done(sp, sp_len, 1u, 1, err, sizeof(err));
        }
        bs_turn_bind(0);
        uint64_t elapsed = bs_clock_monotonic_us() - start;
        g_assert_cmpint(rc, <, 0);
        g_assert_true(g_atomic_int_get(&notify_seen));
        g_assert_cmpuint(control_polls, >, polls);
        g_assert_cmpuint(elapsed, <, 200000);
    }

    // Teardown Close must succeed even while killed. Wait for the next message
    // on the client so GLib has finished dispatching the Close reply as well.
    g_atomic_int_set(&notify_seen, 1);
    interrupt_code = 1;
    bs_turn_bind(1);
    g_assert_cmpint(bs_portal_close_session(sp, sp_len), ==, 0);
    bs_turn_bind(0);
    g_assert_cmpint(GPOINTER_TO_INT(g_async_queue_timeout_pop(observed, 2 * G_TIME_SPAN_SECOND)),
        ==, G_DBUS_MESSAGE_TYPE_METHOD_RETURN);
    g_assert_cmpint(GPOINTER_TO_INT(g_async_queue_timeout_pop(observed, 2 * G_TIME_SPAN_SECOND)),
        ==, G_DBUS_MESSAGE_TYPE_SIGNAL);
    g_assert_cmpint(count_open_fds(), ==, fds_before);
    g_dbus_connection_remove_filter(client, filter);

    g_main_loop_quit(loop);
    g_thread_join(thread);
    g_dbus_connection_unregister_object(server, clip_obj);
    g_dbus_connection_unregister_object(server, mutter_obj);
    g_dbus_connection_unregister_object(server, sess_obj);
    g_assert_true(g_dbus_connection_close_sync(client, NULL, NULL));
    g_assert_true(g_dbus_connection_close_sync(server, NULL, NULL));
}

int main(int argc, char **argv) {
    g_test_init(&argc, &argv, NULL);
    g_test_add_func("/portal/early-alternate-response", test_early_alternate_response);
    g_test_add_func("/portal/null-c-string", test_null_c_string);
    g_test_add_data_func("/portal/r2-close-during-create", GINT_TO_POINTER(1), test_r2_blocking_calls);
    g_test_add_data_func("/portal/r2-notify-deadline-and-interrupts", GINT_TO_POINTER(0), test_r2_blocking_calls);
    g_test_add_data_func("/portal/r2-register-interrupt", GINT_TO_POINTER(2), test_r2_blocking_calls);
    g_test_add_data_func("/portal/r2-oversized-start-consumed", GINT_TO_POINTER(3), test_r2_blocking_calls);
    g_test_add_func("/portal/r2-state-path-anchoring", test_r2_state_path_anchoring);
    g_test_add_func("/portal/r3-interruptible-dbus-calls", test_r3_interruptible_dbus_calls);
    g_test_add_func("/portal/r4-secure-token-metadata-and-links", test_r4_secure_token_metadata_and_links);
    return g_test_run();
}
