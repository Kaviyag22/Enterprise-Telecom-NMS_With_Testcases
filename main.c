/*********************************************************************
 *  main.c - ENTRY POINT + MENUS + GLOBAL DATA
 *
 *  Enterprise Telecom Network Management System (NMS) - POC
 *
 *  Flow:
 *    1. Load users, devices and alarms from files
 *    2. Login (Module 0) - 3 attempts, role-based session
 *    3. Role-based main menu:
 *         ADMIN    -> full access (device mgmt, users, all modules)
 *         OPERATOR -> monitoring, alarms, dashboard, reports
 *    4. On exit, all data is saved and the session is logged
 *
 *  Build:  gcc *.c -o nms          (or open project in Dev-C++ /
 *                                   VS Code and compile all .c files)
 *********************************************************************/

#include "nms.h"

/* ---------------- Global Data Definitions ---------------- */
Device devices[MAX_DEVICES];
int    deviceCount = 0;

Alarm  alarms[MAX_ALARMS];
int    alarmCount = 0;

User   users[MAX_USERS];
int    userCount = 0;

User   currentUser;

/* ---------------- Common Input Helpers ---------------- */
int readInt(const char *prompt, int min, int max)
{
    char buf[50];
    int  value;

    while (1)
    {
        printf("%s", prompt);
        if (fgets(buf, sizeof(buf), stdin) == NULL)
        {
            continue;
        }
        if (sscanf(buf, "%d", &value) == 1 && value >= min && value <= max)
        {
            return value;
        }
        printf("  Invalid input. Enter a number between %d and %d.\n",
               min, max);
    }
}

void readString(const char *prompt, char *dest, int size)
{
    while (1)
    {
        printf("%s", prompt);
        if (fgets(dest, size, stdin) != NULL)
        {
            dest[strcspn(dest, "\n")] = '\0';    /* strip newline */
            if (strlen(dest) > 0)
            {
                return;
            }
        }
        printf("  Input cannot be empty.\n");
    }
}

/* ---------------- Sub Menus ---------------- */
static void deviceMenu(void)
{
    int choice;
    do
    {
        printf("\n----- DEVICE MANAGEMENT (Module 1) -----\n");
        printf("1. Add Device      (ADMIN)\n");
        printf("2. View Devices\n");
        printf("3. Update Device   (ADMIN)\n");
        printf("4. Delete Device   (ADMIN)\n");
        printf("5. Search Device\n");
        printf("0. Back\n");
        choice = readInt("Choice: ", 0, 5);
        switch (choice)
        {
            case 1:  addDevice();    break;
            case 2:  viewDevices();  break;
            case 3:  updateDevice(); break;
            case 4:  deleteDevice(); break;
            case 5:  searchDevice(); break;
            default:                 break;
        }
    } while (choice != 0);
}

static void alarmMenu(void)
{
    int choice;
    do
    {
        printf("\n----- ALARM MANAGEMENT (Module 4) -----\n");
        printf("1. View Alarms\n");
        printf("2. Acknowledge Alarm\n");
        printf("0. Back\n");
        choice = readInt("Choice: ", 0, 2);
        switch (choice)
        {
            case 1:  viewAlarms();       break;
            case 2:  acknowledgeAlarm(); break;
            default:                     break;
        }
    } while (choice != 0);
}

static void userMenu(void)
{
    int choice;
    do
    {
        printf("\n----- USER MANAGEMENT (Module 0) -----\n");
        printf("1. Register New Operator (ADMIN)\n");
        printf("2. Reset Password\n");
        printf("0. Back\n");
        choice = readInt("Choice: ", 0, 2);
        switch (choice)
        {
            case 1:  registerOperator(); break;
            case 2:  resetPassword();    break;
            default:                     break;
        }
    } while (choice != 0);
}

/* ---------------- Main ---------------- */
int main(void)
{
    int choice;

    srand((unsigned int)time(NULL));

    /* load persistent data */
    loadUsers();
    loadDevices();
    loadAlarms();
    logEvent("NMS started");

    printf("=====================================================\n");
    printf("   ENTERPRISE TELECOM NETWORK MANAGEMENT SYSTEM\n");
    printf("=====================================================\n");

    /* -------- Module 0 : Login -------- */
    if (!loginUser())
    {
        logEvent("NMS stopped (login failed)");
        return 1;
    }
    exportDashboardData();

    /* -------- Role-based main menu -------- */
    do
    {
        printf("\n================= MAIN MENU =================\n");
        printf("  Logged in as: %s (%s)\n",
               currentUser.username, currentUser.role);
        printf("---------------------------------------------\n");
        printf("1. Device Management Module\n");
        printf("2. Monitoring Module (start polling)\n");
        printf("3. Alarm Management Module\n");
        printf("4. Performance Analysis Module\n");
        printf("5. Dashboard Module\n");
        printf("6. Log Management Module (ADMIN)\n");
        printf("7. Report Generation Module\n");
        printf("8. User Management (login module)\n");
        printf("0. Exit\n");
        choice = readInt("Enter choice: ", 0, 8);

        switch (choice)
        {
            case 1:
                deviceMenu();
                break;

            case 2:
                startMonitoring();          /* Modules 2 + 3 */
                break;

            case 3:
                alarmMenu();
                break;

            case 4:
                performanceAnalysis();
                break;

            case 5:
                showDashboard();
                break;

            case 6:
                if (isAdmin())
                {
                    viewLogs();
                }
                else
                {
                    printf("[ACCESS DENIED] Only ADMIN can view logs.\n");
                    logEvent("ACCESS DENIED: operator tried viewLogs");
                }
                break;

            case 7:
                generateReport();
                break;

            case 8:
                userMenu();
                break;

            default:
                break;
        }
    } while (choice != 0);

    /* -------- clean shutdown -------- */
    saveDevices();
    saveAlarms();
    saveUsers();
    exportDashboardData();
    logEvent("NMS stopped");
    printf("All data saved. Goodbye!\n");
    return 0;
}
