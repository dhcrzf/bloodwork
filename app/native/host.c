// The two things /proc and /sys can't answer: NVIDIA GPU readings (NVML, loaded at run time so
// the program starts without it) and free space on a mounted filesystem.
#include <dlfcn.h>
#include <stdint.h>
#include <string.h>
#include <sys/statvfs.h>

typedef void *Device;
typedef struct { unsigned gpu, memory; } Utilization;
typedef struct { unsigned long long total, free, used; } Memory;
typedef struct { unsigned pid; unsigned long long used; unsigned gpu_instance, compute_instance; } ProcInfo;

static struct {
    int tried, ok;
    Device dev;
    int (*name)(Device, char *, unsigned);
    int (*utilization)(Device, Utilization *);
    int (*memory)(Device, Memory *);
    int (*temperature)(Device, int, unsigned *);
    int (*power)(Device, unsigned *);
    int (*power_limit)(Device, unsigned *);
    int (*fan)(Device, unsigned *);
    int (*clock)(Device, int, unsigned *);
    int (*graphics)(Device, unsigned *, ProcInfo *);
    int (*compute)(Device, unsigned *, ProcInfo *);
} nv;

static int nv_open(void) {
    if (nv.tried) return nv.ok;
    nv.tried = 1;
    void *so = dlopen("libnvidia-ml.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!so) return 0;
    int (*init)(void) = (int (*)(void))dlsym(so, "nvmlInit_v2");
    int (*handle)(unsigned, Device *) = (int (*)(unsigned, Device *))dlsym(so, "nvmlDeviceGetHandleByIndex_v2");
    *(void **)&nv.name = dlsym(so, "nvmlDeviceGetName");
    *(void **)&nv.utilization = dlsym(so, "nvmlDeviceGetUtilizationRates");
    *(void **)&nv.memory = dlsym(so, "nvmlDeviceGetMemoryInfo");
    *(void **)&nv.temperature = dlsym(so, "nvmlDeviceGetTemperature");
    *(void **)&nv.power = dlsym(so, "nvmlDeviceGetPowerUsage");
    *(void **)&nv.power_limit = dlsym(so, "nvmlDeviceGetEnforcedPowerLimit");
    *(void **)&nv.fan = dlsym(so, "nvmlDeviceGetFanSpeed");
    *(void **)&nv.clock = dlsym(so, "nvmlDeviceGetClockInfo");
    *(void **)&nv.graphics = dlsym(so, "nvmlDeviceGetGraphicsRunningProcesses_v3");
    *(void **)&nv.compute = dlsym(so, "nvmlDeviceGetComputeRunningProcesses_v3");
    nv.ok = init && handle && nv.utilization && nv.memory && init() == 0 && handle(0, &nv.dev) == 0;
    return nv.ok;
}

// The GPU's name into `out`; its length, or 0 without a readable NVIDIA GPU.
uint64_t bw_gpu_name(uint8_t *out, size_t cap) {
    if (!nv_open() || !nv.name || cap == 0 || nv.name(nv.dev, (char *)out, (unsigned)cap) != 0) return 0;
    return strnlen((char *)out, cap);
}

// out: util %, VRAM used, VRAM total, temp C, power mW, power limit mW, fan %, core MHz. 1 when read.
uint64_t bw_gpu(uint64_t *out, size_t cap) {
    if (cap < 8 || !nv_open()) return 0;
    Utilization u = {0};
    Memory m = {0};
    if (nv.utilization(nv.dev, &u) != 0 || nv.memory(nv.dev, &m) != 0) return 0;
    unsigned temp = 0, mw = 0, limit = 0, fan = 0, mhz = 0;
    if (nv.temperature) (void)nv.temperature(nv.dev, 0, &temp);
    if (nv.power) (void)nv.power(nv.dev, &mw);
    if (nv.power_limit) (void)nv.power_limit(nv.dev, &limit);
    if (nv.fan) (void)nv.fan(nv.dev, &fan);
    if (nv.clock) (void)nv.clock(nv.dev, 0, &mhz);
    uint64_t got[8] = {u.gpu, m.used, m.total, temp, mw, limit, fan, mhz};
    memcpy(out, got, sizeof got);
    return 1;
}

// Pairs of (pid, VRAM bytes) into `out`; how many pairs. A process can appear twice.
uint64_t bw_gpu_procs(uint64_t *out, size_t cap) {
    if (!nv_open()) return 0;
    uint64_t n = 0;
    int (*lists[2])(Device, unsigned *, ProcInfo *) = {nv.graphics, nv.compute};
    for (int k = 0; k < 2; k++) {
        ProcInfo procs[256];
        unsigned count = 256;
        if (!lists[k] || lists[k](nv.dev, &count, procs) != 0) continue;
        for (unsigned i = 0; i < count && (n + 1) * 2 <= cap; i++) {
            if (procs[i].used == ~0ull) continue;
            out[n * 2] = procs[i].pid;
            out[n * 2 + 1] = procs[i].used;
            n++;
        }
    }
    return n;
}

// out: bytes used, bytes usable in all (what `df` divides by). 1 when read.
uint64_t bw_disk_space(const uint8_t *path, size_t len, uint64_t *out, size_t cap) {
    char p[4096];
    struct statvfs s;
    if (cap < 2 || len >= sizeof p) return 0;
    memcpy(p, path, len);
    p[len] = 0;
    if (statvfs(p, &s) != 0 || s.f_blocks == 0) return 0;
    out[0] = (uint64_t)(s.f_blocks - s.f_bfree) * s.f_frsize;
    out[1] = out[0] + (uint64_t)s.f_bavail * s.f_frsize;
    return 1;
}
