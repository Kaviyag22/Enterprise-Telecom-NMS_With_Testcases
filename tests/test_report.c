/*********************************************************************
 *  test_report.c - CUnit tests for MODULE 8 (report.c)
 *
 *  Covers: report file creation, header with generating user,
 *  summary counts (devices online/faulty, alarms total/active),
 *  device rows with uptime %, alarm rows, empty-system report.
 *********************************************************************/

#include <CUnit/CUnit.h>
#include "test_support.h"

static int suite_init(void)  { remove_data_files(); return 0; }
static int suite_clean(void) { remove_data_files(); return 0; }

/* Read the whole report into a static buffer */
static const char *read_report_file(void)
{
    static char buf[16384];
    FILE  *fp = fopen(REPORT_FILE, "r");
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

/* ---------------- tests ---------------- */

static void test_report_file_created(void)
{
    FILE *fp;

    reset_state();
    login_as_admin();
    remove(REPORT_FILE);

    capture_begin();
    generateReport();
    capture_end();

    fp = fopen(REPORT_FILE, "r");
    CU_ASSERT_PTR_NOT_NULL_FATAL(fp);
    fclose(fp);
}

static void test_report_header_has_user(void)
{
    const char *rep;

    reset_state();
    login_as_admin();

    capture_begin();
    generateReport();
    capture_end();

    rep = read_report_file();
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "SYSTEM REPORT"));
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "admin"));
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "ADMIN"));
}

static void test_report_summary_counts(void)
{
    const char *rep;
    int idx;

    reset_state();
    login_as_admin();

    add_test_device(1, "OnlineDev", "router");           /* ONLINE */
    idx = add_test_device(2, "FaultyDev", "tower");
    strncpy(devices[idx].status, "FAULTY", STATUS_LEN - 1);

    capture_begin();
    raiseAlarm(2, "CRITICAL", "still active");
    raiseAlarm(2, "WARNING",  "already acked");
    capture_end();
    strncpy(alarms[1].status, "ACK", STATUS_LEN - 1);

    capture_begin();
    generateReport();
    capture_end();

    rep = read_report_file();
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "2 total, 1 online, 1 faulty"));
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "2 total, 1 active"));
}

static void test_report_device_rows_with_uptime(void)
{
    const char *rep;
    int idx;

    reset_state();
    login_as_admin();
    idx = add_test_device(5, "UptimeDev", "switch");
    devices[idx].totalPolls  = 10;
    devices[idx].faultyPolls = 2;      /* uptime = 80.0 %  */

    capture_begin();
    generateReport();
    capture_end();

    rep = read_report_file();
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "UptimeDev"));
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "80.0"));
}

static void test_report_alarm_rows(void)
{
    const char *rep;

    reset_state();
    login_as_admin();
    add_test_device(3, "AlarmDev", "router");
    capture_begin();
    raiseAlarm(3, "CRITICAL", "report visible alarm");
    capture_end();

    capture_begin();
    generateReport();
    capture_end();

    rep = read_report_file();
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "ALARM REPORT"));
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "report visible alarm"));
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "CRITICAL"));
}

static void test_report_empty_system(void)
{
    const char *rep;

    reset_state();
    login_as_admin();

    capture_begin();
    generateReport();
    capture_end();

    rep = read_report_file();
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "0 total, 0 online, 0 faulty"));
    CU_ASSERT_PTR_NOT_NULL(strstr(rep, "0 total, 0 active"));
}

/* ---------------- registration ---------------- */
int register_report_suite(void)
{
    CU_pSuite s = CU_add_suite("Module 8 - Reports", suite_init, suite_clean);
    if (s == NULL) { return -1; }

    CU_add_test(s, "report file created",           test_report_file_created);
    CU_add_test(s, "header shows generating user",  test_report_header_has_user);
    CU_add_test(s, "summary counts correct",        test_report_summary_counts);
    CU_add_test(s, "device rows include uptime",    test_report_device_rows_with_uptime);
    CU_add_test(s, "alarm rows included",           test_report_alarm_rows);
    CU_add_test(s, "empty system report",           test_report_empty_system);
    return 0;
}
