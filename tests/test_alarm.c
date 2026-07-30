/*********************************************************************
 *  test_alarm.c - CUnit tests for MODULE 4 (alarm.c)
 *
 *  Covers: raiseAlarm field population + id sequence, NULL-argument
 *  defence, storage-full drop, save/load round-trip, lifecycle
 *  ACTIVE -> ACK (incl. double-ack and unknown id), viewAlarms.
 *********************************************************************/

#include <CUnit/CUnit.h>
#include "test_support.h"

static int suite_init(void)  { remove_data_files(); return 0; }
static int suite_clean(void) { remove_data_files(); return 0; }

/* ---------------- raiseAlarm ---------------- */

static void test_raise_alarm_populates_fields(void)
{
    time_t before, after;

    reset_state();
    login_as_admin();

    before = time(NULL);
    capture_begin();
    raiseAlarm(42, "CRITICAL", "CPU usage 95% exceeded threshold 90%");
    capture_end();
    after = time(NULL);

    CU_ASSERT_EQUAL(alarmCount, 1);
    CU_ASSERT_EQUAL(alarms[0].alarmId, 1);
    CU_ASSERT_EQUAL(alarms[0].deviceId, 42);
    CU_ASSERT_STRING_EQUAL(alarms[0].severity, "CRITICAL");
    CU_ASSERT_STRING_EQUAL(alarms[0].status, "ACTIVE");
    CU_ASSERT_PTR_NOT_NULL(strstr(alarms[0].message, "CPU usage 95%"));
    CU_ASSERT_TRUE(alarms[0].raisedTime >= before);
    CU_ASSERT_TRUE(alarms[0].raisedTime <= after);
}

static void test_alarm_ids_increment(void)
{
    reset_state();
    login_as_admin();

    capture_begin();
    raiseAlarm(1, "WARNING",  "first");
    raiseAlarm(2, "CRITICAL", "second");
    raiseAlarm(3, "INFO",     "third");
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 3);
    CU_ASSERT_EQUAL(alarms[0].alarmId, 1);
    CU_ASSERT_EQUAL(alarms[1].alarmId, 2);
    CU_ASSERT_EQUAL(alarms[2].alarmId, 3);
}

/* NULL severity or message must be ignored, not crash */
static void test_raise_alarm_null_arguments(void)
{
    reset_state();

    capture_begin();
    raiseAlarm(1, NULL, "message");
    raiseAlarm(1, "CRITICAL", NULL);
    raiseAlarm(1, NULL, NULL);
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 0);
}

/* Storage full -> alarm is dropped, no overflow */
static void test_alarm_storage_full(void)
{
    reset_state();
    alarmCount = MAX_ALARMS;

    capture_begin();
    raiseAlarm(1, "CRITICAL", "should be dropped");
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, MAX_ALARMS);
}

/* ---------------- persistence ---------------- */

static void test_save_load_roundtrip(void)
{
    reset_state();
    login_as_admin();

    capture_begin();
    raiseAlarm(10, "WARNING", "persist me");
    capture_end();

    reset_state();
    loadAlarms();

    CU_ASSERT_EQUAL(alarmCount, 1);
    CU_ASSERT_EQUAL(alarms[0].deviceId, 10);
    CU_ASSERT_STRING_EQUAL(alarms[0].severity, "WARNING");
    CU_ASSERT_STRING_EQUAL(alarms[0].message, "persist me");
}

static void test_load_missing_file(void)
{
    reset_state();
    remove(ALARM_FILE);

    loadAlarms();

    CU_ASSERT_EQUAL(alarmCount, 0);
}

/* ---------------- lifecycle: ACTIVE -> ACK ---------------- */

static void test_acknowledge_alarm(void)
{
    reset_state();
    login_as_operator();               /* operators may acknowledge */

    capture_begin();
    raiseAlarm(5, "CRITICAL", "ack me");
    capture_end();

    feed_input("1");                   /* alarm id */

    capture_begin();
    acknowledgeAlarm();
    capture_end();

    CU_ASSERT_STRING_EQUAL(alarms[0].status, "ACK");
}

static void test_acknowledge_already_acked(void)
{
    const char *out;

    reset_state();
    login_as_operator();

    capture_begin();
    raiseAlarm(5, "CRITICAL", "ack me twice");
    capture_end();

    feed_input("1");
    capture_begin();
    acknowledgeAlarm();
    capture_end();

    feed_input("1");                   /* second ack of same alarm */
    capture_begin();
    acknowledgeAlarm();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "already acknowledged"));
    CU_ASSERT_STRING_EQUAL(alarms[0].status, "ACK");
}

static void test_acknowledge_unknown_id(void)
{
    const char *out;

    reset_state();
    login_as_operator();

    feed_input("77");                  /* no such alarm */

    capture_begin();
    acknowledgeAlarm();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "not found"));
}

/* ---------------- view (print-only) ---------------- */

static void test_view_alarms_output(void)
{
    const char *out;

    reset_state();
    capture_begin();
    raiseAlarm(9, "WARNING", "visible in table");
    capture_end();

    capture_begin();
    viewAlarms();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "visible in table"));
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "WARNING"));
}

static void test_view_alarms_empty(void)
{
    const char *out;

    reset_state();

    capture_begin();
    viewAlarms();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "No alarms"));
}

/* ---------------- registration ---------------- */
int register_alarm_suite(void)
{
    CU_pSuite s = CU_add_suite("Module 4 - Alarms", suite_init, suite_clean);
    if (s == NULL) { return -1; }

    CU_add_test(s, "raiseAlarm populates all fields",   test_raise_alarm_populates_fields);
    CU_add_test(s, "alarm ids increment",               test_alarm_ids_increment);
    CU_add_test(s, "NULL arguments ignored",            test_raise_alarm_null_arguments);
    CU_add_test(s, "storage full drops alarm",          test_alarm_storage_full);
    CU_add_test(s, "save/load round-trip",              test_save_load_roundtrip);
    CU_add_test(s, "load with missing file",            test_load_missing_file);
    CU_add_test(s, "acknowledge ACTIVE -> ACK",         test_acknowledge_alarm);
    CU_add_test(s, "double-ack rejected",               test_acknowledge_already_acked);
    CU_add_test(s, "ack unknown id handled",            test_acknowledge_unknown_id);
    CU_add_test(s, "viewAlarms prints table",           test_view_alarms_output);
    CU_add_test(s, "viewAlarms empty message",          test_view_alarms_empty);
    return 0;
}
