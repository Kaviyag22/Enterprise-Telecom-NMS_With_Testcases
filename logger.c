/*********************************************************************
 *  logger.c - MODULE 7 : LOG MANAGEMENT MODULE
 *
 *  Responsibilities:
 *    - Append every significant system event to nms_log.txt with a
 *      timestamp (audit trail / secure logging)
 *    - Display the complete log history on demand
 *
 *  Events logged: logins (success & failure), device changes,
 *  polling cycles, alarms, acknowledgements, reports, shutdown.
 *********************************************************************/

#include "nms.h"

void logEvent(const char *event)
{
    FILE  *fp;
    time_t now;
    char   timeStr[30];

    if (event == NULL)                /* defensive null check */
    {
        return;
    }

    fp = fopen(LOG_FILE, "a");
    if (fp == NULL)
    {
        printf("[LOG ERROR] Unable to open log file.\n");
        return;
    }

    now = time(NULL);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S",
             localtime(&now));
    fprintf(fp, "[%s] %s\n", timeStr, event);
    fclose(fp);
}

void viewLogs(void)
{
    FILE *fp;
    char  line[300];

    fp = fopen(LOG_FILE, "r");
    if (fp == NULL)
    {
        printf("No logs found.\n");
        return;
    }

    printf("\n==================== SYSTEM LOGS ====================\n");
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        printf("%s", line);
    }
    printf("=====================================================\n");
    fclose(fp);
}
