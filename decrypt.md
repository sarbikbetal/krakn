# Convert and crack DeskMate pcaps with hashcat

Brucegotchi (Wifi → Brucegotchi, or Scanner → Brucegotchi on one AP) writes
standard libpcap files: one beacon plus the EAPOL messages seen for that
BSSID. This is how you turn those files into a hashcat job.

Only use this on networks you own or have permission to test.

## What the device writes

| | |
|---|---|
| Format | Classic pcap (magic `0xa1b2c3d4`), link type **105** (raw 802.11, no radiotap) |
| Path on SD | `/loot/<SSID>-<BSSID>.pcap` e.g. `MyHomeWifi-AABBCCDDEEFF.pcap` |
| No SD | Download the same `.pcap` from the on-device loot HTTP server (QR / System → WiFi Hotspot) |
| Contents | Beacon (or probe response) + EAPOL M1–M4 as captured |
| Enough to crack | PMKID in M1 **or** an adjacent pair (M1+M2 or M2+M3) |

WPA2-PSK (and WPA-PSK) land in hashcat **mode 22000**. WPA3-SAE is a
different handshake and will not convert usefully this way.

Do **not** use the old modes `-m 2500` (hccapx) or `-m 16800` (PMKID-only).
Both are deprecated; 22000 covers PMKID and EAPOL together.

## Tools

You need [hcxtools](https://github.com/ZerBea/hcxtools) (for `hcxpcapngtool`)
and [hashcat](https://hashcat.net/hashcat/).

```bash
# macOS
brew install hcxtools hashcat

# Debian / Kali / Ubuntu
sudo apt install hcxtools hashcat
```

Copy the `.pcap` off the SD card or download it from the loot server first.

## 1. Convert pcap → 22000

```bash
hcxpcapngtool -o handshake.22000 MyHomeWifi-AABBCCDDEEFF.pcap
```

Several captures at once (output is appended):

```bash
hcxpcapngtool -o handshake.22000 /path/to/loot/*.pcap
```

Optional extras from the same conversion:

```bash
hcxpcapngtool -o handshake.22000 -E essids.txt MyHomeWifi-AABBCCDDEEFF.pcap
```

`-E` writes ESSIDs seen in the capture. Those strings are often worth
feeding hashcat as a tiny extra wordlist.

`hcxpcapngtool` prints a summary. You want at least one of:

- PMKID written to 22000
- EAPOL pairs written to 22000

If you see `no hashes written to hash files`, the pcap has no usable PMKID
or EAPOL pair. Capture again until the OLED shows `HS OK` or `PMKID OK`.

Do not run this as root unless you have to; a permission error on `-o`
looks like a conversion failure.

## 2. Crack with hashcat

Wordlist (`-a 0`):

```bash
hashcat -m 22000 -a 0 handshake.22000 wordlist.txt
```

Common wordlist locations:

```text
# Kali
/usr/share/wordlists/rockyou.txt

# macOS (after brew, or download your own)
# there is no system rockyou; point -a 0 at any UTF-8 wordlist
```

Apply rules on top of a wordlist:

```bash
hashcat -m 22000 -a 0 handshake.22000 wordlist.txt -r /usr/share/hashcat/rules/best64.rule
```

On Homebrew hashcat, rules live under the cellar, e.g.
`$(brew --prefix hashcat)/share/hashcat/rules/best64.rule`.

Mask attack if you already know the pattern (example: 8 digits):

```bash
hashcat -m 22000 -a 3 handshake.22000 ?d?d?d?d?d?d?d?d
```

Show recovered PSKs (also works after a previous run; results stay in the potfile):

```bash
hashcat -m 22000 handshake.22000 --show
```

Resume a stopped session with the same command line; hashcat restores
progress from `hashcat.restore` in the current directory.

## 3. Filter hashes (optional)

If `handshake.22000` has several APs and you only want one ESSID:

```bash
hcxhashtool -i handshake.22000 --essid=MyHomeWifi -o one.22000
hashcat -m 22000 -a 0 one.22000 wordlist.txt
```

## Troubleshooting

| Symptom | What to check |
|---|---|
| `no hashes written` | File is empty or only a beacon. Device must report `HS OK` / `PMKID OK` before you copy loot. |
| Hashcat says `Token length exception` | You pointed `-m 22000` at the raw `.pcap`. Convert with `hcxpcapngtool` first. |
| Converted but hashcat finds 0 hashes | Open the `.22000` file; lines should start with `WPA*01*` (PMKID) or `WPA*02*` (EAPOL). |
| WPA3 target | SAE is not mode 22000. DeskMate's Brucegotchi path is WPA2 EAPOL/PMKID. |
| Very slow on CPU | hashcat wants a GPU (`-d` to pick a device). Apple Silicon uses the Metal backend automatically. |
