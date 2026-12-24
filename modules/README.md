Drivers that are built as modules, next to the kernel.

| Folder | From | Changed |
|---|---|---|
| `btmtk_usb` | LG's open source package for webOS 6, version 6.0.23090101 | reading says "try again" when there is nothing, waiting can be interrupted |
| `wlan_mt7668` | Google's coral `mt7668-wifi-mod` | USB numbers of LG TVs, LG's power limit files per country, Android's private commands, errors in the kernel log, no crash after a failed start |

`build.sh` builds both. `../patches/malisx2` is the change for the open Mali driver, github.com/bmdhacks/malisx2 at 66e3c85.
