# Claude Code Desk Clock

**English** · [Українська](README.uk.md)

A tiny desk clock that shows what [Claude Code](https://claude.com/claude-code) is doing on your computer:
working, thinking, waiting for you, done. It also shows your 5-hour and 7-day usage limits. Between tasks a
pixel mascot keeps you company with 90+ little animations.

It runs on a cheap ESP8266 "smart weather clock" from AliExpress. You don't need to solder or compile anything.

<p align="center">
  <img src="docs/media/cover.png" alt="Claude Code Desk Clock">
</p>

https://github.com/user-attachments/assets/215340ce-2eeb-45b8-a00e-d6261b67464f

> Unofficial fan project. Not affiliated with, endorsed by or supported by Anthropic.
> "Claude" and "Claude Code" are trademarks of Anthropic, PBC.

## What it shows

- **What Claude is doing right now**: Bash, editing, reading, searching, sub-agents, a permission request,
  an error or done. It also shows the file or command and the project, and how full the session's **context** is
  (amber from 80 %, "compact soon" from 90 %). A permission request left alone for 5 minutes starts to pulse.
- **Several sessions at once**, from one or more computers.
- **Usage limits**: two vertical gauges (5 h and 7 d). From 70% up, each gauge also shows the time until reset
  and a pace mark.
- **Time and date** (synced over the internet), and a calm screen at night.
- **Optional info line** under the mascot, changing every 5 s: the **weather** (your own free OpenWeather key, with an icon)
  and **today with Claude**: how long Claude worked, how many answers and commits. With your calendar connected, the
  **next meeting** joins in; 10 minutes before it the line turns blue and stays. For Ukraine, an **air-raid alert** for your region takes over
  the line in red and wakes the clock (dimmed) at night. Each one can be switched off. The weather line says when
  rain or snow is coming ("rain at 18:00"), and on Mondays the line sums up **last week with Claude**.
- **Your own messages**: `claude-clock say "Build done"` puts a green card on the clock, handy at the end of a script.
- **Settings page** on the clock itself: open `http://claude-clock.local/` (or the IP address from `claude-clock status`)
  in a browser on the same network and enter the code shown on the clock.
  Language, clock face (classic, minimal, pixel, segment, flip, terminal, binary), brightness, sleep hours, weather,
  alerts, and the animations: star your favourites and play only them, switch off groups (holidays, events…), choose
  how lively the mascot is, play one now or keep one playing for minutes, hours or always, or reset it all.
- **Mascot animations**: daily scenes, weather and time-of-day events, holidays, rare surprises,
  and a Santa hat from Dec 25 to Jan 7.

The clock speaks English (default) or Ukrainian: pick it on the Wi-Fi setup page or during `claude-clock setup`. The holiday calendar is Ukrainian, with English captions.

## What you need

- **The clock.** Search AliExpress for "smart weather clock ESP8266" or "SmallTV". It is a cube about 5 cm wide with a
  1.54" 240×240 colour screen. It was tested with the version whose stock firmware is called **"SD PRO"**
  ([details](docs/HARDWARE.md)). The **GeekMagic SmallTV-Ultra** has its own file in the release; it is experimental,
  not yet confirmed on a real clock.
  **Not supported:** clocks whose update page asks for an `SDC2…` file. They look the same but have a different chip
  (ESP32-C2); see [issue #1](https://github.com/BolgarMaxym97/claude-code-desk-clock/issues/1).
- **A computer** running Claude Code: macOS, Linux or Windows.
- **Wi-Fi.** The clock and the computer must be on the same home network (2.4 GHz).

## Install (about 5 minutes)

### 1. Put the firmware on the clock

1. Set the clock up with its own instructions so it joins your Wi-Fi, then open its IP address in a browser.
2. Download `SDP_claude-clock-vX.Y.Z.bin` from the
   [latest release](https://github.com/BolgarMaxym97/claude-code-desk-clock/releases/latest).
   Keep the file name: the stock update page only accepts names that start with `SDP`.
3. On the clock's web page, open the firmware update (OTA) section, choose the file and start the update.
   After about a minute the clock restarts with the new firmware.

**GeekMagic SmallTV-Ultra** (its web page says `Ultra-V9…`): take `Ultra_claude-clock-vX.Y.Z.bin` instead and upload it on
the clock's firmware update page. The `SDP_…` file fails there with `ERROR[4]: Not Enough Space`. Keep the clock powered
until it restarts by itself. Photos and settings of the stock firmware may be lost.

If the upload is interrupted, the old firmware stays in place. Just try again.

### 2. Connect the clock to Wi-Fi

The clock shows a QR code and a network name, **Claude-Clock**, with a password.

1. Scan the QR code with your phone camera and join the network.
2. The setup page opens. If it doesn't, open `http://192.168.4.1`.
3. Pick your Wi-Fi, type the password and wait for ✓.

### 3. Connect your computer

**macOS / Linux**, in Terminal:

```sh
curl -fsSL https://raw.githubusercontent.com/BolgarMaxym97/claude-code-desk-clock/main/install/install.sh | sh
```

**Windows**, in PowerShell:

```powershell
irm https://raw.githubusercontent.com/BolgarMaxym97/claude-code-desk-clock/main/install/install.ps1 | iex
```

The installer downloads the small `claude-clock` program and finds the clock on your network. The clock then shows a
6-character code: type it in, then pick the clock language (Enter = English). Optional questions follow: an OpenWeather key and city for
the weather, and (on a computer set to the Ukrainian time zone) the air-raid alert region; Enter skips each. Confirm the change to Claude Code settings (a backup is made first), then restart
Claude Code. That's it.

To add another computer, run the same line there. Each computer gets its own code.

## Everyday commands

| Command | What it does |
|---|---|
| `claude-clock status` | Clock address, firmware version, what it shows now |
| `claude-clock update` | Install the newest firmware from GitHub over Wi-Fi |
| `claude-clock config --lang uk` | Clock language: `en` (default) or `uk` |
| `claude-clock config --birthday 11-20` | Show a birthday animation on that day (`off` to remove) |
| `claude-clock config --tz auto` | Send this computer's timezone to the clock (done at setup) |
| `claude-clock config --weather-key <key>` | Weather on the clock: a free key from [openweathermap.org](https://openweathermap.org/api) (`off` to remove). New keys start working after up to 2 hours |
| `claude-clock config --city Kyiv` | Weather location: a city name or `50.45,30.52` |
| `claude-clock config --calendar <address>` | Next meeting on the clock: your calendar's secret address in iCal format (Google Calendar: calendar settings, "Integrate calendar"; Outlook: "Publish a calendar", ICS link). `off` to remove |
| `claude-clock config --calendar-email you@work.com` | Hide meetings you declined |
| `claude-clock config --calendar-titles off` | Show "Meeting" instead of meeting titles |
| `claude-clock config --alerts "м. Київ"` | Air-raid alerts (Ukraine) for a region; `list` shows all regions, `off` switches alerts off |
| `claude-clock config --night 23-7` | Sleep hours of the night screen (`off`: never sleep) |
| `claude-clock config --brightness 80/20` | Brightness by day / at night, % |
| `claude-clock config --face pixel` | Clock face: `classic`, `minimal`, `pixel`, `segment`, `flip`, `terminal` or `binary` |
| `claude-clock config --alerts-token <token>` | Alert levels from [alerts.in.ua](https://alerts.in.ua/api-request): drones or missiles, threat (yellow level), alert in part of the region. Shown while Claude Code runs on this computer (the service needs HTTPS, which the clock can't do); `off` to remove |
| `claude-clock scene list` | All animations; `scene guitar --for 2h` (or `--for always`) keeps one playing, `scene guitar --once` plays it now, `scene off` goes back to random |
| `claude-clock say "Build done" "api · 4 min" --for 5m` | A message on the clock (`say off` removes it) |
| `claude-clock setup` | Pair again (new clock, new IP, new computer) |
| `claude-clock uninstall` | Remove the hooks and restore your own statusline |

## Moving to another Wi-Fi

If the clock cannot reach its network for about 2–3 minutes, it shows the QR code again. Repeat step 2.

## Troubleshooting

- **The installer can't find the clock.** Check that the computer and the clock are on the same network. Some
  "guest" networks block devices from seeing each other. You can type the IP address shown in your router's device
  list (the name is `claude-clock`), or run `claude-clock setup --ip 192.168.1.50`.
- **"Too many wrong codes".** Unplug the clock, plug it back in and run `claude-clock setup` again.
- **The clock stopped reacting after a router restart.** Its IP address probably changed. The program looks the clock
  up again by name. If that doesn't help, run `claude-clock setup`. Giving the clock a fixed IP address in your
  router settings avoids this.
- **`claude-clock.local` doesn't open.** Safari on a Mac or iPhone finds it; Chrome may not while its "Secure DNS"
  setting is on, and some Android phones don't support `.local` names. Use the IP address from `claude-clock status`.
- **The time is wrong.** Run `claude-clock config --tz auto`.
- **The clock is stuck on "Connecting".** Wait about 3 minutes. It will open the Wi-Fi setup by itself.
- **A grey "?" after the date.** The alert source has not answered for over 5 minutes, so the clock can't tell
  whether there is an alert. Follow official sources until it is gone.
- **A grey "safe" after the date.** The clock restarted three times in a row after a crash, so it stopped fetching
  weather and alerts. Unplug it for a few seconds, or run `claude-clock update`. `claude-clock status` shows the
  details on its "Health" line.
- **The network blocks internet time (NTP).** The clock takes the time from your computer with the first Claude Code
  event.

## Privacy and security

- Everything stays on your local network. There is no cloud and no account. The clock gets the time from
  `pool.ntp.org`. `claude-clock update` downloads firmware from GitHub Releases and checks it against its sha256 checksum.
- **What the computer sends to the clock**:
  - the event type (for example "tool started");
  - the tool name;
  - the project folder name;
  - the git branch;
  - **the first 22 characters** of the current command, file name, search, or your prompt;
  - for a finished terminal command, only which of these it did: tests, commit, push, install, docker
    (the command itself is checked on your computer).

  Nothing else from Claude Code is read or stored.
- **Calendar**: the secret address stays in `claude-clock`'s config on your computer and is never sent to the clock.
  While Claude Code runs, `claude-clock` reads the calendar every 5 minutes and sends the clock the next meetings of the
  coming 12 hours: start, end and title (titles can be switched off).
- **Weather and alerts** are fetched by the clock itself, over plain HTTP (the chip has no TLS):
  `api.openweathermap.org` with your key and location, `ubilling.net.ua/aerialalerts` with no data from you.
  The alert data is informational: follow official sources. The OpenWeather key is stored on the clock and in
  `claude-clock`'s config file, and `claude-clock status` never prints it.
- This goes over plain HTTP on your home network and is protected by a per-clock token. The clock generates the token
  itself and gives it only to a computer that types the code shown on its screen. Don't use the clock on networks
  you don't trust.

## Development

See [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md): building the firmware, tests, the clock's HTTP API and how
releases are made.

## License

[MIT](LICENSE). Third-party fonts and libraries are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
