package main

import (
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"strings"
	"time"

	"github.com/BolgarMaxym97/claude-code-desk-clock/host/internal/clock"
)

type release struct {
	TagName string `json:"tag_name"`
	Assets  []struct {
		Name string `json:"name"`
		URL  string `json:"browser_download_url"`
	} `json:"assets"`
}

// update installs firmware over the network: the latest GitHub release (sha256-checked) or a local file.
func update(args []string) error {
	c, err := loadPaired()
	if err != nil {
		return err
	}
	st, err := clock.StatusRetry(c.URL, 5*time.Second, 3)
	if err != nil {
		return fmt.Errorf("clock not reachable at %s: %v", c.URL, err)
	}
	brd, err := boardOf(st.Board)
	if err != nil {
		return err
	}
	var image []byte
	var ver string
	if f, ok := flag(args, "--file"); ok {
		image, err = os.ReadFile(f)
		ver = f
	} else {
		image, ver, err = latestImage(brd, st.FW, has(args, "--force"))
	}
	if err != nil || image == nil {
		return err
	}
	if err := brd.check(image); err != nil {
		return err
	}
	if !yes(fmt.Sprintf("Install %s on the clock (now %s)? The screen goes blank for ~30 s.", ver, st.FW), has(args, "--yes")) {
		return errors.New("aborted")
	}
	fmt.Println("Uploading…")
	if err := clock.Upload(c.URL, c.Token, st.Board, image, 120*time.Second); err != nil {
		return err
	}
	fmt.Print("Clock is restarting")
	for i := 0; i < 45; i++ {
		time.Sleep(2 * time.Second)
		fmt.Print(".")
		if s, err := clock.GetStatus(c.URL, 2*time.Second); err == nil && i > 2 {
			fmt.Printf("\nDone: firmware %s\n", s.FW)
			return nil
		}
	}
	return errors.New("\nthe clock did not come back yet; check its screen (Wi-Fi setup?) and run `claude-clock status`")
}

func latestImage(brd board, current string, force bool) ([]byte, string, error) {
	var r release
	if err := getJSON("https://api.github.com/repos/"+githubRepo+"/releases/latest", &r); err != nil {
		return nil, "", fmt.Errorf("cannot read the latest release: %v", err)
	}
	ver := strings.TrimPrefix(r.TagName, "v")
	if ver == current && !force {
		fmt.Println("The clock already has the latest firmware", ver)
		return nil, "", nil
	}
	var binURL, sumURL string
	for _, a := range r.Assets {
		switch {
		case brd.isImage(a.Name):
			binURL = a.URL
		case strings.HasSuffix(a.Name, ".sha256") && brd.isImage(strings.TrimSuffix(a.Name, ".sha256")):
			sumURL = a.URL
		}
	}
	if binURL == "" || sumURL == "" {
		return nil, "", fmt.Errorf("the latest release has no firmware for %s", brd.name)
	}
	image, err := get(binURL, 4<<20)
	if err != nil {
		return nil, "", err
	}
	sum, err := get(sumURL, 1024)
	if err != nil {
		return nil, "", err
	}
	h := sha256.Sum256(image)
	if f := strings.Fields(string(sum)); len(f) == 0 || !strings.EqualFold(f[0], hex.EncodeToString(h[:])) {
		return nil, "", errors.New("downloaded firmware is damaged (sha256 mismatch); try again")
	}
	return image, ver, nil
}

func get(url string, limit int64) ([]byte, error) {
	resp, err := (&http.Client{Timeout: 60 * time.Second}).Get(url)
	if err != nil {
		return nil, err
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return nil, fmt.Errorf("%s: HTTP %d", url, resp.StatusCode)
	}
	return io.ReadAll(io.LimitReader(resp.Body, limit))
}

func getJSON(url string, v any) error {
	b, err := get(url, 1<<20)
	if err != nil {
		return err
	}
	return json.Unmarshal(b, v)
}
