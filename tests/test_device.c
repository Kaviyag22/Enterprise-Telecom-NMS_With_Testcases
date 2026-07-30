/*********************************************************************
 *  test_device.c - CUnit tests for MODULE 1 (device.c)
 *
 *  Covers: persistence round-trip, corrupted-file recovery,
 *  findDeviceIndex, add (success / duplicate / RBAC / limit),
 *  update, delete (incl. array compaction), search output.
 *********************************************************************/

#include <CUnit/CUnit.h>
#include "test_support.h"

static int suite_init(void)  { remove_data_files(); return 0; }
static int suite_clean(void) { remove_data_files(); return 0; }

/* ---------------- persistence ---------------- */

static void test_save_load_roundtrip(void)
{
    reset_state();
    add_test_device(101, "CoreRouter", "router");
    add_test_device(102, "TowerA", "tower");
    saveDevices();

    reset_state();
    loadDevices();

    CU_ASSERT_EQUAL(deviceCount, 2);
    CU_ASSERT_EQUAL(devices[0].deviceId, 101);
    CU_ASSERT_STRING_EQUAL(devices[0].name, "CoreRouter");
    CU_ASSERT_STRING_EQUAL(devices[1].type, "tower");
    CU_ASSERT_STRING_EQUAL(devices[1].status, "ONLINE");
}

/* Missing file (first run) must leave deviceCount at 0, no crash */
static void test_load_missing_file(void)
{
    reset_state();
    remove(DEVICE_FILE);

    loadDevices();

    CU_ASSERT_EQUAL(deviceCount, 0);
}

/* Corrupted file (count says 5, data truncated) -> start clean */
static void test_load_corrupted_file(void)
{
    FILE *fp;
    int   bogusCount = 5;

    reset_state();
    fp = fopen(DEVICE_FILE, "wb");
    CU_ASSERT_PTR_NOT_NULL_FATAL(fp);
    fwrite(&bogusCount, sizeof(int), 1, fp);   /* header only, no records */
    fclose(fp);

    loadDevices();

    CU_ASSERT_EQUAL(deviceCount, 0);           /* recovered cleanly */
}

/* ---------------- lookup ---------------- */

static void test_find_device_index(void)
{
    reset_state();
    add_test_device(10, "A", "router");
    add_test_device(20, "B", "switch");
    add_test_device(30, "C", "tower");

    CU_ASSERT_EQUAL(findDeviceIndex(10), 0);
    CU_ASSERT_EQUAL(findDeviceIndex(30), 2);
    CU_ASSERT_EQUAL(findDeviceIndex(999), -1);   /* not present */
}

static void test_find_on_empty_list(void)
{
    reset_state();
    CU_ASSERT_EQUAL(findDeviceIndex(1), -1);
}

/* ---------------- addDevice ---------------- */

static void test_add_device_as_admin(void)
{
    reset_state();
    login_as_admin();

    feed_input("500");                 /* device id   */
    feed_input("EdgeRouter");          /* name        */
    feed_input("router");              /* type        */

    capture_begin();
    addDevice();
    capture_end();

    CU_ASSERT_EQUAL(deviceCount, 1);
    CU_ASSERT_EQUAL(devices[0].deviceId, 500);
    CU_ASSERT_STRING_EQUAL(devices[0].name, "EdgeRouter");
    CU_ASSERT_STRING_EQUAL(devices[0].status, "ONLINE");
    CU_ASSERT_EQUAL(devices[0].cpuUsage, 10);          /* healthy defaults */
    CU_ASSERT_EQUAL(devices[0].signalStrength, -60);
}

static void test_add_duplicate_id_rejected(void)
{
    reset_state();
    login_as_admin();
    add_test_device(500, "Existing", "router");

    feed_input("500");                 /* same id -> rejected before name */

    capture_begin();
    addDevice();
    capture_end();

    CU_ASSERT_EQUAL(deviceCount, 1);   /* unchanged */
}

static void test_add_denied_for_operator(void)
{
    reset_state();
    login_as_operator();

    capture_begin();
    addDevice();                       /* must return before any input */
    capture_end();

    CU_ASSERT_EQUAL(deviceCount, 0);
}

static void test_add_at_device_limit(void)
{
    reset_state();
    login_as_admin();
    deviceCount = MAX_DEVICES;         /* simulate a full table */

    capture_begin();
    addDevice();
    capture_end();

    CU_ASSERT_EQUAL(deviceCount, MAX_DEVICES);   /* no overflow */
}

/* ---------------- updateDevice ---------------- */

static void test_update_device(void)
{
    reset_state();
    login_as_admin();
    add_test_device(700, "OldName", "router");

    feed_input("700");                 /* id to update */
    feed_input("NewName");
    feed_input("switch");

    capture_begin();
    updateDevice();
    capture_end();

    CU_ASSERT_STRING_EQUAL(devices[0].name, "NewName");
    CU_ASSERT_STRING_EQUAL(devices[0].type, "switch");
}

static void test_update_not_found(void)
{
    reset_state();
    login_as_admin();
    add_test_device(700, "KeepMe", "router");

    feed_input("999");                 /* unknown id */

    capture_begin();
    updateDevice();
    capture_end();

    CU_ASSERT_STRING_EQUAL(devices[0].name, "KeepMe");
}

static void test_update_denied_for_operator(void)
{
    reset_state();
    login_as_operator();
    add_test_device(700, "KeepMe", "router");

    capture_begin();
    updateDevice();
    capture_end();

    CU_ASSERT_STRING_EQUAL(devices[0].name, "KeepMe");
}

/* ---------------- deleteDevice ---------------- */

/* Deleting the middle element must shift the tail left */
static void test_delete_middle_compacts_array(void)
{
    reset_state();
    login_as_admin();
    add_test_device(1, "First", "router");
    add_test_device(2, "Middle", "switch");
    add_test_device(3, "Last", "tower");

    feed_input("2");

    capture_begin();
    deleteDevice();
    capture_end();

    CU_ASSERT_EQUAL(deviceCount, 2);
    CU_ASSERT_EQUAL(devices[0].deviceId, 1);
    CU_ASSERT_EQUAL(devices[1].deviceId, 3);     /* shifted into slot 1 */
    CU_ASSERT_EQUAL(findDeviceIndex(2), -1);
}

static void test_delete_not_found(void)
{
    reset_state();
    login_as_admin();
    add_test_device(1, "Only", "router");

    feed_input("42");

    capture_begin();
    deleteDevice();
    capture_end();

    CU_ASSERT_EQUAL(deviceCount, 1);
}

static void test_delete_denied_for_operator(void)
{
    reset_state();
    login_as_operator();
    add_test_device(1, "Only", "router");

    capture_begin();
    deleteDevice();
    capture_end();

    CU_ASSERT_EQUAL(deviceCount, 1);
}

/* ---------------- view / search (print-only) ---------------- */

static void test_view_devices_output(void)
{
    const char *out;

    reset_state();
    add_test_device(11, "PrintMe", "router");

    capture_begin();
    viewDevices();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "PrintMe"));
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "ONLINE"));
}

static void test_view_devices_empty(void)
{
    const char *out;

    reset_state();

    capture_begin();
    viewDevices();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "No devices"));
}

static void test_search_device_found(void)
{
    const char *out;

    reset_state();
    add_test_device(77, "FindMe", "tower");
    feed_input("77");

    capture_begin();
    searchDevice();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "FindMe"));
}

/* ---------------- registration ---------------- */
int register_device_suite(void)
{
    CU_pSuite s = CU_add_suite("Module 1 - Devices", suite_init, suite_clean);
    if (s == NULL) { return -1; }

    CU_add_test(s, "save/load round-trip",              test_save_load_roundtrip);
    CU_add_test(s, "load with missing file",            test_load_missing_file);
    CU_add_test(s, "load with corrupted file",          test_load_corrupted_file);
    CU_add_test(s, "findDeviceIndex hit & miss",        test_find_device_index);
    CU_add_test(s, "find on empty list",                test_find_on_empty_list);
    CU_add_test(s, "admin adds device",                 test_add_device_as_admin);
    CU_add_test(s, "duplicate id rejected",             test_add_duplicate_id_rejected);
    CU_add_test(s, "operator denied add",               test_add_denied_for_operator);
    CU_add_test(s, "add blocked at MAX_DEVICES",        test_add_at_device_limit);
    CU_add_test(s, "update changes name & type",        test_update_device);
    CU_add_test(s, "update unknown id ignored",         test_update_not_found);
    CU_add_test(s, "operator denied update",            test_update_denied_for_operator);
    CU_add_test(s, "delete middle compacts array",      test_delete_middle_compacts_array);
    CU_add_test(s, "delete unknown id ignored",         test_delete_not_found);
    CU_add_test(s, "operator denied delete",            test_delete_denied_for_operator);
    CU_add_test(s, "viewDevices prints table",          test_view_devices_output);
    CU_add_test(s, "viewDevices empty message",         test_view_devices_empty);
    CU_add_test(s, "searchDevice prints details",       test_search_device_found);
    return 0;
}
