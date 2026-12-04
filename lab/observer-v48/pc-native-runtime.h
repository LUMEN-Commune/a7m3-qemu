/* Isolated PC guest only. One configured carrier load on the existing UI thread. */
#ifndef A7_PC_NATIVE_RUNTIME_H
#define A7_PC_NATIVE_RUNTIME_H

#include <sys/stat.h>
#include "a7native_abi.h"
#include "pc-carrier-identity.h"

static int pc_carrier_attempted;
static void *pc_carrier_handle;

static int pc_write_serial_line(const char *line, size_t bytes)
{
    for (unsigned attempt = 0; attempt < 32; ++attempt) {
        ssize_t count = write(2, line, bytes);
        if (count == (ssize_t)bytes) return 1;
        if (count > 0) {
            (void)write(2, "\n", 1);
        } else if (count < 0 && errno == EINTR) {
            continue;
        } else if (count < 0 && errno != EAGAIN) {
            return 0;
        }
        (void)poll(NULL, 0, 10);
    }
    return 0;
}

static unsigned pc_native_stock_loaded(void)
{
    static const char *const path[] = {
        "/usr/lib/libObj.so", "/usr/lib/viewUnified2.so",
        "/usr/lib/viewUnified4.so", "/usr/lib/viewUnified6.so",
    };
    unsigned mask = 0;
    for (unsigned index = 0; index < sizeof path / sizeof path[0]; ++index) {
        void *loaded = dlopen(path[index], RTLD_NOW | RTLD_NOLOAD);
        if (loaded) {
            mask |= 1u << index;
            (void)dlclose(loaded);
        }
    }
    return mask;
}

static void pc_native_report(void)
{
    enum { REPORT_BYTES = 512, MAX_RECORDS = 100, CHUNK_BYTES = 32 };
    _Static_assert(REPORT_BYTES % CHUNK_BYTES == 0, "full carrier record geometry");
    unsigned char raw[REPORT_BYTES];
    static const char hex[] = "0123456789abcdef";
    const char *path = "/tmp/jiritsu/a7runtime-v1.bin";
    int fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) {
        record("pc.native.report.open.error", errno);
        return;
    }
    for (unsigned index = 0; index < MAX_RECORDS; ++index) {
        size_t got = 0;
        while (got < sizeof raw) {
            ssize_t count = read(fd, raw + got, sizeof raw - got);
            if (count < 0 && errno == EINTR) continue;
            if (count <= 0) break;
            got += (size_t)count;
        }
        if (got != sizeof raw) {
            record(got ? "pc.native.report.truncated" : "pc.native.report.records", got ? got : index);
            close(fd);
            return;
        }
        for (unsigned at = 0; at < sizeof raw; at += CHUNK_BYTES) {
            char line[128];
            int prefix = snprintf(line, sizeof line, "UI_A7_RUNTIME_CHUNK %u %u %u ",
                                  index + 1, at, CHUNK_BYTES);
            if (prefix < 0 || (size_t)prefix + CHUNK_BYTES * 2 + 1 > sizeof line) {
                close(fd);
                return;
            }
            for (unsigned i = 0; i < CHUNK_BYTES; ++i) {
                line[prefix + i * 2] = hex[raw[at + i] >> 4];
                line[prefix + i * 2 + 1] = hex[raw[at + i] & 15];
            }
            line[prefix + CHUNK_BYTES * 2] = '\n';
            if (!pc_write_serial_line(line, prefix + CHUNK_BYTES * 2 + 1)) {
                record("pc.native.report.serial.error", errno);
                close(fd);
                return;
            }
        }
    }
    close(fd);
    record("pc.native.report.limit", MAX_RECORDS);
}

static void pc_native_status(void)
{
    record("pc.native.status.stock_loaded_mask", pc_native_stock_loaded());
    char path[96];
    int length = snprintf(path, sizeof path, "/tmp/jiritsu/a7native-%s-%08x-0.so",
                          A7_PC_INSTALL_NONCE, (unsigned)getpid());
    if (length < 0 || (size_t)length >= sizeof path) return;
    void *resident = dlopen(path, RTLD_NOW | RTLD_NOLOAD);
    if (!resident) {
        record("pc.native.status.resident.absent", 1);
        return;
    }
    a7native_status_record_v3 status;
    int (*query)(void *, uint32_t) = dlsym(resident, "a7native_status_v3");
    int bytes = query ? query(&status, sizeof status) : 0;
    if (bytes == (int)sizeof status && status.magic == A7NATIVE_MAGIC_V3 &&
        status.version == A7NATIVE_VERSION_V3 && status.bytes == sizeof status) {
        char line[950];
        length = snprintf(line, sizeof line,
            "UI_A7_NATIVE_PATH {\"tid\":%ld,\"pid\":%u,\"phase\":%u,\"error\":%d,"
            "\"verified_stock\":%u,\"verified_new\":%u,\"slot_writes\":%u,\"input_writes\":%u,"
            "\"enabled\":%u,\"text_writes\":%u,\"failed_index\":%u,\"stock_base\":[%u,%u,%u,%u],"
            "\"stock_move\":%u,\"stock_press\":%u,\"stock_release\":%u,"
            "\"owned_press\":%u,\"owned_move\":%u,\"owned_release\":%u,"
            "\"owned_cancel\":%u,\"refused_stale\":%u,\"refused_foreign\":%u,"
            "\"capture_active\":%u,\"owner_tid\":%d}\n",
            syscall(SYS_gettid), status.process_id, status.phase, status.error,
            status.stock_verified_mask, status.new_verified_mask, status.slot_written_count,
            status.input_written_count, status.enabled, status.text_written_count, status.failed_index,
            status.stock_base[0], status.stock_base[1], status.stock_base[2], status.stock_base[3],
            status.input.stock_move, status.input.stock_press, status.input.stock_release,
            status.input.owned_press, status.input.owned_move, status.input.owned_release,
            status.input.owned_cancel, status.input.refused_stale, status.input.refused_foreign,
            status.input.active, status.input.owner_tid);
        if (length > 0 && (size_t)length < sizeof line) (void)write(2, line, length);
    } else {
        record("pc.native.status.invalid", (uintptr_t)bytes);
    }
    (void)dlclose(resident); /* Only the reference taken by this readback. */
}

static void pc_native_install(void)
{
    if (pc_carrier_attempted) {
        record("pc.native.install.already_attempted", 1);
        return;
    }
    unsigned warmed = pc_native_stock_loaded();
    if (warmed != 15u) {
        record("pc.native.install.stock_not_warmed", warmed);
        return;
    }
    pc_carrier_attempted = 1;
    if (mkdir("/tmp/jiritsu", 0700)) {
        record("pc.native.install.directory.error", errno);
        return;
    }
    record("pc.native.install.begin", 1);
    pc_carrier_handle = dlopen("/usr/lib/liba7_pc_native_carrier.so", RTLD_NOW | RTLD_LOCAL);
    if (!pc_carrier_handle) {
        const char *message = dlerror();
        char line[256];
        int length = snprintf(line, sizeof line, "UI_A7_NATIVE_LOAD_ERROR %.210s\n",
                              message ? message : "no loader message");
        if (length > 0 && (size_t)length < sizeof line) (void)write(2, line, length);
        return;
    }
    /* Constructor report proves completion. Keep the outer handle in this process. */
    record("pc.native.install.carrier_return", 1);
    pc_native_report();
    pc_native_status();
}

#endif

#define A7_PC_FNTRACE_V10 1
#include "pc-telemetry.h"
