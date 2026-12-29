package main

import (
	"io"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"testing"
)

// The real shell runs the command: a copy of whoami.exe stands in for claude-clock.exe.
func TestCommandRunsInPowerShell(t *testing.T) {
	for _, folder := range []string{"plain", "John Smith"} {
		dir := filepath.Join(t.TempDir(), folder)
		if err := os.MkdirAll(dir, 0o755); err != nil {
			t.Fatal(err)
		}
		exe := filepath.Join(dir, "claude-clock.exe")
		in, err := os.Open(filepath.Join(os.Getenv("SystemRoot"), "System32", "whoami.exe"))
		if err != nil {
			t.Fatal(err)
		}
		out, err := os.Create(exe)
		if err != nil {
			t.Fatal(err)
		}
		io.Copy(out, in)
		in.Close()
		out.Close()
		cmd := programCommand(filepath.ToSlash(exe), true, shortDir)
		if strings.HasPrefix(cmd, `"`) {
			t.Skip("no short names on this disk: ", cmd)
		}
		if b, err := exec.Command("powershell", "-NoProfile", "-Command", cmd+" /user").CombinedOutput(); err != nil {
			t.Errorf("powershell %s: %v\n%s", cmd, err, b)
		}
	}
}
