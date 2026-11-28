/* ============================================================
 * KSU backport: path_umount() for Linux 4.14 (non-GKI)
 *
 * path_umount() was added to mainline in 4.19. KernelSU / SukiSU
 * call it from the setuid hook path. Xiaomi's chopin 4.14.186 tree
 * (verified: fs/namespace.c 3576 lines) does NOT have it.
 *
 * Appended verbatim to fs/namespace.c by the build workflow.
 * Required helpers confirmed present in this tree:
 *   - umount_mnt()      fs/namespace.c line 909
 *   - real_mount()      include/linux/mount.h
 *   - mnt_add_count()   include/linux/mount.h
 *   - include/linux/set_memory.h exists (21 lines) -> no backport needed
 * ============================================================ */
#ifdef CONFIG_KSU
void path_umount(struct path *path, bool force)
{
	struct mount *mnt = real_mount(path->mnt);
	struct mount *parent = mnt->mnt_parent;
	struct mount *m;
	LIST_HEAD(to_mnt);

	if (path->dentry != path->mnt->mnt_root)
		return;

	if (mnt == parent) {
		if (!force)
			return;
		umount_mnt(mnt, &to_mnt);
	} else {
		mntget(path->mnt);
		mnt_add_count(parent, -1);
		umount_mnt(mnt, &to_mnt);
	}

	synchronize_rcu();

	list_for_each_entry_safe(mnt, parent, &to_mnt, mnt_list) {
		list_del(&mnt->mnt_list);
		mntput(&mnt->mnt);
	}
}
EXPORT_SYMBOL(path_umount);
#endif /* CONFIG_KSU */