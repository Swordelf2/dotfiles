require("session"):setup {
	sync_yanked = true,
}

require("gvfs"):setup {
	save_path = (os.getenv("XDG_STATE_HOME") or os.getenv("HOME") .. "/.local/state") .. "/yazi/gvfs.private",
	save_path_automounts = (os.getenv("XDG_STATE_HOME") or os.getenv("HOME") .. "/.local/state") .. "/yazi/gvfs_automounts.private",
}
