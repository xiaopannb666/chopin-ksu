
/* path_umount backport: consume the caller's path references, as upstream does. */
#ifdef CONFIG_KSU
int path_umount(struct path *path, int flags)
{
	struct mount *mnt = real_mount(path->mnt);
	int retval = -EINVAL;

	if (flags & ~(MNT_FORCE | MNT_DETACH | MNT_EXPIRE | UMOUNT_NOFOLLOW))
		goto out;
	if (!may_mount()) {
		retval = -EPERM;
		goto out;
	}
	if (path->dentry != path->mnt->mnt_root || !check_mnt(mnt))
		goto out;
	if (mnt->mnt.mnt_flags & MNT_LOCKED)
		goto out;
	if ((flags & MNT_FORCE) && !capable(CAP_SYS_ADMIN)) {
		retval = -EPERM;
		goto out;
	}
	retval = do_umount(mnt, flags);
out:
	dput(path->dentry);
	mntput_no_expire(mnt);
	return retval;
}
EXPORT_SYMBOL_GPL(path_umount);
#endif
