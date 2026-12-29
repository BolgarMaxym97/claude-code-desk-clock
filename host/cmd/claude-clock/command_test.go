package main

import (
	"strings"
	"testing"
)

func TestProgramCommand(t *testing.T) {
	short := func(d string) string { return strings.Replace(d, "John Smith", "JOHNSM~1", 1) }
	same := func(d string) string { return d }
	for _, c := range []struct {
		exe     string
		windows bool
		short   func(string) string
		want    string
	}{
		{"/Users/max/.local/bin/claude-clock", false, same, `"/Users/max/.local/bin/claude-clock"`},
		{"C:/Users/max/claude-clock/claude-clock.exe", true, same, "C:/Users/max/claude-clock/claude-clock.exe"},
		{"C:/Users/Максим/claude-clock.exe", true, same, "C:/Users/Максим/claude-clock.exe"},
		{"C:/Users/John Smith/claude-clock.exe", true, short, "C:/Users/JOHNSM~1/claude-clock.exe"},
		{"C:/Users/John Smith/claude-clock.exe", true, same, `"C:/Users/John Smith/claude-clock.exe"`}, // no short names
	} {
		if got := programCommand(c.exe, c.windows, c.short); got != c.want {
			t.Errorf("%s: got %s, want %s", c.exe, got, c.want)
		}
	}
}
