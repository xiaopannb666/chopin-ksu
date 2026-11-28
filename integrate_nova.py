"""Pinned Nova builtin integration for the measured chopin 4.14 tree."""
from pathlib import Path
import sys

kernel = Path(sys.argv[1])
nova = Path(sys.argv[2]) / "kernel"


def replace(path, old, new):
    text = path.read_text()
    if text.count(old) != 1:
        raise RuntimeError(f"Expected exactly one anchor in {path}: {old!r}")
    path.write_text(text.replace(old, new, 1))


def inject(path, function, anchor, code):
    text = path.read_text()
    start = text.index(function)
    offset = text.index(anchor, start)
    text = text[:offset] + code + text[offset:]
    path.write_text(text)


# The pinned vendor tree accidentally selects its empty -n object list.
# Use the supplied control/hw/full/mini/panic and ARM64 implementations.
replace(kernel / "drivers/misc/mediatek/aee/mrdump/Makefile",
        "mrdump-objs := $(mrdump-objs-n)",
        "mrdump-objs := $(mrdump-objs-y)")

# static_call is not used in the builtin tree and was introduced after 4.14.
replace(nova / "kernel_includes.h", "#include <linux/static_call.h>\n", "")
# Avoid pulling KPM's 4.19+ memory API into a build with KPM disabled.
replace(nova / "kernel_compat.h", "#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 0)\n#define KSU_CAN_USE_KPM", "#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 0) && defined(CONFIG_KPM)\n#define KSU_CAN_USE_KPM")
replace(nova / "kernel_compat.h", "#ifndef __nocfi", """/* kvcalloc was introduced after 4.14; kvmalloc_array checks overflow. */
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 18, 0)
#define kvcalloc(n, size, flags) kvmalloc_array((n), (size), (flags) | __GFP_ZERO)
#endif

#ifndef __nocfi""")

inject(kernel / "fs/exec.c", "static int do_execveat_common(", "\t/*\n\t * We move the actual failure", """#ifdef CONFIG_KSU
	{
		extern int ksu_handle_execveat(int *, struct filename **, void *, void *, int *);
		ksu_handle_execveat(&fd, &filename, &argv, &envp, &flags);
	}
#endif

""")
inject(kernel / "fs/open.c", "SYSCALL_DEFINE3(faccessat,", "\tif (mode & ~S_IRWXO)", """#ifdef CONFIG_KSU
	{
		extern int ksu_handle_faccessat(int *, const char __user **, int *, int *);
		ksu_handle_faccessat(&dfd, &filename, &mode, NULL);
	}
#endif

""")
inject(kernel / "fs/stat.c", "int vfs_statx(int dfd,", "\tif ((flags & ~(AT_SYMLINK_NOFOLLOW", """#ifdef CONFIG_KSU
	{
		extern int ksu_handle_stat(int *, const char __user **, int *);
		ksu_handle_stat(&dfd, &filename, &flags);
	}
#endif

""")
inject(kernel / "fs/stat.c", "int vfs_statx_fd(", "\t\tfdput(f);", """#ifdef CONFIG_KSU
		if (!error) {
			extern void ksu_handle_vfs_fstat(int, loff_t *);
			ksu_handle_vfs_fstat(fd, &stat->size);
		}
#endif
""")
inject(kernel / "fs/read_write.c", "ssize_t vfs_read(", "\tif (!(file->f_mode & FMODE_READ))", """#ifdef CONFIG_KSU
	{
		extern bool ksu_vfs_read_hook;
		extern int ksu_handle_vfs_read(struct file **, char __user **, size_t *, loff_t **);
		if (unlikely(ksu_vfs_read_hook))
			ksu_handle_vfs_read(&file, &buf, &count, &pos);
	}
#endif

""")
inject(kernel / "kernel/reboot.c", "SYSCALL_DEFINE4(reboot,", "\t/* We only trust the superuser", """#ifdef CONFIG_KSU
	if ((unsigned int)magic1 == 0xDEADBEEF && (unsigned int)magic2 == 0xCAFEBABE) {
		extern int ksu_handle_sys_reboot(int, int, unsigned int, void __user **);
		return ksu_handle_sys_reboot(magic1, magic2, cmd, &arg);
	}
#endif

""")
print("Integrated Nova builtin manual hooks and 4.14 compatibility changes")
