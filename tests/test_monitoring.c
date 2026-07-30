/*********************************************************************
 *  test_monitoring.c - CUnit tests for MODULE 2 (monitoring.c)
 *
 *  pollDevices() uses rand(), so tests seed srand() for
 *  reproducibility and assert on INVARIANTS that must hold for
 *  every random value:
 *    - simulated readings stay inside their documented ranges
 *    - performance counters (totalPolls, sums, peaks) are updated
 *    - status ends up as either ONLINE or FAULTY
 *  startMonitoring() runs N scripted cycles.
 *********************************************************************/

#include <CUnit/CUnit.h>
#include "test_support.h"

static int suite_init(void)  { remove_data_files(); return 0; }
static int suite_clean(void) { remove_data_files(); return 0; }

/* ---------------- pollDevices ---------------- */

static void test_poll_updates_counters(void)
{
    reset_state();
    login_as_admin();
    add_test_device(1, "Dev1", "router");
    add_test_device(2, "Dev2", "tower");
    srand(12345);                      /* reproducible run */

    capture_begin();
    pollDevices();
    capture_end();

    CU_ASSERT_EQUAL(devices[0].totalPolls, 1);
    CU_ASSERT_EQUAL(devices[1].totalPolls, 1);

    /* the sums must equal the single reading after one poll */
    CU_ASSERT_EQUAL(devices[0].cpuSum, devices[0].cpuUsage);
    CU_ASSERT_EQUAL(devices[0].memSum, devices[0].memoryUsage);

    /* peaks must equal that reading too */
    CU_ASSERT_EQUAL(devices[0].peakCpu, devices[0].cpuUsage);
    CU_ASSERT_EQUAL(devices[0].peakMem, devices[0].memoryUsage);
}

static void test_poll_readings_within_documented_ranges(void)
{
    int i, cycle;

    reset_state();
    login_as_admin();
    add_test_device(1, "Dev1", "router");
    srand(999);

    /* run several cycles: every simulated value must stay in range */
    for (cycle = 0; cycle < 10; cycle++)
    {
        capture_begin();
        pollDevices();
        capture_end();

        for (i = 0; i < deviceCount; i++)
        {
            CU_ASSERT_TRUE(devices[i].cpuUsage    >= 0);
            CU_ASSERT_TRUE(devices[i].cpuUsage    <= 100);
            CU_ASSERT_TRUE(devices[i].memoryUsage >= 0);
            CU_ASSERT_TRUE(devices[i].memoryUsage <= 100);
            CU_ASSERT_TRUE(devices[i].signalStrength <= -50);
            CU_ASSERT_TRUE(devices[i].signalStrength >= -120);
            CU_ASSERT_TRUE(devices[i].temperature >= 30.0f);
            CU_ASSERT_TRUE(devices[i].temperature <= 89.0f);
        }
    }
    CU_ASSERT_EQUAL(devices[0].totalPolls, 10);
}

/* After a poll the status must be a valid value set by fault check */
static void test_poll_sets_valid_status(void)
{
    int onlineOrFaulty;

    reset_state();
    login_as_admin();
    add_test_device(1, "Dev1", "router");
    srand(7);

    capture_begin();
    pollDevices();
    capture_end();

    onlineOrFaulty =
        (strcmp(devices[0].status, "ONLINE") == 0) ||
        (strcmp(devices[0].status, "FAULTY") == 0);
    CU_ASSERT_TRUE(onlineOrFaulty);

    /* consistency: FAULTY iff at least one alarm was raised this poll */
    if (strcmp(devices[0].status, "FAULTY") == 0)
    {
        CU_ASSERT_TRUE(alarmCount > 0);
        CU_ASSERT_EQUAL(devices[0].faultyPolls, 1);
    }
    else
    {
        CU_ASSERT_EQUAL(devices[0].faultyPolls, 0);
    }
}

static void test_poll_with_no_devices(void)
{
    const char *out;

    reset_state();

    capture_begin();
    pollDevices();
    out = capture_end();

    CU_ASSERT_PTR_NOT_NULL(strstr(out, "No devices"));
    CU_ASSERT_EQUAL(alarmCount, 0);
}

/* Peak tracking must keep the maximum across many polls */
static void test_peak_tracking_across_polls(void)
{
    int cycle, maxCpuSeen = 0;

    reset_state();
    login_as_admin();
    add_test_device(1, "Dev1", "router");
    srand(2026);

    for (cycle = 0; cycle < 5; cycle++)
    {
        capture_begin();
        pollDevices();
        capture_end();
        if (devices[0].cpuUsage > maxCpuSeen)
        {
            maxCpuSeen = devices[0].cpuUsage;
        }
    }
    CU_ASSERT_EQUAL(devices[0].peakCpu, maxCpuSeen);
}

/* ---------------- startMonitoring ---------------- */

static void test_start_monitoring_runs_n_cycles(void)
{
    reset_state();
    login_as_admin();
    add_test_device(1, "Dev1", "router");
    srand(1);

    feed_input("3");                   /* number of cycles */

    capture_begin();
    startMonitoring();
    capture_end();

    CU_ASSERT_EQUAL(devices[0].totalPolls, 3);
}

/* ---------------- registration ---------------- */
int register_monitoring_suite(void)
{
    CU_pSuite s = CU_add_suite("Module 2 - Monitoring",
                               suite_init, suite_clean);
    if (s == NULL) { return -1; }

    CU_add_test(s, "poll updates perf counters",        test_poll_updates_counters);
    CU_add_test(s, "readings stay in documented range", test_poll_readings_within_documented_ranges);
    CU_add_test(s, "poll sets valid status",            test_poll_sets_valid_status);
    CU_add_test(s, "poll with zero devices",            test_poll_with_no_devices);
    CU_add_test(s, "peak tracked across polls",         test_peak_tracking_across_polls);
    CU_add_test(s, "startMonitoring runs N cycles",     test_start_monitoring_runs_n_cycles);
    return 0;
}
