/*********************************************************************
 *  test_support.h - Shared helpers for the NMS CUnit test suite
 *
 *  Why this file exists:
 *    - main.c owns the global data (devices[], alarms[], users[],
 *      currentUser) AND the interactive helpers readInt/readString
 *      AND main().  We cannot link main.c into the test binary,
 *      so test_support.c re-defines the globals and provides
 *      SCRIPTED versions of readInt/readString.
 *    - Tests "type" answers in advance with feed_input(), then call
 *      the real production function (addDevice, loginUser, ...).
 *********************************************************************/

#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

#include "../nms.h"

/* ---------- scripted keyboard input ---------- */
/* Queue a line of input that the next readInt/readString will consume */
void feed_input(const char *line);

/* Empty the input queue */
void clear_input(void);

/* ---------- state management ---------- */
/* Zero every global array/counter, log out, clear input queue */
void reset_state(void);

/* Delete all .dat / .txt / .js files so each suite starts clean */
void remove_data_files(void);

/* Log in as ADMIN / OPERATOR without going through loginUser() */
void login_as_admin(void);
void login_as_operator(void);

/* ---------- test fixtures ---------- */
/* Insert a healthy device directly into the global array */
int add_test_device(int id, const char *name, const char *type);

/* ---------- stdout capture (for functions that only print) ---------- */
/* Redirect stdout to a temp file ... run code ... read it back */
void capture_begin(void);
/* Ends capture; returns captured text in an internal static buffer */
const char *capture_end(void);

/* ---------- suite registration (one per module) ---------- */
int register_login_suite(void);
int register_device_suite(void);
int register_monitoring_suite(void);
int register_fault_suite(void);
int register_alarm_suite(void);
int register_performance_suite(void);
int register_dashboard_suite(void);
int register_logger_suite(void);
int register_report_suite(void);

#endif /* TEST_SUPPORT_H */
