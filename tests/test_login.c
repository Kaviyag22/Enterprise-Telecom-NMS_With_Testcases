/*********************************************************************
 *  test_login.c - CUnit tests for MODULE 0 (login.c)
 *
 *  Covers: default admin creation, save/load round-trip, isAdmin,
 *  loginUser success + 3-attempt lockout, operator registration
 *  (incl. duplicates and access control), password reset rules.
 *********************************************************************/

#include <CUnit/CUnit.h>
#include "test_support.h"

/* ---------------- suite fixtures ---------------- */
static int suite_init(void)
{
    remove_data_files();
    return 0;
}

static int suite_clean(void)
{
    remove_data_files();
    return 0;
}

/* ---------------- tests ---------------- */

/* First run: users.dat missing -> default admin must be created */
static void test_default_admin_created(void)
{
    reset_state();
    remove(USER_FILE);

    loadUsers();

    CU_ASSERT_EQUAL(userCount, 1);
    CU_ASSERT_STRING_EQUAL(users[0].username, "admin");
    CU_ASSERT_STRING_EQUAL(users[0].password, "admin123");
    CU_ASSERT_STRING_EQUAL(users[0].role, "ADMIN");
}

/* Users written by saveUsers must come back identical via loadUsers */
static void test_save_load_roundtrip(void)
{
    reset_state();

    users[0].userId = 1;
    strcpy(users[0].username, "admin");
    strcpy(users[0].password, "admin123");
    strcpy(users[0].role, "ADMIN");
    users[1].userId = 2;
    strcpy(users[1].username, "oper1");
    strcpy(users[1].password, "op123");
    strcpy(users[1].role, "OPERATOR");
    userCount = 2;
    saveUsers();

    reset_state();
    loadUsers();

    CU_ASSERT_EQUAL(userCount, 2);
    CU_ASSERT_STRING_EQUAL(users[1].username, "oper1");
    CU_ASSERT_STRING_EQUAL(users[1].role, "OPERATOR");
}

/* isAdmin must depend only on currentUser.role */
static void test_is_admin(void)
{
    login_as_admin();
    CU_ASSERT_EQUAL(isAdmin(), 1);

    login_as_operator();
    CU_ASSERT_EQUAL(isAdmin(), 0);
}

/* Correct credentials -> loginUser returns 1 and sets currentUser */
static void test_login_success(void)
{
    reset_state();
    remove(USER_FILE);
    loadUsers();                       /* creates default admin */

    feed_input("admin");
    feed_input("admin123");

    capture_begin();
    {
        int ok = loginUser();
        CU_ASSERT_EQUAL(ok, 1);
    }
    capture_end();

    CU_ASSERT_STRING_EQUAL(currentUser.username, "admin");
    CU_ASSERT_STRING_EQUAL(currentUser.role, "ADMIN");
}

/* Wrong password 3 times -> loginUser must return 0 (lockout) */
static void test_login_three_failures(void)
{
    reset_state();
    remove(USER_FILE);
    loadUsers();

    feed_input("admin");  feed_input("wrong1");
    feed_input("admin");  feed_input("wrong2");
    feed_input("hacker"); feed_input("wrong3");

    capture_begin();
    {
        int ok = loginUser();
        CU_ASSERT_EQUAL(ok, 0);
    }
    capture_end();
}

/* Wrong twice then correct -> must still succeed on 3rd attempt */
static void test_login_success_on_third_attempt(void)
{
    reset_state();
    remove(USER_FILE);
    loadUsers();

    feed_input("admin"); feed_input("bad");
    feed_input("admin"); feed_input("bad");
    feed_input("admin"); feed_input("admin123");

    capture_begin();
    {
        int ok = loginUser();
        CU_ASSERT_EQUAL(ok, 1);
    }
    capture_end();
}

/* ADMIN can register a new operator */
static void test_register_operator_as_admin(void)
{
    reset_state();
    remove(USER_FILE);
    loadUsers();
    login_as_admin();

    feed_input("oper1");
    feed_input("op123");

    capture_begin();
    registerOperator();
    capture_end();

    CU_ASSERT_EQUAL(userCount, 2);
    CU_ASSERT_STRING_EQUAL(users[1].username, "oper1");
    CU_ASSERT_STRING_EQUAL(users[1].role, "OPERATOR");
}

/* Duplicate username must be rejected */
static void test_register_duplicate_username(void)
{
    reset_state();
    remove(USER_FILE);
    loadUsers();
    login_as_admin();

    feed_input("admin");               /* already exists */

    capture_begin();
    registerOperator();
    capture_end();

    CU_ASSERT_EQUAL(userCount, 1);     /* unchanged */
}

/* OPERATOR must be denied registration rights */
static void test_register_denied_for_operator(void)
{
    reset_state();
    remove(USER_FILE);
    loadUsers();
    login_as_operator();

    capture_begin();
    registerOperator();                /* must return before any input */
    capture_end();

    CU_ASSERT_EQUAL(userCount, 1);
}

/* ADMIN may reset any user's password */
static void test_reset_password_by_admin(void)
{
    reset_state();
    users[0].userId = 1;
    strcpy(users[0].username, "oper1");
    strcpy(users[0].password, "old");
    strcpy(users[0].role, "OPERATOR");
    userCount = 1;
    login_as_admin();

    feed_input("oper1");
    feed_input("newpass");

    capture_begin();
    resetPassword();
    capture_end();

    CU_ASSERT_STRING_EQUAL(users[0].password, "newpass");
}

/* OPERATOR must NOT reset another user's password */
static void test_reset_password_operator_denied(void)
{
    reset_state();
    users[0].userId = 1;
    strcpy(users[0].username, "admin");
    strcpy(users[0].password, "admin123");
    strcpy(users[0].role, "ADMIN");
    userCount = 1;
    login_as_operator();               /* logged in as oper1 */

    feed_input("admin");               /* tries to reset admin's pass */

    capture_begin();
    resetPassword();
    capture_end();

    CU_ASSERT_STRING_EQUAL(users[0].password, "admin123");  /* unchanged */
}

/* Resetting an unknown user must not crash / change anything */
static void test_reset_password_user_not_found(void)
{
    reset_state();
    login_as_admin();

    feed_input("ghost");

    capture_begin();
    resetPassword();
    capture_end();

    CU_ASSERT_EQUAL(userCount, 0);
}

/* ---------------- registration ---------------- */
int register_login_suite(void)
{
    CU_pSuite s = CU_add_suite("Module 0 - Login", suite_init, suite_clean);
    if (s == NULL) { return -1; }

    CU_add_test(s, "default admin auto-created",        test_default_admin_created);
    CU_add_test(s, "save/load users round-trip",        test_save_load_roundtrip);
    CU_add_test(s, "isAdmin role check",                test_is_admin);
    CU_add_test(s, "login succeeds with valid creds",   test_login_success);
    CU_add_test(s, "login blocked after 3 failures",    test_login_three_failures);
    CU_add_test(s, "login succeeds on 3rd attempt",     test_login_success_on_third_attempt);
    CU_add_test(s, "admin registers operator",          test_register_operator_as_admin);
    CU_add_test(s, "duplicate username rejected",       test_register_duplicate_username);
    CU_add_test(s, "operator denied registration",      test_register_denied_for_operator);
    CU_add_test(s, "admin resets any password",         test_reset_password_by_admin);
    CU_add_test(s, "operator denied other's password",  test_reset_password_operator_denied);
    CU_add_test(s, "reset unknown user handled",        test_reset_password_user_not_found);
    return 0;
}
