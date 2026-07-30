/*********************************************************************
 *  test_fault.c - CUnit tests for MODULE 3 (fault.c)
 *
 *  Covers every threshold branch of checkThresholds():
 *    CPU  > 90        -> CRITICAL
 *    MEM  > 85        -> WARNING
 *    TEMP > 75.0      -> CRITICAL
 *    SIG  < -110      -> WARNING
 *  plus boundary values, multi-fault, recovery, defensive bounds.
 *********************************************************************/

#include <CUnit/CUnit.h>
#include "test_support.h"

static int suite_init(void)  { remove_data_files(); return 0; }
static int suite_clean(void) { remove_data_files(); return 0; }

/* Helper: one healthy device at index 0, alarms cleared */
static int setup_one_healthy_device(void)
{
    reset_state();
    login_as_admin();
    return add_test_device(1, "Dev1", "router");
    /* healthy defaults: CPU=10 MEM=10 SIG=-60 TEMP=35.0 */
}

/* ---------------- healthy path ---------------- */

static void test_healthy_device_stays_online(void)
{
    int idx = setup_one_healthy_device();

    capture_begin();
    checkThresholds(idx);
    capture_end();

    CU_ASSERT_STRING_EQUAL(devices[idx].status, "ONLINE");
    CU_ASSERT_EQUAL(alarmCount, 0);
    CU_ASSERT_EQUAL(devices[idx].faultyPolls, 0);
}

/* ---------------- individual thresholds ---------------- */

static void test_cpu_breach_raises_critical(void)
{
    int idx = setup_one_healthy_device();
    devices[idx].cpuUsage = 95;                    /* > 90 */

    capture_begin();
    checkThresholds(idx);
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 1);
    CU_ASSERT_STRING_EQUAL(alarms[0].severity, "CRITICAL");
    CU_ASSERT_EQUAL(alarms[0].deviceId, 1);
    CU_ASSERT_STRING_EQUAL(devices[idx].status, "FAULTY");
    CU_ASSERT_EQUAL(devices[idx].faultyPolls, 1);
}

static void test_memory_breach_raises_warning(void)
{
    int idx = setup_one_healthy_device();
    devices[idx].memoryUsage = 90;                 /* > 85 */

    capture_begin();
    checkThresholds(idx);
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 1);
    CU_ASSERT_STRING_EQUAL(alarms[0].severity, "WARNING");
    CU_ASSERT_STRING_EQUAL(devices[idx].status, "FAULTY");
}

static void test_temperature_breach_raises_critical(void)
{
    int idx = setup_one_healthy_device();
    devices[idx].temperature = 80.5f;              /* > 75.0 */

    capture_begin();
    checkThresholds(idx);
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 1);
    CU_ASSERT_STRING_EQUAL(alarms[0].severity, "CRITICAL");
}

static void test_signal_breach_raises_warning(void)
{
    int idx = setup_one_healthy_device();
    devices[idx].signalStrength = -115;            /* < -110 */

    capture_begin();
    checkThresholds(idx);
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 1);
    CU_ASSERT_STRING_EQUAL(alarms[0].severity, "WARNING");
}

/* ---------------- boundary values (== threshold is healthy) ------ */

static void test_exact_threshold_values_are_healthy(void)
{
    int idx = setup_one_healthy_device();
    devices[idx].cpuUsage       = CPU_THRESHOLD;      /* 90, not > 90  */
    devices[idx].memoryUsage    = MEM_THRESHOLD;      /* 85            */
    devices[idx].temperature    = (float)TEMP_THRESHOLD; /* 75.0       */
    devices[idx].signalStrength = SIGNAL_THRESHOLD;   /* -110          */

    capture_begin();
    checkThresholds(idx);
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 0);
    CU_ASSERT_STRING_EQUAL(devices[idx].status, "ONLINE");
}

static void test_one_above_threshold_is_faulty(void)
{
    int idx = setup_one_healthy_device();
    devices[idx].cpuUsage = CPU_THRESHOLD + 1;        /* 91 -> faulty */

    capture_begin();
    checkThresholds(idx);
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 1);
    CU_ASSERT_STRING_EQUAL(devices[idx].status, "FAULTY");
}

/* ---------------- multiple simultaneous faults ---------------- */

static void test_multiple_breaches_raise_multiple_alarms(void)
{
    int idx = setup_one_healthy_device();
    devices[idx].cpuUsage       = 99;    /* CRITICAL */
    devices[idx].memoryUsage    = 95;    /* WARNING  */
    devices[idx].temperature    = 88.0f; /* CRITICAL */
    devices[idx].signalStrength = -120;  /* WARNING  */

    capture_begin();
    checkThresholds(idx);
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 4);
    CU_ASSERT_STRING_EQUAL(devices[idx].status, "FAULTY");
    CU_ASSERT_EQUAL(devices[idx].faultyPolls, 1);   /* one poll, one increment */
}

/* ---------------- recovery ---------------- */

/* FAULTY device with healthy readings must return to ONLINE */
static void test_faulty_device_recovers_to_online(void)
{
    int idx = setup_one_healthy_device();
    strncpy(devices[idx].status, "FAULTY", STATUS_LEN - 1);

    capture_begin();
    checkThresholds(idx);                /* readings are healthy */
    capture_end();

    CU_ASSERT_STRING_EQUAL(devices[idx].status, "ONLINE");
    CU_ASSERT_EQUAL(alarmCount, 0);
}

/* ---------------- defensive bounds ---------------- */

static void test_invalid_index_is_ignored(void)
{
    reset_state();
    add_test_device(1, "Dev1", "router");

    capture_begin();
    checkThresholds(-1);                 /* below range */
    checkThresholds(deviceCount);        /* above range */
    checkThresholds(9999);
    capture_end();

    CU_ASSERT_EQUAL(alarmCount, 0);      /* nothing happened */
}

/* ---------------- registration ---------------- */
int register_fault_suite(void)
{
    CU_pSuite s = CU_add_suite("Module 3 - Fault Detection",
                               suite_init, suite_clean);
    if (s == NULL) { return -1; }

    CU_add_test(s, "healthy device stays ONLINE",       test_healthy_device_stays_online);
    CU_add_test(s, "CPU breach -> CRITICAL",            test_cpu_breach_raises_critical);
    CU_add_test(s, "memory breach -> WARNING",          test_memory_breach_raises_warning);
    CU_add_test(s, "temperature breach -> CRITICAL",    test_temperature_breach_raises_critical);
    CU_add_test(s, "signal breach -> WARNING",          test_signal_breach_raises_warning);
    CU_add_test(s, "values AT threshold are healthy",   test_exact_threshold_values_are_healthy);
    CU_add_test(s, "one above threshold is FAULTY",     test_one_above_threshold_is_faulty);
    CU_add_test(s, "multi-breach raises 4 alarms",      test_multiple_breaches_raise_multiple_alarms);
    CU_add_test(s, "FAULTY device recovers to ONLINE",  test_faulty_device_recovers_to_online);
    CU_add_test(s, "invalid index ignored (defensive)", test_invalid_index_is_ignored);
    return 0;
}
