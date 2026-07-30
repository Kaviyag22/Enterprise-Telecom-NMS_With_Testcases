/*********************************************************************
 *  monitoring.c - MODULE 2 : MONITORING MODULE
 *
 *  Responsibilities:
 *    - Poll every registered device at each cycle
 *    - Simulate live sensor readings (CPU, memory, signal, temp)
 *    - Update performance counters for Module 5
 *    - Hand each device to the Fault Detection module (Module 3)
 *    - Refresh persistent storage and the web dashboard
 *********************************************************************/

#include "nms.h"

void pollDevices(void)
{
    int i;

    if (deviceCount == 0)
    {
        printf("No devices to monitor. Ask ADMIN to add devices first.\n");
        return;
    }

    printf("\n--- Polling %d device(s) ---\n", deviceCount);
    for (i = 0; i < deviceCount; i++)
    {
        Device *d = &devices[i];

        /* -------- simulate live sensor readings -------- */
        d->cpuUsage       = rand() % 101;                 /* 0..100     */
        d->memoryUsage    = rand() % 101;                 /* 0..100     */
        d->signalStrength = -(50 + rand() % 71);          /* -50..-120  */
        d->temperature    = 30.0f + (float)(rand() % 60); /* 30..89 C   */

        /* -------- update performance counters (Module 5) -------- */
        d->totalPolls++;
        d->cpuSum += d->cpuUsage;
        d->memSum += d->memoryUsage;
        if (d->cpuUsage    > d->peakCpu) { d->peakCpu = d->cpuUsage;    }
        if (d->memoryUsage > d->peakMem) { d->peakMem = d->memoryUsage; }

        printf("Device %d (%s): CPU=%d%% MEM=%d%% SIG=%ddBm TEMP=%.1fC\n",
               d->deviceId, d->name, d->cpuUsage, d->memoryUsage,
               d->signalStrength, d->temperature);

        /* -------- fault detection (Module 3) -------- */
        checkThresholds(i);
    }

    saveDevices();
    exportDashboardData();        /* live update for the web frontend */
    logEvent("Polling cycle completed");
}

void startMonitoring(void)
{
    int cycles, c;

    cycles = readInt("Enter number of polling cycles to run (1-20): ", 1, 20);
    for (c = 1; c <= cycles; c++)
    {
        printf("\n========== POLL CYCLE %d ==========\n", c);
        pollDevices();
    }
    printf("\nMonitoring finished. Check alarms and dashboard.\n");
}
