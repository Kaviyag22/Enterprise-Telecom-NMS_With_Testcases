/*********************************************************************
 *  test_performance.c - CUnit tests for MODULE 5 (performance.c)
 *
 *  performanceAnalysis() only prints, so tests build a device with
 *  KNOWN counter values, capture stdout and assert the printed
 *  averages / peaks / uptime match the expected mathematics:
 *    avgCpu  = cpuSum / totalPolls
 *    avgMem  = memSum / totalPolls
 *    uptime% = 100 * (totalPolls - faultyPolls) / totalPolls
 *********************************************************************/

#include <CUnit/CUnit.h>
#include "test_support.h"

static int suite_init(void)  { remove_data_files(); return 0; }
static int suite_clean(void) { remove_data_files(); return 0; }

static void test_average_and_peak_math(void)
{
    const char *out;
    int idx;

    reset_state();
    idx = add_test_device(1, "MathDev", "router");

    /* 4 polls, cpu readings 40+60+80+20 = 200 -> avg 50
       mem readings 10+30+50+70 = 160 -> avg 40                    */
    devices[idx].totalPolls  = 4;
    devices[idx].cpuSum      = 200;
    devices[idx].memSum      = 160;
    devices[idx].peakCpu     = 80;
    devices[idx].peakMem     = 70;
    devices[idx].faultyPolls = 1;      /* uptime = 100*3/4 = 75.0  */

    capture_begin();
    performanceAnalysis();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "MathDev"));
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "50"));     /* avg cpu   */
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "40"));     /* avg mem   */
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "80"));     /* peak cpu  */
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "75.0"));   /* uptime %  */
}

/* Zero polls must not divide by zero; uptime defaults to 100 % */
static void test_zero_polls_no_divide_by_zero(void)
{
    const char *out;

    reset_state();
    add_test_device(1, "FreshDev", "tower");   /* totalPolls = 0 */

    capture_begin();
    performanceAnalysis();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "FreshDev"));
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "100.0"));  /* default uptime */
}

/* 100 % faulty polls -> uptime 0.0 */
static void test_fully_faulty_uptime_zero(void)
{
    const char *out;
    int idx;

    reset_state();
    idx = add_test_device(1, "DeadDev", "switch");
    devices[idx].totalPolls  = 5;
    devices[idx].faultyPolls = 5;
    devices[idx].cpuSum      = 500;
    devices[idx].memSum      = 500;

    capture_begin();
    performanceAnalysis();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "0.0"));
}

static void test_no_devices_message(void)
{
    const char *out;

    reset_state();

    capture_begin();
    performanceAnalysis();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "No devices"));
}

/* Multiple devices must all appear in the table */
static void test_multiple_devices_listed(void)
{
    const char *out;

    reset_state();
    add_test_device(1, "RowOne", "router");
    add_test_device(2, "RowTwo", "tower");

    capture_begin();
    performanceAnalysis();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "RowOne"));
    CU_ASSERT_PTR_NOT_NULL(strstr(out, "RowTwo"));
}

/* ---------------- registration ---------------- */
int register_performance_suite(void)
{
    CU_pSuite s = CU_add_suite("Module 5 - Performance",
                               suite_init, suite_clean);
    if (s == NULL) { return -1; }

    CU_add_test(s, "avg/peak/uptime math correct",  test_average_and_peak_math);
    CU_add_test(s, "zero polls: no divide-by-zero", test_zero_polls_no_divide_by_zero);
    CU_add_test(s, "fully faulty -> uptime 0.0",    test_fully_faulty_uptime_zero);
    CU_add_test(s, "no devices message",            test_no_devices_message);
    CU_add_test(s, "all devices listed",            test_multiple_devices_listed);
    return 0;
}
