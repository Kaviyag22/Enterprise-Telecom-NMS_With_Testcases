/*********************************************************************
 *  login.c - MODULE 0 : LOGIN / AUTHENTICATION MODULE
 *
 *  Responsibilities:
 *    - Load / save user accounts (users.dat)
 *    - Authenticate users with 3-attempt limit
 *    - Role-based access:  ADMIN    -> full control
 *                          OPERATOR -> monitor, view, acknowledge
 *    - Register new operators (admin only)
 *    - Password reset
 *
 *  On the very first run a default administrator account is
 *  created automatically:   username: admin   password: admin123
 *********************************************************************/

#include "nms.h"

/* ---------------- persistence ---------------- */
void saveUsers(void)
{
    FILE *fp = fopen(USER_FILE, "wb");
    if (fp == NULL)
    {
        printf("[ERROR] Could not save users.\n");
        logEvent("ERROR: saving users.dat failed");
        return;
    }
    fwrite(&userCount, sizeof(int), 1, fp);
    fwrite(users, sizeof(User), (size_t)userCount, fp);
    fclose(fp);
}

void loadUsers(void)
{
    FILE *fp = fopen(USER_FILE, "rb");

    if (fp != NULL)
    {
        if (fread(&userCount, sizeof(int), 1, fp) != 1)
        {
            userCount = 0;
        }
        if (userCount > 0 && userCount <= MAX_USERS)
        {
            if (fread(users, sizeof(User), (size_t)userCount, fp)
                != (size_t)userCount)
            {
                userCount = 0;
            }
        }
        else
        {
            userCount = 0;
        }
        fclose(fp);
    }

    /* first run: create the default administrator account */
    if (userCount == 0)
    {
        memset(&users[0], 0, sizeof(User));
        users[0].userId = 1;
        strncpy(users[0].username, "admin",    USER_LEN - 1);
        strncpy(users[0].password, "admin123", PASS_LEN - 1);
        strncpy(users[0].role,     "ADMIN",    ROLE_LEN - 1);
        userCount = 1;
        saveUsers();
        printf("[INFO] Default admin created (admin / admin123).\n");
    }
}

/* ---------------- helpers ---------------- */
static int findUserIndex(const char *username)
{
    int i;
    if (username == NULL)
    {
        return -1;
    }
    for (i = 0; i < userCount; i++)
    {
        if (strcmp(users[i].username, username) == 0)
        {
            return i;
        }
    }
    return -1;
}

int isAdmin(void)
{
    return (strcmp(currentUser.role, "ADMIN") == 0) ? 1 : 0;
}

/* ---------------- authentication ---------------- */
int loginUser(void)
{
    char username[USER_LEN];
    char password[PASS_LEN];
    char msg[MSG_LEN];
    int  attempts;
    int  idx;

    printf("\n================ LOGIN ================\n");

    for (attempts = 1; attempts <= 3; attempts++)
    {
        readString("Username: ", username, USER_LEN);
        readString("Password: ", password, PASS_LEN);

        idx = findUserIndex(username);
        if (idx != -1 && strcmp(users[idx].password, password) == 0)
        {
            currentUser = users[idx];
            snprintf(msg, sizeof(msg), "Login success: %s (%s)",
                     currentUser.username, currentUser.role);
            logEvent(msg);
            printf("\nWelcome %s!  Role: %s\n",
                   currentUser.username, currentUser.role);
            return 1;
        }

        printf("Invalid credentials. Attempt %d of 3.\n", attempts);
        snprintf(msg, sizeof(msg), "Login failed for user: %s", username);
        logEvent(msg);
    }

    printf("Too many failed attempts. Exiting for security.\n");
    logEvent("Login blocked after 3 failed attempts");
    return 0;
}

/* ---------------- registration (admin only) ---------------- */
void registerOperator(void)
{
    User u;
    char msg[MSG_LEN];

    if (!isAdmin())
    {
        printf("[ACCESS DENIED] Only ADMIN can register new users.\n");
        return;
    }
    if (userCount >= MAX_USERS)
    {
        printf("User limit reached (%d).\n", MAX_USERS);
        return;
    }

    memset(&u, 0, sizeof(User));
    readString("New operator username: ", u.username, USER_LEN);

    if (findUserIndex(u.username) != -1)
    {
        printf("Username already exists.\n");
        return;
    }

    readString("New operator password: ", u.password, PASS_LEN);
    u.userId = userCount + 1;
    strncpy(u.role, "OPERATOR", ROLE_LEN - 1);

    users[userCount] = u;
    userCount++;
    saveUsers();

    snprintf(msg, sizeof(msg), "Operator registered: %s", u.username);
    logEvent(msg);
    printf("Operator '%s' registered successfully.\n", u.username);
}

/* ---------------- password reset ---------------- */
void resetPassword(void)
{
    char username[USER_LEN];
    char newPass[PASS_LEN];
    char msg[MSG_LEN];
    int  idx;

    readString("Enter username to reset password: ", username, USER_LEN);
    idx = findUserIndex(username);
    if (idx == -1)
    {
        printf("User not found.\n");
        return;
    }

    /* an operator may reset only their own password */
    if (!isAdmin() && strcmp(currentUser.username, username) != 0)
    {
        printf("[ACCESS DENIED] Operators can reset only their own password.\n");
        return;
    }

    readString("Enter new password: ", newPass, PASS_LEN);
    strncpy(users[idx].password, newPass, PASS_LEN - 1);
    users[idx].password[PASS_LEN - 1] = '\0';

    /* keep the in-memory session consistent */
    if (strcmp(currentUser.username, username) == 0)
    {
        strncpy(currentUser.password, newPass, PASS_LEN - 1);
    }

    saveUsers();
    snprintf(msg, sizeof(msg), "Password reset for user: %s", username);
    logEvent(msg);
    printf("Password updated successfully.\n");
}
