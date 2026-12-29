package main

import (
	"encoding/binary"
	"testing"
)

func esp8266Image(size int) []byte {
	b := make([]byte, size)
	b[0] = 0xE9
	binary.LittleEndian.PutUint32(b[8:], 0x4010F000)
	return b
}

func esp32Image(size int, chip uint16) []byte {
	b := make([]byte, size)
	b[0] = 0xE9
	binary.LittleEndian.PutUint16(b[12:], chip)
	binary.LittleEndian.PutUint32(b[32:], 0xABCD5432)
	return b
}

func TestFirmwareMustMatchTheBoard(t *testing.T) {
	old, err := boardOf("")
	if err != nil {
		t.Fatal(err)
	}
	sdc2, err := boardOf("sdc2")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := boardOf("esp99"); err == nil {
		t.Error("unknown board accepted")
	}
	factory := esp32Image(1500000, 12)
	binary.LittleEndian.PutUint32(factory[32:], 0)
	for _, c := range []struct {
		name  string
		b     board
		image []byte
		ok    bool
	}{
		{"esp8266 on esp8266", old, esp8266Image(829296), true},
		{"sdc2 on sdc2", sdc2, esp32Image(1500000, 12), true},
		{"sdc2 on esp8266", old, esp32Image(900000, 12), false},
		{"esp8266 on sdc2", sdc2, esp8266Image(829296), false},
		{"esp32-c3 on sdc2", sdc2, esp32Image(1500000, 5), false},
		{"factory image on sdc2", sdc2, factory, false},
		{"too big for esp8266", old, esp8266Image(1044465), false},
		{"too big for sdc2", sdc2, esp32Image(0x1F0001, 12), false},
		{"truncated", old, esp8266Image(5000), false},
		{"empty", old, nil, false},
		{"gzip", old, []byte{0x1F, 0x8B, 8}, false},
	} {
		if err := c.b.check(c.image); (err == nil) != c.ok {
			t.Errorf("%s: %v", c.name, err)
		}
	}
}

func TestReleaseFileOfTheBoard(t *testing.T) {
	names := []string{"ESP32C2_claude-clock-v1.4.0.bin", "ESP32C2_claude-clock-v1.4.0.bin.sha256", "ESP32C2_claude-clock-v1.4.0.factory.bin",
		"SDP_claude-clock-v1.4.0.bin", "SDP_claude-clock-v1.4.0.bin.sha256", "Ultra_claude-clock-v1.4.0.bin", "claude-clock-linux-amd64"}
	for board, want := range map[string]string{"": "SDP_claude-clock-v1.4.0.bin", "sdc2": "ESP32C2_claude-clock-v1.4.0.bin"} {
		b, _ := boardOf(board)
		var got []string
		for _, n := range names {
			if b.isImage(n) {
				got = append(got, n)
			}
		}
		if len(got) != 1 || got[0] != want {
			t.Errorf("board %q: %v, want %s", board, got, want)
		}
	}
}
