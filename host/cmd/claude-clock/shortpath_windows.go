package main

import (
	"path/filepath"
	"syscall"
)

// shortDir returns the 8.3 name of a folder, or the folder itself if the disk has no short names.
func shortDir(dir string) string {
	in, err := syscall.UTF16PtrFromString(filepath.FromSlash(dir))
	if err != nil {
		return dir
	}
	buf := make([]uint16, 1024)
	n, err := syscall.GetShortPathName(in, &buf[0], uint32(len(buf)))
	if err != nil || n == 0 || int(n) >= len(buf) {
		return dir
	}
	return filepath.ToSlash(syscall.UTF16ToString(buf[:n]))
}
