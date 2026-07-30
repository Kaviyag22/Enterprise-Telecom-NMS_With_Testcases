/*********************************************************************
 *  alarm.c - MODULE 4 : ALARM MANAGEMENT MODULE
 *
 *  Responsibilities:
 *    - Raise severity-classified alarms (CRITICAL / WARNING / INFO)
 *    - Persist the complete alarm history to alarms.dat
 *    - Display alarms with timestamps
 *    - Manage the alarm lifecycle:  ACTIVE -> ACK
 *********************************************************************/

#include "nms.h"

/* ---------------- persistence ---------------- */
void saveAlarms(void)
{
    FILE *fp = fopen(ALARM_FILE, "wb");
    if (fp == NULL)
    {
        printf("[ERROR] Could not save alarms.\n");
        logEvent("ERROR: saving alarms.dat failed");
        return;
    }
    fwrite(&alarmCount, sizeof(int), 1, fp);
    fwrite(alarms, sizeof(Alarm), (size_t)alarmCount, fp);
    fclose(fp);
}

void loadAlarms(void)
{
    FILE *fp = fopen(ALARM_FILE, "rb");
    if (fp == NULL)
    {
        return;
    }
    if (fread(&alarmCount, sizeof(int), 1, fp) != 1)
    {
        alarmCount = 0;
    }
    if (alarmCount > 0 && alarmCount <= MAX_ALARMS)
    {
        if (fread(alarms, sizeof(Alarm), (size_t)alarmCount, fp)
            != (size_t)alarmCount)
        {
            alarmCount = 0;
            logEvent("WARNING: alarms.dat corrupted, starting clean");
        }
    }
    else
    {
        alarmCount = 0;
    }
    fclose(fp);
}

/* ---------------- raise ---------------- */
void raiseAlarm(int deviceId, const char *severity, const char *message)
{
    Alarm a;
    char  msg[MSG_LEN];

    /* defensive checks */
    if (severity == NULL || message == NULL)
    {
        return;
    }
    if (alarmCount >= MAX_ALARMS)
    {
        printf("[WARN] Alarm storage full - alarm dropped.\n");
        logEvent("WARN: alarm storage full");
        return;
    }

    memset(&a, 0, sizeof(Alarm));
    a.alarmId  = alarmCount + 1;
    a.deviceId = deviceId;
    strncpy(a.severity, severity, STATUS_LEN - 1);
    strncpy(a.message,  message,  MSG_LEN - 1);
    strncpy(a.status,   "ACTIVE", STATUS_LEN - 1);
    a.raisedTime = time(NULL);

    alarms[alarmCount] = a;
    alarmCount++;
    saveAlarms();

    snprintf(msg, sizeof(msg), "ALARM [%s] Device %d: %s",
             severity, deviceId, message);
    logEvent(msg);

    printf("  >>> ALARM RAISED [%s] Device %d: %s\n",
           severity, deviceId, message);
}

/* ---------------- view ---------------- */
void viewAlarms(void)
{
    int  i;
    char timeStr[30];

    if (alarmCount == 0)
    {
        printf("No alarms recorded.\n");
        return;
    }

    printf("\n%-5s %-6s %-9s %-8s %-17s %s\n",
           "ID", "DEV", "SEVERITY", "STATUS", "TIME", "MESSAGE");
    printf("--------------------------------------------------------------------------\n");
    for (i = 0; i < alarmCount; i++)
    {
        strftime(timeStr, sizeof(timeStr), "%d-%m-%Y %H:%M",
                 localtime(&alarms[i].raisedTime));
        printf("%-5d %-6d %-9s %-8s %-17s %s\n",
               alarms[i].alarmId, alarms[i].deviceId, alarms[i].severity,
               alarms[i].status, timeStr, alarms[i].message);
    }
}

/* ---------------- acknowledge (lifecycle) ---------------- */
void acknowledgeAlarm(void)
{
    int  id, i;
    char msg[MSG_LEN];

    id = readInt("Enter Alarm ID to acknowledge: ", 1, MAX_ALARMS);
    for (i = 0; i < alarmCount; i++)
    {
        if (alarms[i].alarmId == id)
        {
            if (strcmp(alarms[i].status, "ACK") == 0)
            {
                printf("Alarm %d is already acknowledged.\n", id);
                return;
            }
            strncpy(alarms[i].status, "ACK", STATUS_LEN - 1);
            saveAlarms();
            exportDashboardData();

            snprintf(msg, sizeof(msg), "Alarm %d acknowledged by %s",
                     id, currentUser.username);
            logEvent(msg);
            printf("Alarm %d acknowledged.\n", id);
            return;
        }
    }
    printf("Alarm not found.\n");
}
