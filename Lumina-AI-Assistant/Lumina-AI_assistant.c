#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#else
#include <unistd.h>
#include <dirent.h>
#include <string.h>
#endif

#ifdef _WIN32
static unsigned long long filetime_to_ull(const FILETIME *ft) {
    return (((unsigned long long)ft->dwHighDateTime) << 32) | ft->dwLowDateTime;
}

static int get_cpu_times(unsigned long long *idleTime, unsigned long long *totalTime) {
    FILETIME idleTimeFile, kernelTimeFile, userTimeFile;
    if (!GetSystemTimes(&idleTimeFile, &kernelTimeFile, &userTimeFile)) {
        return 0;
    }

    *idleTime = filetime_to_ull(&idleTimeFile);
    *totalTime = filetime_to_ull(&kernelTimeFile) + filetime_to_ull(&userTimeFile);
    return 1;
}

int get_cpu_usage(double *usage) {
    static unsigned long long lastIdle = 0;
    static unsigned long long lastTotal = 0;
    unsigned long long idleTime, totalTime;

    if (!get_cpu_times(&idleTime, &totalTime)) {
        return 0;
    }

    if (lastTotal == 0 || lastIdle == 0) {
        lastTotal = totalTime;
        lastIdle = idleTime;
        *usage = 0.0;
        return 1;
    }

    unsigned long long idleDelta = idleTime - lastIdle;
    unsigned long long totalDelta = totalTime - lastTotal;
    lastIdle = idleTime;
    lastTotal = totalTime;

    if (totalDelta == 0) {
        *usage = 0.0;
        return 1;
    }

    *usage = (double)(totalDelta - idleDelta) * 100.0 / (double)totalDelta;
    return 1;
}

void get_memory_usage(double *usedMB, double *totalMB) {
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(memInfo);
    if (!GlobalMemoryStatusEx(&memInfo)) {
        *usedMB = 0.0;
        *totalMB = 0.0;
        return;
    }

    unsigned long long totalPhys = memInfo.ullTotalPhys;
    unsigned long long availPhys = memInfo.ullAvailPhys;
    *totalMB = (double)totalPhys / (1024.0 * 1024.0);
    *usedMB = (double)(totalPhys - availPhys) / (1024.0 * 1024.0);
}

unsigned int get_process_count(void) {
    unsigned int count = 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32 processEntry;
    processEntry.dwSize = sizeof(PROCESSENTRY32);
    if (Process32First(snapshot, &processEntry)) {
        do {
            ++count;
        } while (Process32Next(snapshot, &processEntry));
    }

    CloseHandle(snapshot);
    return count;
}

void sleep_seconds(int seconds) {
    Sleep(seconds * 1000);
}
#else

int get_cpu_usage(double *usage) {
    unsigned long long a[4], b[4];
    FILE *fp = fopen("/proc/stat", "r");
    if (!fp) {
        return 0;
    }
    fscanf(fp, "%*s %llu %llu %llu %llu", &a[0], &a[1], &a[2], &a[3]);
    fclose(fp);
    sleep(1);
    fp = fopen("/proc/stat", "r");
    if (!fp) {
        return 0;
    }
    fscanf(fp, "%*s %llu %llu %llu %llu", &b[0], &b[1], &b[2], &b[3]);
    fclose(fp);

    unsigned long long idle = b[3] - a[3];
    unsigned long long total = (b[0] + b[1] + b[2] + b[3]) - (a[0] + a[1] + a[2] + a[3]);
    if (total == 0) {
        *usage = 0.0;
        return 1;
    }
    *usage = (double)(total - idle) * 100.0 / (double)total;
    return 1;
}

void get_memory_usage(double *usedMB, double *totalMB) {
    unsigned long long total = 0, available = 0;
    FILE *fp = fopen("/proc/meminfo", "r");
    if (!fp) {
        *usedMB = 0.0;
        *totalMB = 0.0;
        return;
    }

    while (!feof(fp)) {
        char key[256];
        unsigned long long value;
        if (fscanf(fp, "%255s %llu kB", key, &value) != 2) {
            break;
        }
        if (strcmp(key, "MemTotal:") == 0) {
            total = value;
        } else if (strcmp(key, "MemAvailable:") == 0) {
            available = value;
        }
    }
    fclose(fp);

    *totalMB = (double)total / 1024.0;
    *usedMB = (double)(total - available) / 1024.0;
}

unsigned int get_process_count(void) {
    unsigned int count = 0;
    DIR *proc = opendir("/proc");
    if (!proc) {
        return 0;
    }

    struct dirent *entry;
    while ((entry = readdir(proc)) != NULL) {
        if (entry->d_type == DT_DIR) {
            int value = atoi(entry->d_name);
            if (value > 0) {
                count++;
            }
        }
    }
    closedir(proc);
    return count;
}

void sleep_seconds(int seconds) {
    sleep(seconds);
}
#endif

int main(void) {
    printf("--- Real-time System Monitor ---\n");
    printf("Press Ctrl+C to stop.\n\n");

    while (1) {
        double cpuUsage = 0.0;
        double usedMB = 0.0;
        double totalMB = 0.0;
        unsigned int processCount = 0;

        if (!get_cpu_usage(&cpuUsage)) {
            printf("Unable to read CPU usage.\n");
        }

        get_memory_usage(&usedMB, &totalMB);
        processCount = get_process_count();

        printf("CPU Usage: %.2f%% | RAM Used: %.0fMB / %.0fMB | Processes: %u\r", cpuUsage, usedMB, totalMB, processCount);
        fflush(stdout);
        sleep_seconds(1);
    }

    return 0;
}
