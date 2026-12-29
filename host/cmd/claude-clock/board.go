package main

import (
	"encoding/binary"
	"fmt"
	"strings"
)

// board is a clock hardware this program can update.
type board struct {
	name     string
	asset    string // release file name prefix
	maxImage int    // size of the update slot
	fits     func([]byte) bool
}

var boards = map[string]board{
	// 4M2M layout: the firmware must fit below 0x200000 with room to copy
	"": {"ESP8266", "SDP_", 1044464, isESP8266},
	// two 0x1F0000 slots
	"sdc2": {"SDC2 (ESP32-C2)", "ESP32C2_", 0x1F0000, isESP32C2},
}

// boardOf finds the clock's board by "board" in /status; the ESP8266 firmware doesn't send it.
func boardOf(name string) (board, error) {
	b, ok := boards[name]
	if !ok {
		return b, fmt.Errorf("this program doesn't know the clock's board %q; install the latest claude-clock first", name)
	}
	return b, nil
}

// check refuses an image that is not for this board: the clock itself may accept it and never start again.
func (b board) check(image []byte) error {
	switch {
	case !b.fits(image) || len(image) < 100000:
		return fmt.Errorf("this file is not clock firmware for %s", b.name)
	case len(image) > b.maxImage:
		return fmt.Errorf("the firmware is too big for %s: %d bytes, at most %d", b.name, len(image), b.maxImage)
	}
	return nil
}

func (b board) isImage(asset string) bool {
	return strings.HasPrefix(asset, b.asset) && strings.HasSuffix(asset, ".bin") && !strings.HasSuffix(asset, ".factory.bin")
}

// The first segment of an ESP8266 Arduino image is the bootloader, loaded at 0x4010F000.
func isESP8266(b []byte) bool {
	return len(b) > 12 && b[0] == 0xE9 && binary.LittleEndian.Uint32(b[8:]) == 0x4010F000
}

// ESP32 family: chip id in the image header (12 = ESP32-C2), then the application descriptor. The merged
// "factory" image starts with the bootloader, which has no descriptor, so it is refused.
func isESP32C2(b []byte) bool {
	return len(b) > 36 && b[0] == 0xE9 && binary.LittleEndian.Uint16(b[12:]) == 12 &&
		binary.LittleEndian.Uint32(b[32:]) == 0xABCD5432
}
