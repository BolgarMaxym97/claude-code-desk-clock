package main

import (
	"path"
	"strings"
	"unicode"
)

// programCommand writes the program's path (forward slashes) so that every shell Claude Code may use can run it.
// PowerShell takes a quoted path at the start of a command for a string and fails on the word after it, so on
// Windows the path goes without quotes. A folder with a space ("John Smith") is replaced by its short name first.
func programCommand(exe string, windows bool, shortDir func(string) string) string {
	if windows {
		if !plainPath(exe) {
			exe = strings.TrimRight(shortDir(path.Dir(exe)), "/") + "/" + path.Base(exe)
		}
		if plainPath(exe) {
			return exe
		}
	}
	return `"` + exe + `"`
}

// plainPath: means the same without quotes in PowerShell, cmd.exe and Git Bash.
func plainPath(p string) bool {
	for _, r := range p {
		if !unicode.IsLetter(r) && !unicode.IsDigit(r) && !strings.ContainsRune(":/._-~", r) {
			return false
		}
	}
	return p != ""
}
