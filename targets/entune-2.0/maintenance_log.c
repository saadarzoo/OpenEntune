#include "maintenance_log.h"
#include "system_info.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void safe_name(const char *in, char *out, size_t outsz)
{
    size_t j = 0;
    for (; *in && j + 1 < outsz; in++) {
        char c = *in;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')
            out[j++] = c;
    }
    out[j] = '\0';
}

int oe_backup_folder(const char *usb_root, char *out, size_t outsz)
{
    struct oe_system_info info;
    char psafe[64], ssafe[64];
    const char *root = (usb_root && *usb_root) ? usb_root : "/fs/U0";

    if (!out || outsz == 0) return -1;
    if (oe_read_system_info(&info) != 0) return -1;
    safe_name(info.platform, psafe, sizeof(psafe));
    safe_name(info.serial, ssafe, sizeof(ssafe));
    if (!psafe[0] || !strcmp(psafe, "BAD")) strcpy(psafe, "UNKNOWN");
    if (!ssafe[0] || !strcmp(ssafe, "BAD")) strcpy(ssafe, "UNKNOWN");
    snprintf(out, outsz, "%s/%s_%s", root, psafe, ssafe);
    return 0;
}

int oe_ensure_dir(const char *path)
{
    char tmp[512];
    char *p;
    size_t n;

    if (!path || !*path) return -1;
    n = strlen(path);
    if (n >= sizeof(tmp)) return -1;
    memcpy(tmp, path, n + 1);
    while (n > 1 && tmp[n - 1] == '/') tmp[--n] = '\0';

    for (p = tmp + 1; *p; p++) {
        if (*p != '/') continue;
        *p = '\0';
        if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
        *p = '/';
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
    return 0;
}

int oe_backup_folder_ready(const char *usb_root, char *out, size_t outsz)
{
    struct stat st;
    char folder[256];
    char logs[300];
    char test[340];
    int fd;

    if (!usb_root || !*usb_root) usb_root = "/fs/U0";
    if (stat(usb_root, &st) != 0 || !S_ISDIR(st.st_mode)) return -1;
    if (oe_backup_folder(usb_root, folder, sizeof(folder)) != 0) return -1;
    if (oe_ensure_dir(folder) != 0) return -1;
    snprintf(logs, sizeof(logs), "%s/logs", folder);
    if (oe_ensure_dir(logs) != 0) return -1;
    snprintf(test, sizeof(test), "%s/.openentune_write_test", folder);
    fd = open(test, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return -1;
    if (write(fd, "ok\n", 3) != 3) {
        close(fd);
        unlink(test);
        return -1;
    }
    close(fd);
    unlink(test);
    if (out && outsz) snprintf(out, outsz, "%s", folder);
    return 0;
}

static int log_operation_v(const char *folder, const char *fmt, va_list ap)
{
    char path[320];
    char line[768];
    FILE *f;

    if (!folder || !*folder) return -1;
    snprintf(path, sizeof(path), "%s/logs/maintenance.log", folder);
    vsnprintf(line, sizeof(line), fmt, ap);
    f = fopen(path, "a");
    if (!f) return -1;
    fprintf(f, "%s\n", line);
    fflush(f);
    if (ferror(f)) {
        fclose(f);
        return -1;
    }
    fclose(f);
    return 0;
}

int oe_log_operation_in_folder(const char *folder, const char *fmt, ...)
{
    va_list ap;
    int rc;

    va_start(ap, fmt);
    rc = log_operation_v(folder, fmt, ap);
    va_end(ap);
    return rc;
}

int oe_log_operation(const char *usb_root, const char *fmt, ...)
{
    char folder[256];
    va_list ap;
    int rc;

    if (oe_backup_folder_ready(usb_root, folder, sizeof(folder)) != 0)
        return -1;
    va_start(ap, fmt);
    rc = log_operation_v(folder, fmt, ap);
    va_end(ap);
    return rc;
}
