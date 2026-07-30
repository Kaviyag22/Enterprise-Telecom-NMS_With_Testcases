/*********************************************************************
 *  test_logger.c - CUnit tests for MODULE 7 (logger.c)
 *
 *  Covers: event appended with timestamp, multiple events in order,
 *  NULL-event defence, viewLogs output, missing-file message.
 *********************************************************************/

#include <CUnit/CUnit.h>
#include "test_support.h"

static int suite_init(void)  { remove_data_files(); return 0; }
static int suite_clean(void) { remove_data_files(); return 0; }

/* Read the whole log file into a static buffer */
static const char *read_log_file(void)
{
    static char buf[8192];
    FILE  *fp = fopen(LOG_FILE, "r");
    size_t n  = 0;

    buf[0] = '\0';
    if (fp != NULL)
    {
        n = fread(buf, 1, sizeof(buf) - 1, fp);
        fclose(fp);
    }
    buf[n] = '\0';
    return buf;
}

/* ---------------- logEvent ---------------- */

static void test_log_event_written_with_timestamp(void)
{
    const char *log;

    remove(LOG_FILE);
    logEvent("unit test event 001");

    log = read_log_file();
    CU_ASSERT_PTR_NOT_NULL(strstr(log, "unit test event 001"));
    /* timestamp format "[YYYY-..." -> line must start with '['   */
    CU_ASSERT_EQUAL(log[0], '[');
    CU_ASSERT_PTR_NOT_NULL(strstr(log, "20"));   /* year 20xx */
}

static void test_log_events_append_in_order(void)
{
    const char *log;
    const char *first;
    const char *second;

    remove(LOG_FILE);
    logEvent("EVENT_AAA");
    logEvent("EVENT_BBB");

    log    = read_log_file();
    first  = strstr(log, "EVENT_AAA");
    second = strstr(log, "EVENT_BBB");

    CU_ASSERT_PTR_NOT_NULL(first);
    CU_ASSERT_PTR_NOT_NULL(second);
    CU_ASSERT_TRUE(first < second);              /* order preserved */
}

/* NULL event must be ignored, not crash and not write */
static void test_log_null_event_ignored(void)
{
    const char *log;

    remove(LOG_FILE);
    logEvent(NULL);

    log = read_log_file();
    CU_ASSERT_EQUAL(strlen(log), 0);             /* nothing written */
}

/* ---------------- viewLogs ---------------- */

static void test_view_logs_prints_entries(void)
{
    const char *out;

    remove(LOG_FILE);
    logEvent("SHOW_ME_IN_VIEW");

    capture_begin();
    viewLogs();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "SHOW_ME_IN_VIEW"));
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "SYSTEM LOGS"));
}

static void test_view_logs_missing_file(void)
{
    const char *out;

    remove(LOG_FILE);

    capture_begin();
    viewLogs();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "No logs"));
}

/* ---------------- registration ---------------- */
int register_logger_suite(void)
{
    CU_pSuite s = CU_add_suite("Module 7 - Logger", suite_init, suite_clean);
    if (s == NULL) { return -1; }

    CU_add_test(s, "event written with timestamp",  test_log_event_written_with_timestamp);
    CU_add_test(s, "events append in order",        test_log_events_append_in_order);
    CU_add_test(s, "NULL event ignored",            test_log_null_event_ignored);
    CU_add_test(s, "viewLogs prints entries",       test_view_logs_prints_entries);
    CU_add_test(s, "viewLogs missing file message", test_view_logs_missing_file);
    return 0;
}
