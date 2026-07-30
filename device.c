/*********************************************************************
 *  device.c - MODULE 1 : DEVICE MANAGEMENT MODULE
 *
 *  Responsibilities:
 *    - Register, view, update, delete and search network devices
 *    - Persist all device records to devices.dat
 *    - Enforce role-based access:
 *        ADMIN    -> add / update / delete devices
 *        OPERATOR -> view / search only
 *********************************************************************/

#include "nms.h"

/* ---------------- persistence ---------------- */
void saveDevices(void)
{
    FILE *fp = fopen(DEVICE_FILE, "wb");
    if (fp == NULL)
    {
        printf("[ERROR] Could not save devices.\n");
        logEvent("ERROR: saving devices.dat failed");
        return;
    }
    fwrite(&deviceCount, sizeof(int), 1, fp);
    fwrite(devices, sizeof(Device), (size_t)deviceCount, fp);
    fclose(fp);
}

void loadDevices(void)
{
    FILE *fp = fopen(DEVICE_FILE, "rb");
    if (fp == NULL)
    {
        return;                       /* first run - nothing saved yet */
    }
    if (fread(&deviceCount, sizeof(int), 1, fp) != 1)
    {
        deviceCount = 0;
    }
    if (deviceCount > 0 && deviceCount <= MAX_DEVICES)
    {
        if (fread(devices, sizeof(Device), (size_t)deviceCount, fp)
            != (size_t)deviceCount)
        {
            deviceCount = 0;          /* corrupted file - start clean */
            logEvent("WARNING: devices.dat corrupted, starting clean");
        }
    }
    else
    {
        deviceCount = 0;
    }
    fclose(fp);
}

/* ---------------- lookup ---------------- */
int findDeviceIndex(int id)
{
    int i;
    for (i = 0; i < deviceCount; i++)
    {
        if (devices[i].deviceId == id)
        {
            return i;
        }
    }
    return -1;
}

/* ---------------- operations ---------------- */
void addDevice(void)
{
    Device d;
    char   msg[MSG_LEN];

    if (!isAdmin())
    {
        printf("[ACCESS DENIED] Only ADMIN can add devices.\n");
        logEvent("ACCESS DENIED: operator tried addDevice");
        return;
    }
    if (deviceCount >= MAX_DEVICES)
    {
        printf("Device limit reached (%d).\n", MAX_DEVICES);
        return;
    }

    memset(&d, 0, sizeof(Device));
    d.deviceId = readInt("Enter Device ID (1-9999): ", 1, 9999);

    if (findDeviceIndex(d.deviceId) != -1)
    {
        printf("Device ID %d already exists.\n", d.deviceId);
        return;
    }

    readString("Enter Device Name: ", d.name, NAME_LEN);
    readString("Enter Device Type (router/tower/switch): ", d.type, TYPE_LEN);

    /* initial healthy values before first poll */
    d.cpuUsage       = 10;
    d.memoryUsage    = 10;
    d.signalStrength = -60;
    d.temperature    = 35.0f;
    strncpy(d.status, "ONLINE", STATUS_LEN - 1);

    devices[deviceCount] = d;
    deviceCount++;
    saveDevices();
    exportDashboardData();

    snprintf(msg, sizeof(msg), "Device added: ID=%d Name=%s by %s",
             d.deviceId, d.name, currentUser.username);
    logEvent(msg);
    printf("Device added successfully.\n");
}

void viewDevices(void)
{
    int i;
    if (deviceCount == 0)
    {
        printf("No devices registered.\n");
        return;
    }
    printf("\n%-6s %-15s %-10s %-8s\n", "ID", "NAME", "TYPE", "STATUS");
    printf("------------------------------------------------\n");
    for (i = 0; i < deviceCount; i++)
    {
        printf("%-6d %-15s %-10s %-8s\n",
               devices[i].deviceId, devices[i].name,
               devices[i].type, devices[i].status);
    }
}

void updateDevice(void)
{
    int  id, idx;
    char msg[MSG_LEN];

    if (!isAdmin())
    {
        printf("[ACCESS DENIED] Only ADMIN can update devices.\n");
        logEvent("ACCESS DENIED: operator tried updateDevice");
        return;
    }

    id  = readInt("Enter Device ID to update: ", 1, 9999);
    idx = findDeviceIndex(id);
    if (idx == -1)
    {
        printf("Device not found.\n");
        return;
    }
    readString("Enter new Device Name: ", devices[idx].name, NAME_LEN);
    readString("Enter new Type (router/tower/switch): ",
               devices[idx].type, TYPE_LEN);
    saveDevices();
    exportDashboardData();

    snprintf(msg, sizeof(msg), "Device updated: ID=%d by %s",
             id, currentUser.username);
    logEvent(msg);
    printf("Device updated successfully.\n");
}

void deleteDevice(void)
{
    int  id, idx, i;
    char msg[MSG_LEN];

    if (!isAdmin())
    {
        printf("[ACCESS DENIED] Only ADMIN can delete devices.\n");
        logEvent("ACCESS DENIED: operator tried deleteDevice");
        return;
    }

    id  = readInt("Enter Device ID to delete: ", 1, 9999);
    idx = findDeviceIndex(id);
    if (idx == -1)
    {
        printf("Device not found.\n");
        return;
    }
    for (i = idx; i < deviceCount - 1; i++)
    {
        devices[i] = devices[i + 1];
    }
    deviceCount--;
    saveDevices();
    exportDashboardData();

    snprintf(msg, sizeof(msg), "Device deleted: ID=%d by %s",
             id, currentUser.username);
    logEvent(msg);
    printf("Device deleted successfully.\n");
}

void searchDevice(void)
{
    int id, idx;

    id  = readInt("Enter Device ID to search: ", 1, 9999);
    idx = findDeviceIndex(id);
    if (idx == -1)
    {
        printf("Device not found.\n");
        return;
    }
    printf("\nID: %d | Name: %s | Type: %s | Status: %s\n",
           devices[idx].deviceId, devices[idx].name,
           devices[idx].type, devices[idx].status);
    printf("CPU: %d%% | Mem: %d%% | Signal: %d dBm | Temp: %.1f C\n",
           devices[idx].cpuUsage, devices[idx].memoryUsage,
           devices[idx].signalStrength, devices[idx].temperature);
    printf("Polls: %ld | Faulty polls: %ld\n",
           devices[idx].totalPolls, devices[idx].faultyPolls);
}
