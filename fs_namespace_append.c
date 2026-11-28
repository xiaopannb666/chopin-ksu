/* ============================================================
 * KSU backport: path_umount() for Linux 4.14 (non-GKI), chopin
 *
 * Verified against the real tree: fs/namespace.c = 3576 lines,
 * no path_umount symbol exists.
 *
 * IMPORTANT - 4.14 differs from 4.19+:
 *   umount_mnt(struct mount *mnt)                       <-- 1 arg
 *   4.19+: umount_mnt(mnt, list_head *umounts)          <-- 2 args
 * A naive 4.19 backport fails with:
 *   "too many arguments to function call, expected single argument 'mnt'"
 *
 * So instead of umount_mnt we use this tree's own umount_tree(),
 * exactly the way do_umount() handles MNT_DETACH.
 *
 * Confirmed available in this file:
 *   enum umount_tree_flags { UMOUNT_SYNC=1, UMOUNT_PROPAGATE=2, UMOUNT_CONNECTED=4 }
 *   static void umount_tree(struct mount *mnt, enum umount_tree_flags how)
 *   static u64 event;
 *   namespace_lock() / namespace_unlock()
 *   lock_mount_hash() / unlock_mount_hash()
 *   real_mount()  (include/linux/mount.h)
 * ============================================================ */
#ifdef CONFIG_KSU
void path_umount(struct path *path, bool force)
{
	struct mount *mnt = real_mount(path->mnt);

	/* only unmount when the path is the mount root itself */
	if (path->dentry != path->mnt->mnt_root)
		return;

	/* unmounting the namespace root needs explicit force */
	if (mnt->mnt_parent == mnt && !force)
		return;

	namespace_lock();
	lock_mount_hash();
	event++;
	umount_tree(mnt, UMOUNT_PROPAGATE);
	unlock_mount_hash();
	namespace_unlock();
}
EXPORT_SYMBOL(path_umount);
#endif /* CONFIG_KSU */