#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Resolve /fs/U0/<Platform>_<serial> using the same SPID fields and name
 * sanitising rules as backup.sh. */
int oe_backup_folder(const char *usb_root, char *out, size_t outsz);

/* Create the backup and logs folders and verify the USB root is writable.
 * Returns 0 only when the folder can be written; callers must not start a
 * boot-slot or uninstall operation unless this succeeds. */
int oe_backup_folder_ready(const char *usb_root, char *out, size_t outsz);

/* Recursive mkdir helper (ignores already-existing directories). */
int oe_ensure_dir(const char *path);

/* Append one line to <backup>/logs/maintenance.log and flush it.  Returns 0
 * on success.  Callers must log BEGIN before changing anything. */
int oe_log_operation(const char *usb_root, const char *fmt, ...);

/* Append one line to <folder>/logs/maintenance.log when the backup folder has
 * already been validated with oe_backup_folder_ready(). */
int oe_log_operation_in_folder(const char *folder, const char *fmt, ...);

#ifdef __cplusplus
}
#endif
