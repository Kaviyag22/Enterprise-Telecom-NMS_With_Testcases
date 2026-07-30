/*********************************************************************
 *  test_main.c - CUnit test runner for the Enterprise Telecom NMS
 *
 *  Registers one suite per module and runs everything in Basic
 *  (verbose) mode.  Exit code = number of failed assertions, so
 *  the runner integrates cleanly with make / CI pipelines.
 *
 *  Build:   make          (see tests/Makefile)
 *  Run:     make test     or  ./nms_tests
 *********************************************************************/

#include <CUnit/CUnit.h>
#include <CUnit/Basic.h>
#include "test_support.h"

int main(void)
{
    unsigned int failures;

    if (CU_initialize_registry() != CUE_SUCCESS)
    {
        return (int)CU_get_error();
    }

    /* one suite per production module */
    if (register_login_suite()       != 0 ||
        register_device_suite()      != 0 ||
        register_monitoring_suite()  != 0 ||
        register_fault_suite()       != 0 ||
        register_alarm_suite()       != 0 ||
        register_performance_suite() != 0 ||
        register_dashboard_suite()   != 0 ||
        register_logger_suite()      != 0 ||
        register_report_suite()      != 0)
    {
        CU_cleanup_registry();
        return (int)CU_get_error();
    }

    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();

    failures = CU_get_number_of_failures();
    CU_cleanup_registry();

    /* leave the working directory clean */
    remove_data_files();

    return (failures > 0) ? 1 : 0;
}
