/*********************************************************************
 *  dashboard.c - MODULE 6 : DASHBOARD MODULE
 *
 *  Responsibilities:
 *    - Console dashboard: summary counters + live device table
 *    - Web dashboard bridge: exports data.js which dashboard.html
 *      reads in the browser (auto-refreshing frontend)
 *********************************************************************/

#include "nms.h"

/* ---------------- console dashboard ---------------- */
void showDashboard(void)
{
    int i, online = 0, faulty = 0, active = 0;

    for (i = 0; i < deviceCount; i++)
    {
        if (strcmp(devices[i].status, "ONLINE") == 0) { online++; }
        else                                          { faulty++; }
    }
    for (i = 0; i < alarmCount; i++)
    {
        if (strcmp(alarms[i].status, "ACTIVE") == 0)  { active++; }
    }

    printf("\n+===================== NMS DASHBOARD =====================+\n");
    printf("|  User: %-10s Role: %-9s                        |\n",
           currentUser.username, currentUser.role);
    printf("|  Total Devices : %-4d  Online: %-4d  Faulty: %-4d       |\n",
           deviceCount, online, faulty);
    printf("|  Total Alarms  : %-4d  Active: %-4d                     |\n",
           alarmCount, active);
    printf("+---------------------------------------------------------+\n");
    printf("| %-5s %-15s %-8s %-4s %-4s %-6s %-6s  |\n",
           "ID", "NAME", "STATUS", "CPU", "MEM", "SIG", "TEMP");
    printf("+---------------------------------------------------------+\n");
    for (i = 0; i < deviceCount; i++)
    {
        printf("| %-5d %-15s %-8s %-4d %-4d %-6d %-6.1f  |\n",
               devices[i].deviceId, devices[i].name, devices[i].status,
               devices[i].cpuUsage, devices[i].memoryUsage,
               devices[i].signalStrength, devices[i].temperature);
    }
    printf("+=========================================================+\n");
}

/* ---------------- web dashboard export ---------------- */
void exportDashboardData(void)
{
    FILE  *fp;
    int    i, online = 0, faulty = 0, active = 0;
    time_t now;
    char   timeStr[30];

    fp = fopen(WEB_FILE, "w");
    if (fp == NULL)
    {
        return;                       /* frontend simply keeps old data */
    }

    for (i = 0; i < deviceCount; i++)
    {
        if (strcmp(devices[i].status, "ONLINE") == 0) { online++; }
        else                                          { faulty++; }
    }
    for (i = 0; i < alarmCount; i++)
    {
        if (strcmp(alarms[i].status, "ACTIVE") == 0)  { active++; }
    }

    now = time(NULL);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S",
             localtime(&now));

    fprintf(fp, "const nmsData = {\n");
    fprintf(fp, "  updated: \"%s\",\n", timeStr);
    fprintf(fp, "  summary: { total: %d, online: %d, faulty: %d, "
                "alarms: %d, active: %d },\n",
            deviceCount, online, faulty, alarmCount, active);

    fprintf(fp, "  devices: [\n");
    for (i = 0; i < deviceCount; i++)
    {
        Device *d      = &devices[i];
        float   uptime = 100.0f;
        if (d->totalPolls > 0)
        {
            uptime = 100.0f * (float)(d->totalPolls - d->faultyPolls)
                             / (float)d->totalPolls;
        }
        fprintf(fp, "    { id: %d, name: \"%s\", type: \"%s\", "
                    "status: \"%s\", cpu: %d, mem: %d, sig: %d, "
                    "temp: %.1f, uptime: %.1f }%s\n",
                d->deviceId, d->name, d->type, d->status,
                d->cpuUsage, d->memoryUsage, d->signalStrength,
                d->temperature, uptime,
                (i < deviceCount - 1) ? "," : "");
    }
    fprintf(fp, "  ],\n");

    fprintf(fp, "  alarms: [\n");
    for (i = 0; i < alarmCount; i++)
    {
        char at[30];
        strftime(at, sizeof(at), "%d-%m %H:%M",
                 localtime(&alarms[i].raisedTime));
        fprintf(fp, "    { id: %d, dev: %d, sev: \"%s\", "
                    "status: \"%s\", time: \"%s\", msg: \"%s\" }%s\n",
                alarms[i].alarmId, alarms[i].deviceId, alarms[i].severity,
                alarms[i].status, at, alarms[i].message,
                (i < alarmCount - 1) ? "," : "");
    }
    fprintf(fp, "  ]\n};\n");

    fclose(fp);
}
