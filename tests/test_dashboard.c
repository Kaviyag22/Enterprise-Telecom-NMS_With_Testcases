/*********************************************************************
 *  test_dashboard.c - CUnit tests for MODULE 6 (dashboard.c)
 *
 *  Covers: console dashboard counters (online/faulty/active),
 *  data.js web export - existence, summary numbers, device and
 *  alarm records, JS syntax anchors used by dashboard.html.
 *********************************************************************/

#include <CUnit/CUnit.h>
#include "test_support.h"

static int suite_init(void)  { remove_data_files(); return 0; }
static int suite_clean(void) { remove_data_files(); return 0; }

/* Read the whole exported data.js into a static buffer */
static const char *read_web_file(void)
{
    static char buf[16384];
    FILE  *fp = fopen(WEB_FILE, "r");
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

/* ---------------- console dashboard ---------------- */

static void test_dashboard_counts_online_faulty_active(void)
{
    const char *out;
    int idx;

    reset_state();
    login_as_admin();

    add_test_device(1, "OnlineDev", "router");           /* ONLINE */
    idx = add_test_device(2, "FaultyDev", "tower");
    strncpy(devices[idx].status, "FAULTY", STATUS_LEN - 1);

    capture_begin();
    raiseAlarm(2, "CRITICAL", "active one");             /* ACTIVE  */
    raiseAlarm(2, "WARNING",  "acked one");
    capture_end();
    strncpy(alarms[1].status, "ACK", STATUS_LEN - 1);    /* now ACK */

    capture_begin();
    showDashboard();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "OnlineDev"));
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "FaultyDev"));
    /* Total Devices : 2  Online: 1  Faulty: 1 */
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "Online: 1"));
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "Faulty: 1"));
    /* Total Alarms : 2  Active: 1 */
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "Active: 1"));
}

static void test_dashboard_shows_logged_in_user(void)
{
    const char *out;

    reset_state();
    login_as_operator();               /* oper1 / OPERATOR */

    capture_begin();
    showDashboard();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "oper1"));
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "OPERATOR"));
}

/* ---------------- web export (data.js) ---------------- */

static void test_export_creates_data_js(void)
{
    FILE *fp;

    reset_state();
    remove(WEB_FILE);
    add_test_device(1, "WebDev", "router");

    exportDashboardData();

    fp = fopen(WEB_FILE, "r");
    CU_ASSERT_PTR_NOT_NULL_FATAL(fp);
    fclose(fp);
}

static void test_export_contains_summary_and_device(void)
{
    const char *js;

    reset_state();
    add_test_device(1, "WebDev", "router");
    exportDashboardData();

    js = read_web_file();

    CU_ASSERT_PTR_NOT_NULL(strstr(js, "const nmsData"));  /* JS anchor  */
    CU_ASSERT_PTR_NOT_NULL(strstr(js, "total: 1"));
    CU_ASSERT_PTR_NOT_NULL(strstr(js, "online: 1"));
    CU_ASSERT_PTR_NOT_NULL(strstr(js, "WebDev"));
    CU_ASSERT_PTR_NOT_NULL(strstr(js, "router"));
}

static void test_export_contains_alarm_records(void)
{
    const char *js;

    reset_state();
    add_test_device(7, "AlarmDev", "tower");
    capture_begin();
    raiseAlarm(7, "CRITICAL", "web visible alarm");
    capture_end();

    exportDashboardData();
    js = read_web_file();

    CU_ASSERT_PTR_NOT_NULL(strstr(js, "web visible alarm"));
    CU_ASSERT_PTR_NOT_NULL(strstr(js, "CRITICAL"));
    CU_ASSERT_PTR_NOT_NULL(strstr(js, "alarms: 1"));
    CU_ASSERT_PTR_NOT_NULL(strstr(js, "active: 1"));
}

static void test_export_with_empty_system(void)
{
    const char *js;

    reset_state();
    exportDashboardData();
    js = read_web_file();

    CU_ASSERT_PTR_NOT_NULL(strstr(js, "total: 0"));
    CU_ASSERT_PTR_NOT_NULL(strstr(js, "alarms: 0"));
}

/* ---------------- registration ---------------- */
int register_dashboard_suite(void)
{
    CU_pSuite s = CU_add_suite("Module 6 - Dashboard",
                               suite_init, suite_clean);
    if (s == NULL) { return -1; }

    CU_add_test(s, "counters online/faulty/active",     test_dashboard_counts_online_faulty_active);
    CU_add_test(s, "shows logged-in user",              test_dashboard_shows_logged_in_user);
    CU_add_test(s, "export creates data.js",            test_export_creates_data_js);
    CU_add_test(s, "export has summary + device",       test_export_contains_summary_and_device);
    CU_add_test(s, "export has alarm records",          test_export_contains_alarm_records);
    CU_add_test(s, "export works on empty system",      test_export_with_empty_system);
    return 0;
}
