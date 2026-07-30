/*********************************************************************
 *  test_support.c - Shared helpers for the NMS CUnit test suite
 *
 *  Provides:
 *    1. The global data normally defined in main.c
 *    2. Scripted readInt()/readString() replacing the interactive
 *       versions in main.c (main.c is NOT linked into tests)
 *    3. State reset + fixture helpers
 *    4. stdout capture for print-only functions
 *********************************************************************/

#include "test_support.h"
#include <unistd.h>
#include <fcntl.h>

/* ================================================================
 *  1. GLOBAL DATA (mirrors the definitions in main.c)
 * ================================================================ */
Device devices[MAX_DEVICES];
int    deviceCount = 0;

Alarm  alarms[MAX_ALARMS];
int    alarmCount = 0;

User   users[MAX_USERS];
int    userCount = 0;

User   currentUser;

/* ================================================================
 *  2. SCRIPTED INPUT QUEUE
 *     Tests call feed_input("...") for every prompt the production
 *     code will show.  readInt/readString pop lines in FIFO order.
 * ================================================================ */
#define MAX_QUEUED   64
#define QUEUED_LEN  128

static char inputQueue[MAX_QUEUED][QUEUED_LEN];
static int  qHead = 0;      /* next line to consume  */
static int  qTail = 0;      /* next free slot        */

void feed_input(const char *line)
{
    if (qTail < MAX_QUEUED && line != NULL)
    {
        strncpy(inputQueue[qTail], line, QUEUED_LEN - 1);
        inputQueue[qTail][QUEUED_LEN - 1] = '\0';
        qTail++;
    }
}

void clear_input(void)
{
    qHead = 0;
    qTail = 0;
}

static const char *pop_input(void)
{
    if (qHead >= qTail)
    {
        /* A test forgot to feed input - fail loudly instead of
         * blocking forever like the real fgets() would.          */
        fprintf(stderr, "\n[TEST BUG] input queue empty!\n");
        return "0";
    }
    return inputQueue[qHead++];
}

/* ---- replacements for the helpers in main.c ---- */
int readInt(const char *prompt, int min, int max)
{
    int value = 0;

    (void)prompt;
    while (1)
    {
        const char *line = pop_input();
        if (sscanf(line, "%d", &value) == 1 && value >= min && value <= max)
        {
            return value;
        }
        if (qHead >= qTail)          /* avoid infinite loop in tests */
        {
            return min;
        }
    }
}

void readString(const char *prompt, char *dest, int size)
{
    const char *line = pop_input();

    (void)prompt;
    strncpy(dest, line, (size_t)(size - 1));
    dest[size - 1] = '\0';
}

/* ================================================================
 *  3. STATE MANAGEMENT + FIXTURES
 * ================================================================ */
void reset_state(void)
{
    memset(devices, 0, sizeof(devices));
    memset(alarms,  0, sizeof(alarms));
    memset(users,   0, sizeof(users));
    memset(&currentUser, 0, sizeof(currentUser));
    deviceCount = 0;
    alarmCount  = 0;
    userCount   = 0;
    clear_input();
}

void remove_data_files(void)
{
    remove(DEVICE_FILE);
    remove(ALARM_FILE);
    remove(USER_FILE);
    remove(LOG_FILE);
    remove(REPORT_FILE);
    remove(WEB_FILE);
}

void login_as_admin(void)
{
    memset(&currentUser, 0, sizeof(currentUser));
    currentUser.userId = 1;
    strncpy(currentUser.username, "admin", USER_LEN - 1);
    strncpy(currentUser.password, "admin123", PASS_LEN - 1);
    strncpy(currentUser.role, "ADMIN", ROLE_LEN - 1);
}

void login_as_operator(void)
{
    memset(&currentUser, 0, sizeof(currentUser));
    currentUser.userId = 2;
    strncpy(currentUser.username, "oper1", USER_LEN - 1);
    strncpy(currentUser.password, "op123", PASS_LEN - 1);
    strncpy(currentUser.role, "OPERATOR", ROLE_LEN - 1);
}

int add_test_device(int id, const char *name, const char *type)
{
    Device d;

    if (deviceCount >= MAX_DEVICES)
    {
        return -1;
    }
    memset(&d, 0, sizeof(Device));
    d.deviceId = id;
    strncpy(d.name, name, NAME_LEN - 1);
    strncpy(d.type, type, TYPE_LEN - 1);
    d.cpuUsage       = 10;      /* healthy defaults  */
    d.memoryUsage    = 10;
    d.signalStrength = -60;
    d.temperature    = 35.0f;
    strncpy(d.status, "ONLINE", STATUS_LEN - 1);

    devices[deviceCount] = d;
    deviceCount++;
    return deviceCount - 1;      /* index of new device */
}

/* ================================================================
 *  4. STDOUT CAPTURE
 *     Lets tests assert on functions that only printf() a table
 *     (showDashboard, performanceAnalysis, viewDevices, ...).
 * ================================================================ */
#define CAPTURE_FILE "test_stdout.tmp"
#define CAPTURE_MAX  16384

static int  savedStdoutFd = -1;
static char captureBuf[CAPTURE_MAX];

void capture_begin(void)
{
    int fd;

    fflush(stdout);
    savedStdoutFd = dup(fileno(stdout));
    fd = open(CAPTURE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd != -1)
    {
        dup2(fd, fileno(stdout));
        close(fd);
    }
}

const char *capture_end(void)
{
    FILE  *fp;
    size_t n = 0;

    fflush(stdout);
    if (savedStdoutFd != -1)
    {
        dup2(savedStdoutFd, fileno(stdout));   /* restore terminal */
        close(savedStdoutFd);
        savedStdoutFd = -1;
    }

    captureBuf[0] = '\0';
    fp = fopen(CAPTURE_FILE, "r");
    if (fp != NULL)
    {
        n = fread(captureBuf, 1, CAPTURE_MAX - 1, fp);
        fclose(fp);
    }
    captureBuf[n] = '\0';
    remove(CAPTURE_FILE);
    return captureBuf;
}
