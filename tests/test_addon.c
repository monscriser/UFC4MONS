/* Unit tests for the built-in roster/Career unlock hooks and AppContent add-on provider. */
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "../src/ufc4_addcont.c"

unsigned char *runtime_guest_image;
size_t runtime_guest_image_size;

static char mounted_guest[64], mounted_host[512];
static int mount_fail;
int runtime_file_mount(const char *guest, const char *host) {
    snprintf(mounted_guest, sizeof(mounted_guest), "%s", guest);
    snprintf(mounted_host, sizeof(mounted_host), "%s", host);
    return mount_fail ? -1 : 0;
}

static int fallback_calls;
uintptr_t runtime_content_resolve(const char *name) {
    ++fallback_calls;
    return !strcmp(name, "fallback#libSceAppContent") ? (uintptr_t)0x1234 : 0;
}

static void reset_addons(void) {
    memset(u4_addons, 0, sizeof(u4_addons));
    u4_addon_count = 0;
    u4_addons_loaded = 0;
    u4_service_adopted = 0;
    u4_service_label = 0;
    u4_roster_setting = -1;
    u4_vanity_setting = -1;
}

static void test_resolve(void) {
    fallback_calls = 0;
    assert(ufc4_content_resolve("xnd8BJzAxmk#libSceAppContent") == (uintptr_t)u4_addon_list);
    assert(ufc4_content_resolve("VANhIWcqYak#libSceAppContent") == (uintptr_t)u4_addcont_mount);
    assert(ufc4_content_resolve("3rHWaV-1KC4#libSceAppContent") == (uintptr_t)u4_addcont_unmount);
    assert(ufc4_content_resolve("xnd8BJzAxmk#wrong#module") == 0);
    assert(ufc4_content_resolve("fallback#libSceAppContent") == (uintptr_t)0x1234);
    assert(fallback_calls == 2);
    puts("PASS: AppContent NID overrides and stock fallback");
}

static void test_manifest_and_mount(void) {
    reset_addons();
    setenv("UFC4_ROSTER_UNLOCK", "1", 1);
    setenv("UFC4_VANITY_UNLOCK", "1", 1);
    char path[] = "/tmp/ufc4-addon-test-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    FILE *f = fdopen(fd, "w");
    assert(f);
    fputs("ADDON|0|LABEL00000000001|content-a|/tmp/host-a\r\n", f);
    fputs("ADDON|7|LABEL00000000002|content-b|/tmp/host-b\n", f);
    fputs("ADDON|7|SHORT|content-c|/tmp/host-c\n", f);
    fputs("ADDON|3|OTHER00000000003|content-d|/tmp/host-d\n", f);
    fputs("ignored line\n", f);
    fclose(f);
    setenv("UFC4_ADDCONT_MANIFEST", path, 1);

    unsigned char list[5 * 24];
    uint32_t hits = 0;
    memset(list, 0xaa, sizeof(list));
    /* The first service label is adopted: add-ons with any service now match it. */
    assert(u4_addon_list(7, list, 5, &hits) == 0);
    assert(hits == 4);
    assert(memcmp(list + 0, "LABEL00000000001", 16) == 0);
    assert(memcmp(list + 20, "\x04\x00\x00\x00", 4) == 0);
    assert(memcmp(list + 24, "LABEL00000000002", 16) == 0);
    assert(memcmp(list + 48, "SHORT", 5) == 0 && list[48 + 5] == 0);
    assert(memcmp(list + 72, "OTHER00000000003", 16) == 0);
    assert(memcmp(list + 92, "\x04\x00\x00\x00", 4) == 0);
    assert(list[96] == 0xaa); /* unused slots untouched */
    assert(u4_addon_count == 4);

    /* Capacity truncates the list but not the reported count. */
    unsigned char small[24];
    assert(u4_addon_list(7, small, 1, &hits) == 0);
    assert(hits == 4 && memcmp(small, "LABEL00000000001", 16) == 0);
    /* A service that is not the adopted label only sees global and its own add-ons. */
    memset(list, 0xaa, sizeof(list));
    assert(u4_addon_list(9, list, 5, &hits) == 0 && hits == 1);
    assert(memcmp(list, "LABEL00000000001", 16) == 0);
    assert(list[24] == 0xaa);
    /* hits is optional and list filling does not depend on it. */
    memset(list, 0xaa, sizeof(list));
    assert(u4_addon_list(7, list, 5, NULL) == 0);
    assert(memcmp(list, "LABEL00000000001", 16) == 0);
    assert(u4_addon_list(7, NULL, 0, &hits) == 0 && hits == 4);

    unsigned char entitlement[16] = {0};
    char mount_point[16];
    mounted_guest[0] = mounted_host[0] = 0;
    assert(u4_addcont_mount(7, entitlement, mount_point) == (int32_t)0x80d90005);
    memcpy(entitlement, "SHORT", 5);
    assert(u4_addcont_mount(7, entitlement, mount_point) == 0);
    assert(!strcmp(mounted_guest, "/addcont0") && !strcmp(mounted_host, "/tmp/host-c"));
    assert(!strcmp(mount_point, "/addcont0"));
    assert(mount_point[9] == 0 && mount_point[15] == 0);

    /* Service-specific add-on is hidden from a non-adopted service. */
    memset(entitlement, 0, sizeof(entitlement));
    memcpy(entitlement, "OTHER00000000003", 16);
    assert(u4_addcont_mount(9, entitlement, mount_point) == (int32_t)0x80d90005);
    /* Global add-on is visible to every service. */
    memset(entitlement, 0, sizeof(entitlement));
    memcpy(entitlement, "LABEL00000000001", 16);
    assert(u4_addcont_mount(9, entitlement, mount_point) == 0);
    assert(!strcmp(mounted_host, "/tmp/host-a"));
    /* The adopted service sees the service-specific add-on too. */
    memset(entitlement, 0, sizeof(entitlement));
    memcpy(entitlement, "OTHER00000000003", 16);
    assert(u4_addcont_mount(7, entitlement, mount_point) == 0);
    assert(!strcmp(mounted_host, "/tmp/host-d"));

    memset(entitlement, 0, sizeof(entitlement));
    memcpy(entitlement, "LABEL00000000002", 16);
    mount_fail = 1;
    assert(u4_addcont_mount(7, entitlement, mount_point) == (int32_t)0x80d90005);
    mount_fail = 0;

    assert(u4_addcont_mount(7, NULL, mount_point) == (int32_t)0x80d90002);
    assert(u4_addcont_mount(7, entitlement, NULL) == (int32_t)0x80d90002);
    assert(u4_addcont_unmount(mount_point) == 0);
    unlink(path);
    puts("PASS: manifest parsing, add-on list, mount and unmount");
}

static void test_env_switches(void) {
    reset_addons();
    char path[] = "/tmp/ufc4-addon-test-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0); close(fd);
    setenv("UFC4_ADDCONT_MANIFEST", path, 1);
    setenv("UFC4_ROSTER_UNLOCK", "0", 1);
    setenv("UFC4_VANITY_UNLOCK", "0", 1);
    assert(!u4_roster_enabled() && !u4_vanity_enabled());
    u4_load_addons();
    assert(u4_addons_loaded == 1 && u4_addon_count == 0);
    reset_addons();
    unsetenv("UFC4_ROSTER_UNLOCK");
    unsetenv("UFC4_VANITY_UNLOCK");
    assert(!u4_roster_enabled() && !u4_vanity_enabled());
    setenv("UFC4_ROSTER_UNLOCK", "", 1);
    reset_addons();
    assert(!u4_roster_enabled());
    setenv("UFC4_ROSTER_UNLOCK", "1", 1);
    setenv("UFC4_VANITY_UNLOCK", "1", 1);
    reset_addons();
    assert(u4_roster_enabled() && u4_vanity_enabled());
    unsetenv("UFC4_ROSTER_UNLOCK");
    unsetenv("UFC4_VANITY_UNLOCK");
    unlink(path);
    unsetenv("UFC4_ADDCONT_MANIFEST");
    puts("PASS: default-off environment switches and manifest gating");
}

static void test_guest_patch(void) {
    size_t page = (size_t)sysconf(_SC_PAGESIZE);
    unsigned char *image = mmap(NULL, page * 2, PROT_READ | PROT_WRITE,
                                MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(image != MAP_FAILED);
    runtime_guest_image = image;
    runtime_guest_image_size = page * 2;
    const unsigned char bytes[] = {0x31, 0xc0};
    assert(runtime_guest_patch(page - 1, bytes, sizeof(bytes)) == 1);
    assert(image[page - 1] == 0x31 && image[page] == 0xc0);
    assert(runtime_guest_patch(page * 2, bytes, 1) == 0);
    assert(runtime_guest_patch(page * 2 - 1, bytes, sizeof(bytes)) == 0);
    assert(runtime_guest_patch(page, NULL, sizeof(bytes)) == 0);
    assert(runtime_guest_patch(page, bytes, 0) == 0);
    runtime_guest_image = NULL;
    runtime_guest_image_size = 0;
    assert(runtime_guest_patch(0, bytes, sizeof(bytes)) == 0);
    munmap(image, page * 2);
    puts("PASS: bounded guest image patching");
}

int main(void) {
    test_resolve();
    test_manifest_and_mount();
    test_env_switches();
    test_guest_patch();
    puts("test_addon: ALL PASSED");
    return 0;
}
