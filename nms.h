/*********************************************************************
 *  nms.h - Shared header for Enterprise Telecom NMS (POC)
 *
 *  Contains: configuration constants, core structures, global data
 *  declarations, and prototypes of every module's public functions.
 *
 *  Project files:
 *    nms.h          - this header (shared by all modules)
 *    login.c        - Module 0 : Login / Authentication
 *    device.c       - Module 1 : Device Management
 *    monitoring.c   - Module 2 : Monitoring
 *    fault.c        - Module 3 : Fault Detection
 *    alarm.c        - Module 4 : Alarm Management
 *    performance.c  - Module 5 : Performance Analysis
 *    dashboard.c    - Module 6 : Dashboard (console + web export)
 *    logger.c       - Module 7 : Log Management
 *    report.c       - Module 8 : Report Generation
 *    main.c         - entry point, menus, global data
 *
 *  Build:  gcc *.c -o nms
 *********************************************************************/

#ifndef NMS_H
#define NMS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------------- Configuration / Limits ---------------- */
#define MAX_DEVICES     100
#define MAX_ALARMS      500
#define MAX_USERS       50

#define NAME_LEN        50
#define TYPE_LEN        20
#define STATUS_LEN      20
#define MSG_LEN         200
#define USER_LEN        30
#define PASS_LEN        30
#define ROLE_LEN        15

/* ---------------- Fault Detection Thresholds ---------------- */
#define CPU_THRESHOLD       90     /* percent            */
#define MEM_THRESHOLD       85     /* percent            */
#define TEMP_THRESHOLD      75.0   /* degrees Celsius    */
#define SIGNAL_THRESHOLD  (-110)   /* dBm                */

/* ---------------- Data Files ---------------- */
#define DEVICE_FILE  "devices.dat"
#define ALARM_FILE   "alarms.dat"
#define USER_FILE    "users.dat"
#define LOG_FILE     "nms_log.txt"
#define REPORT_FILE  "nms_report.txt"
#define WEB_FILE     "data.js"

/* ---------------- Core Structures ---------------- */
typedef struct
{
    int    deviceId;
    char   name[NAME_LEN];
    char   type[TYPE_LEN];        /* router / tower / switch     */
    int    cpuUsage;              /* 0 - 100 %                   */
    int    memoryUsage;           /* 0 - 100 %                   */
    int    signalStrength;        /* dBm (negative)              */
    float  temperature;           /* Celsius                     */
    char   status[STATUS_LEN];    /* ONLINE / FAULTY / OFFLINE   */

    /* performance counters used by Module 5 */
    long   totalPolls;
    long   faultyPolls;
    long   cpuSum;
    long   memSum;
    int    peakCpu;
    int    peakMem;
} Device;

typedef struct
{
    int    alarmId;
    int    deviceId;
    char   severity[STATUS_LEN];  /* CRITICAL / WARNING / INFO   */
    char   message[MSG_LEN];
    char   status[STATUS_LEN];    /* ACTIVE / ACK / CLEARED      */
    time_t raisedTime;
} Alarm;

typedef struct
{
    int  userId;
    char username[USER_LEN];
    char password[PASS_LEN];
    char role[ROLE_LEN];          /* ADMIN / OPERATOR            */
} User;

/* ---------------- Global Data (defined in main.c) ---------------- */
extern Device devices[MAX_DEVICES];
extern int    deviceCount;

extern Alarm  alarms[MAX_ALARMS];
extern int    alarmCount;

extern User   users[MAX_USERS];
extern int    userCount;

extern User   currentUser;        /* the logged-in user           */

/* ---------------- Common Input Helpers (main.c) ---------------- */
int  readInt(const char *prompt, int min, int max);
void readString(const char *prompt, char *dest, int size);

/* ---------------- Module 0 : Login (login.c) ---------------- */
void loadUsers(void);
void saveUsers(void);
int  loginUser(void);             /* returns 1 on success         */
void registerOperator(void);      /* admin-only                   */
void resetPassword(void);
int  isAdmin(void);               /* 1 if current user is ADMIN   */

/* ---------------- Module 1 : Devices (device.c) ---------------- */
void loadDevices(void);
void saveDevices(void);
int  findDeviceIndex(int id);
void addDevice(void);
void viewDevices(void);
void updateDevice(void);
void deleteDevice(void);
void searchDevice(void);

/* ---------------- Module 2 : Monitoring (monitoring.c) -------- */
void pollDevices(void);
void startMonitoring(void);

/* ---------------- Module 3 : Faults (fault.c) ----------------- */
void checkThresholds(int deviceIndex);

/* ---------------- Module 4 : Alarms (alarm.c) ----------------- */
void loadAlarms(void);
void saveAlarms(void);
void raiseAlarm(int deviceId, const char *severity, const char *message);
void viewAlarms(void);
void acknowledgeAlarm(void);

/* ---------------- Module 5 : Performance (performance.c) ------ */
void performanceAnalysis(void);

/* ---------------- Module 6 : Dashboard (dashboard.c) ---------- */
void showDashboard(void);
void exportDashboardData(void);   /* writes data.js for frontend */

/* ---------------- Module 7 : Logs (logger.c) ------------------ */
void logEvent(const char *event);
void viewLogs(void);

/* ---------------- Module 8 : Reports (report.c) --------------- */
void generateReport(void);

#endif /* NMS_H */
