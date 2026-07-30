/*********************************************************************
 *  performance.c - MODULE 5 : PERFORMANCE ANALYSIS MODULE
 *
 *  Responsibilities:
 *    - Compute per-device statistics from monitoring history:
 *        average CPU / memory usage
 *        peak    CPU / memory usage
 *        uptime percentage  = healthy polls / total polls
 *    - Present a consolidated performance table
 *********************************************************************/

#include "nms.h"

void performanceAnalysis(void)
{
    int i;

    if (deviceCount == 0)
    {
        printf("No devices available.\n");
        return;
    }

    printf("\n=================== PERFORMANCE ANALYSIS ===================\n");
    printf("%-6s %-15s %-8s %-8s %-9s %-9s %-8s\n",
           "ID", "NAME", "AVG_CPU", "AVG_MEM", "PEAK_CPU", "PEAK_MEM",
           "UPTIME%");
    printf("------------------------------------------------------------\n");

    for (i = 0; i < deviceCount; i++)
    {
        Device *d      = &devices[i];
        long    avgCpu = 0;
        long    avgMem = 0;
        float   uptime = 100.0f;

        if (d->totalPolls > 0)
        {
            avgCpu = d->cpuSum / d->totalPolls;
            avgMem = d->memSum / d->totalPolls;
            uptime = 100.0f * (float)(d->totalPolls - d->faultyPolls)
                             / (float)d->totalPolls;
        }

        printf("%-6d %-15s %-8ld %-8ld %-9d %-9d %-8.1f\n",
               d->deviceId, d->name, avgCpu, avgMem,
               d->peakCpu, d->peakMem, uptime);
    }
    printf("============================================================\n");
    logEvent("Performance analysis viewed");
}
