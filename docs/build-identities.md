# Build identities

Gran Turismo 2 targets six MODE2/2352 retail discs (`GRANTURISMO2` ISO 9660 volume ID): Arcade Mode
and Simulation / Gran Turismo Mode across North America, Japan, and Europe. Every disc targeted
here is the latest bugfixed retail pressing available for its disc and region, including North
America's Rev 1 Arcade disc (`SCUS-94455`, as no Rev 2 Arcade pressing exists), North America's
Rev 2 Simulation disc (`SCUS-94488`, v1.2), Japan's Rev 1 Gran Turismo disc (`SCPS-10117`, v1.1),
Japan's single retail Arcade pressing (`SCPS-10116`), and Europe's single 5-language PAL pressings
(`SCES-02380` and `SCES-12380`, which incorporate all NTSC Rev 1 and Rev 2 fixes).

Because each disc carries one main PS-X executable (`BOOT` + `RESIDENT`) plus a compressed
`GT2.OVL` archive containing all six runtime overlays (`OVL0_RACE` through `OVL5_MOVIE`), the six
discs span 48 logical programs and 47 distinct binaries, as Europe's Arcade and Gran Turismo discs
ship a byte-identical `OVL3_CARPREP.bin`.

All digests below are SHA-256. No retail disc images, executables, overlays, or vendor SDK archives
are committed to this repository.

## Retail discs (MODE2/2352)

| Build | Retail release (Redump title) | Serial | Revision | Region / video | `.bin` size | `.bin` SHA-256 | `.cue` SHA-256 | ISO EXE timestamp | `GT2.OVL` build timestamp (UTC) |
| --- | --- | --- | --- | --- | ---: | --- | --- | --- | --- |
| `japan/arcade` | Gran Turismo 2 (Japan, Asia) (Disc 1) (Arcade) | `SCPS-10116` | Initial pressing | NTSC-J (60 Hz) | 725,234,496 B | `d8f37c26d3e70ab0b51472c274372fd3627bf24f1af48a9b9e6f19a0ec11fa4c` | `adccc850a20c8885285e3e359944cbe6d16f84642b5deddc4bc0aef603d07674` | `1999-11-29T03:59:29+09:00` | `1999-11-28T18:59:29Z` |
| `usa/arcade` | Gran Turismo 2 (USA) (Arcade Mode) (Rev 1) | `SCUS-94455` | Rev 1 (v1.1; latest Arcade) | NTSC-U/C (60 Hz) | 729,606,864 B | `a24523e990340fdf5a7ad29d38d0fc0fe845e0a79d203b8b708e032b24a33909` | `0eb5a41868b1e27980a23e3ae1be4e39e225a87d9334d3f2a7e9ca7c1291a26b` | `1999-10-12T22:37:18+09:00` | `1999-12-11T15:20:44Z` |
| `japan/sim` | Gran Turismo 2 (Japan) (Disc 2) (Gran Turismo) (Rev 1) | `SCPS-10117` | Rev 1 (v1.1; latest JP GT) | NTSC-J (60 Hz) | 698,057,136 B | `738521f2c12443a0e5b7479903e842f78c842176e91a43047afe252e0615d716` | `5ce32d94c6a6b94df5f7bcc16ca40226ef9720d3d2eb2178cb5e047b4f774d0d` | `1999-12-22T18:33:51+09:00` | `1999-12-22T09:33:51Z` |
| `europe/arcade` | Gran Turismo 2 (Europe) (En,Fr,De,Es,It) (Disc 1) (Arcade Mode) | `SCES-02380` | Single PAL pressing | PAL (50 Hz, 5-lang) | 667,965,648 B | `7068e16b538d54e7db79dc470d2b26d6bab0f16d701610268cc206c9e00053b0` | `e9e4132aa5218feab8ca7c001c4813c5ba4d12c71f8eeddd1d9a8ea13fb1e2d7` | `1999-12-19T18:19:52+09:00` | `1999-12-28T08:26:34Z` |
| `europe/sim` | Gran Turismo 2 (Europe) (En,Fr,De,Es,It) (Disc 2) (Gran Turismo Mode) | `SCES-12380` | Single PAL pressing | PAL (50 Hz, 5-lang) | 710,226,384 B | `a8af76c1eccabfadfc1efc43b83dd85d43553866ec9862f6225ca5f880bc1d21` | `38bbbc111b8ab688ccb531bc6e130b5e842834559d05c711a776643b047577a2` | `1999-12-19T18:20:12+09:00` | `1999-12-28T08:26:47Z` |
| `usa/sim` | Gran Turismo 2 (USA) (Simulation Mode) (Rev 2) | `SCUS-94488` | Rev 2 (v1.2; latest US Sim) | NTSC-U/C (60 Hz) | 691,850,208 B | `d0ab6e70539601057590a36299543c0adad219254d712f7d4273219094ed5031` | `7be0a8eca327558e522f5de70adcab5611177ec94cbcf1ef39e216676011383d` | `1999-10-12T22:43:26+09:00` | `1999-12-29T06:32:30Z` |

Rows above are ordered chronologically by the Unix build timestamps embedded in `GT2.OVL`'s gzip
headers (`1999-11-28` through `1999-12-29`). ISO 9660 mastering timestamps reflect disc-authoring
timestamps in JST (`+09:00`). Because Polyphony Digital pressed the Arcade discs before issuing the
late-December GT/Simulation patches, the Arcade discs preserve earlier `OVL4_GTMENU` code inside
`GT2.OVL` while the Simulation/GT and PAL discs carry the final bugfixed code.

## Main PS-X executables (`RESIDENT` + `BOOT`) and `GT2.OVL` containers

Every PS-X executable loads at `t_addr = 0x80010000` with `gp0 = 0x00000000` and initial
`$sp = 0x801fff00` (`SYSTEM.CNF`: `TCB = 4`, `EVENT = 10`). File sizes include the `0x800`-byte
PS-X EXE header. On all six discs, `pc0 - 0x80010000 == align16(sizeof(OVL0_RACE))`:
`0x80010000..pc0` holds the initial `BOOT` overlay (subsequently overwritten by `GT2.OVL` overlays
at runtime), while `pc0..end` holds the permanent `RESIDENT` core.

| Build | Main EXE | EXE size | Main EXE SHA-256 | `BOOT` / overlay slot | `RESIDENT` (`pc0..end`) | `GT2.OVL` size | `GT2.OVL` SHA-256 |
| --- | --- | ---: | --- | --- | --- | ---: | --- |
| `usa/sim` | `SCUS_944.88` | 628,736 B | `4dd40d01a3e83967e2d4301106890eb314d72027802bee077bbbc246f152e331` | `0x80010000..0x8005d600` (`0x4d600` B) | `0x8005d600..0x800a9000` (`0x4ba00` B) | 289,752 B | `f8c6b8d94b5a5744e97b626cef1db247d49a1fc195a7615031f8468b6a86b074` |
| `usa/arcade` | `SCUS_944.55` | 628,736 B | `43ebc26665d088ad87af1aea67c7f359a6c0a9ed9809d1f143e268b350ad69cc` | `0x80010000..0x8005d5c0` (`0x4d5c0` B) | `0x8005d5c0..0x800a9000` (`0x4ba40` B) | 290,184 B | `ccb43b625f7971892a1b41126832dd0dfbd6d9e2f5d74a965a2a94fad4e8c90f` |
| `japan/sim` | `SCPS_101.17` | 628,736 B | `c4657d2b983b5b6a968f4e8ed33d71699bdb9d37c97594f6ef4f53f6153e6fbb` | `0x80010000..0x8005d4d0` (`0x4d4d0` B) | `0x8005d4d0..0x800a9000` (`0x4bb30` B) | 288,964 B | `1c1d4ede94c5c983b1b180bfe33c7954e4a394a2b6ca6d175bb03e47e7655432` |
| `japan/arcade` | `SCPS_101.16` | 630,784 B | `f28da23040dd77b1f53f2190b2fa9f23654628668f51eca54f53a011b5313ac4` | `0x80010000..0x8005d210` (`0x4d210` B) | `0x8005d210..0x800a9800` (`0x4c5f0` B) | 285,480 B | `90052157f9a854da205031ee207d3d58b92258e140c1cb6bc2d839e173c68e93` |
| `europe/sim` | `SCES_123.80` | 628,736 B | `d7ec68071a1dcb1a5607a4788ae593a3d78881f4822adda39079a231a50eac7b` | `0x80010000..0x8005d640` (`0x4d640` B) | `0x8005d640..0x800a9000` (`0x4b9c0` B) | 289,848 B | `df03f4a7686b9c02c18fadb574a181f9e37cd041563ea8f805189957b842f4d4` |
| `europe/arcade` | `SCES_023.80` | 628,736 B | `4dcb921dfcc485e2e0fcb2e7393411fb102887f8b752a83e6948bc094f66d978` | `0x80010000..0x8005d640` (`0x4d640` B) | `0x8005d640..0x800a9000` (`0x4b9c0` B) | 289,872 B | `c62bf30f65e872af51427e7dff8de0d03364b36974dbef106c9c205edbcd4467` |

Embedded Sony SDK RCS stamps present in all six main executables:
- `$Id: bios.c,v 1.86 1997/03/28 07:42:42 makoto Exp yos $`
- `$Id: intr.c,v 1.75 1997/02/07 09:00:36 makoto Exp $`

## Initial `BOOT` overlay images (`0x80010000`)

The initial `BOOT` program occupies the prefix of each main PS-X executable (`0x80010000` up to the
zero-padded boundary before `pc0`) and is relinked independently as its own executable image:

| Build | Program | Raw size (hex / dec) | Routines | SHA-256 |
| --- | --- | --- | ---: | --- |
| `usa/sim` | `BOOT` | `0x23de4` (146,916 B) | 47 | `675e86dc1faa7dadaf04e0297bd0d6996e787556ed443d3c97272f27499a9a08` |
| `usa/arcade` | `BOOT_US_ARCADE` | `0x23ddc` (146,908 B) | 47 | `5692c19b43bf1faf5f816c7c2e487a42cfd47a19421df8e7fbb2854ad9978306` |
| `japan/sim` | `BOOT_JP_SIM` | `0x25134` (151,860 B) | 47 | `b8272c97f4d5a40ebf143fdb24c2b7db427a5c3a86bf5205a570d844adb6fafe` |
| `japan/arcade` | `BOOT_JP_ARCADE` | `0x25110` (151,824 B) | 47 | `86b1c1bc7bfd643cc6874d90199737366d41a3cf5ea5df7f08d9d6919beb3b91` |
| `europe/sim` | `BOOT_EU_SIM` | `0x22238` (139,832 B) | 47 | `6e70de984e284c23b93e719377263a7fda87bb4484b505325dd26ced0b06a80a` |
| `europe/arcade` | `BOOT_EU_ARCADE` | `0x22230` (139,824 B) | 47 | `d159b99bdd10915d15f2393596aea9f328a7151c6b2e0deea1b1c10a6aaf07a2` |

## `GT2.OVL` container round-trip and unpacked overlay tables

Each disc's `GT2.OVL` begins with a 48-byte (`0x30`-byte) little-endian directory of six
`(u32 offset, u32 compressed_size)` pairs, followed immediately at `0x30` by six `gzip -9` streams
(`FLG = 0x00`, `XFL = 2`, `OS = 3` Unix), each zero-padded to a 4-byte boundary. Re-compressing all
36 unpacked overlays with 1993 Unix **GNU `gzip 1.2.4`** (`-9 -n`, restoring the recorded 4-byte
`mtime` and `OS = 3`) reproduces **all 36 of 36 overlays and all 6 of 6 retail `GT2.OVL` containers
bit-for-bit identical**. Modern GNU `gzip -9 -n` reproduces 35 of 36 overlays (5 of 6 `GT2.OVL`
containers) and differs by 1 byte on `japan/arcade` `OVL0_RACE.bin` (`144,269 B` retail vs
`144,268 B` modern `gzip`, inflating to identical bytes): in GNU `gzip 1.2.4` `deflate.c`,
`fill_window` slides `window[]` without clearing stale bytes from 32,768 bytes earlier
(`raw[283144] = 0x10`) past EOF and `longest_match` does not clamp `nice_match` to
`lookahead = 26`, causing token `#6906` (the final match before EOB) to pick `dist = 196` over
`dist = 36` (`+3` bits -> `+1` byte -> 4-byte `align4` shift). That exact EOF-window signature
confirms Polyphony Digital compressed `GT2.OVL` on Unix using GNU `gzip 1.2.4` (`OS = 3`).

### `usa/sim`: `SCUS_944.88` (USA Simulation Mode, Rev 2)

| Idx | Overlay | `GT2.OVL` offset | Compressed | Raw size (hex / dec) | Gzip mtime (UTC) | Raw SHA-256 | GNU `gzip -9` exact |
| ---: | --- | --- | ---: | --- | --- | --- | --- |
| 0 | `OVL0_RACE.bin` | `0x00030` | 144,709 B | `0x4d5f8` (316,920 B) | `1999-12-29T06:32:30Z` | `f1b05700bdc13ee2af125ad9bd9cea834f59d098661b45a7cb80de2213b0fd5c` | Yes |
| 1 | `OVL1_TITLE.bin` | `0x23578` | 44,333 B | `0x3c8c4` (248,004 B) | `1999-12-29T06:32:30Z` | `45e8c55933f42abb9c4371e0268b1b6488f310e543a34e095f16c77182e7537c` | Yes |
| 2 | `OVL2_ARCADE.bin` | `0x2e2a8` | 53,389 B | `0x43544` (275,780 B) | `1999-12-29T06:32:30Z` | `12293f9deb0c0a3a3c0124d181ff5ac452722788cbc3f49f6cc908b1eb41cd81` | Yes |
| 3 | `OVL3_CARPREP.bin` | `0x3b338` | 5,195 B | `0x02cec` (11,500 B) | `1999-12-29T06:32:31Z` | `ae698801fa94b4143df6cc0dc8aa8e6ae15581314aa29c0ca9e6988e1c118eb0` | Yes |
| 4 | `OVL4_GTMENU.bin` | `0x3c784` | 38,461 B | `0x42a74` (273,012 B) | `1999-12-29T06:32:31Z` | `c635f0c5a284ca5eb1a31d96aa0cf9d349fb2fb36e1ea2866fe9dbe35071af51` | Yes |
| 5 | `OVL5_MOVIE.bin` | `0x45dc4` | 3,602 B | `0x020e0` (8,416 B) | `1999-12-29T06:32:31Z` | `872ae0a8b27f7bee1a5ec5474c2ab9bfd1be08cfc69ecd4d944d2db5dd2e7743` | Yes |

### `usa/arcade`: `SCUS_944.55` (USA Arcade Mode, Rev 1)

| Idx | Overlay | `GT2.OVL` offset | Compressed | Raw size (hex / dec) | Gzip mtime (UTC) | Raw SHA-256 | GNU `gzip -9` exact |
| ---: | --- | --- | ---: | --- | --- | --- | --- |
| 0 | `OVL0_RACE.bin` | `0x00030` | 144,674 B | `0x4d5b4` (316,852 B) | `1999-12-11T15:20:44Z` | `40d362aebfd22e7799c71cb7bf985b2c8e77e62584b02e7b65a4d8f7e2cd0352` | Yes |
| 1 | `OVL1_TITLE.bin` | `0x23554` | 44,471 B | `0x3c8f8` (248,056 B) | `1999-12-11T15:20:44Z` | `d3e42d3cf491085fee743b0e41ff0b32e77a93437f146da91cf98bbe57736df2` | Yes |
| 2 | `OVL2_ARCADE.bin` | `0x2e30c` | 53,589 B | `0x435cc` (275,916 B) | `1999-12-11T15:20:44Z` | `3caea68c541f010c54e5374b63017eb4695eb72e9dc861a34f346129fb24d5f1` | Yes |
| 3 | `OVL3_CARPREP.bin` | `0x3b464` | 5,193 B | `0x02cec` (11,500 B) | `1999-12-11T15:20:45Z` | `31ad32c84c53d326aa383d4c1dd39b24abff6591ba472c8bc662d972cb23a68e` | Yes |
| 4 | `OVL4_GTMENU.bin` | `0x3c8b0` | 38,594 B | `0x42b24` (273,188 B) | `1999-12-11T15:20:45Z` | `8d9ab0a9ffcf484090362ee9cb27d1d04193298e6c730cd2d5273588d0e6715c` | Yes |
| 5 | `OVL5_MOVIE.bin` | `0x45f74` | 3,604 B | `0x020e0` (8,416 B) | `1999-12-11T15:20:45Z` | `bb37fa7dde6ff3a420e6fe6bf7c7730d3149f00b0fd2c1fa0e8499ae5e28749e` | Yes |

### `japan/sim`: `SCPS_101.17` (Japan Disc 2 Gran Turismo, Rev 1)

| Idx | Overlay | `GT2.OVL` offset | Compressed | Raw size (hex / dec) | Gzip mtime (UTC) | Raw SHA-256 | GNU `gzip -9` exact |
| ---: | --- | --- | ---: | --- | --- | --- | --- |
| 0 | `OVL0_RACE.bin` | `0x00030` | 144,520 B | `0x4d4c8` (316,616 B) | `1999-12-22T09:33:51Z` | `79bce831ff73a0cce4c8a7b689423ada50a304e75ed7c94235466c37833c87fd` | Yes |
| 1 | `OVL1_TITLE.bin` | `0x234b8` | 44,359 B | `0x3c8e4` (248,036 B) | `1999-12-22T09:33:51Z` | `bc378f0eaa1ee8aa455329f032d308a84172c66dd19c6796357013e87ac908b9` | Yes |
| 2 | `OVL2_ARCADE.bin` | `0x2e200` | 53,177 B | `0x4333c` (275,260 B) | `1999-12-22T09:33:51Z` | `ab9175aa1b08ddeda49c1f3a29db21fc25995d5b1cdbc13542aead48be85654c` | Yes |
| 3 | `OVL3_CARPREP.bin` | `0x3b1bc` | 5,195 B | `0x02cec` (11,500 B) | `1999-12-22T09:33:51Z` | `e9bbebaa13de0cd11c3ed54fd6adbb4ac6ebb690adb991d4d8ffb5cd27b9dfd7` | Yes |
| 4 | `OVL4_GTMENU.bin` | `0x3c608` | 38,051 B | `0x42580` (271,744 B) | `1999-12-22T09:33:51Z` | `b4324dbc567f1a128de5dd8c88f5437f765ec4c5d7d1b9ef39656c056022f865` | Yes |
| 5 | `OVL5_MOVIE.bin` | `0x45aac` | 3,605 B | `0x020e0` (8,416 B) | `1999-12-22T09:33:51Z` | `f2f2deb359fdcc29ce3579ee4560ed3eda615ae2e17742bc1eff886d63527702` | Yes |

### `japan/arcade`: `SCPS_101.16` (Japan, Asia Disc 1 Arcade, Initial Pressing)

| Idx | Overlay | `GT2.OVL` offset | Compressed | Raw size (hex / dec) | Gzip mtime (UTC) | Raw SHA-256 | GNU `gzip -9` exact |
| ---: | --- | --- | ---: | --- | --- | --- | --- |
| 0 | `OVL0_RACE.bin` | `0x00030` | 144,269 B | `0x4d208` (315,912 B) | `1999-11-28T18:59:29Z` | `d55895e2c444eeb1e20ca9bba1597051e5a520ec8df6e1bb275330b814e3c570` | Yes (`gzip 1.2.4`; -1 B on modern `gzip`) |
| 1 | `OVL1_TITLE.bin` | `0x233c0` | 41,913 B | `0x3baf8` (244,472 B) | `1999-11-28T18:59:29Z` | `0928b2a24d801c764657dfc35efcf15ff34788e0c9a160a0f36065b404797e99` | Yes |
| 2 | `OVL2_ARCADE.bin` | `0x2d77c` | 52,557 B | `0x410b4` (266,420 B) | `1999-11-28T18:59:29Z` | `81dc0ca81b838f147c22a1be46445259590efd6f1f58df189ce212d33608ce00` | Yes |
| 3 | `OVL3_CARPREP.bin` | `0x3a4cc` | 5,196 B | `0x02cec` (11,500 B) | `1999-11-28T18:59:30Z` | `1c2b55a71db770e0a8daa7e679bc86a9db3a6f67ecf3e02931513ae46ece57a4` | Yes |
| 4 | `OVL4_GTMENU.bin` | `0x3b918` | 37,882 B | `0x424d4` (271,572 B) | `1999-11-28T18:59:30Z` | `244720552007d9929cf629389ecad892e038f4e217ee954e7b0c84c13e9df4ac` | Yes |
| 5 | `OVL5_MOVIE.bin` | `0x44d14` | 3,603 B | `0x020e0` (8,416 B) | `1999-11-28T18:59:30Z` | `8b1d01ba51ebcf606bb78692a087502563ace4ef7138548ef77f4e820897c3c7` | Yes |

### `europe/sim`: `SCES_123.80` (Europe Disc 2 Gran Turismo Mode, Single PAL Pressing)

| Idx | Overlay | `GT2.OVL` offset | Compressed | Raw size (hex / dec) | Gzip mtime (UTC) | Raw SHA-256 | GNU `gzip -9` exact |
| ---: | --- | --- | ---: | --- | --- | --- | --- |
| 0 | `OVL0_RACE.bin` | `0x00030` | 144,763 B | `0x4d640` (316,992 B) | `1999-12-28T08:26:47Z` | `81ffa6ad3454297fddb4920f47757b956c480ffd95f6e6b80b175501cde3a98e` | Yes |
| 1 | `OVL1_TITLE.bin` | `0x235ac` | 44,392 B | `0x3c930` (248,112 B) | `1999-12-28T08:26:47Z` | `72115c717cdca8912d3737ca910353c1cbe42ee727b50be160fbb1d67e75eeec` | Yes |
| 2 | `OVL2_ARCADE.bin` | `0x2e314` | 53,411 B | `0x434f0` (275,696 B) | `1999-12-28T08:26:47Z` | `224eab9c032d9c680b02de42e35457eb758cd3cbf50c1eb441d9e97370e31b25` | Yes |
| 3 | `OVL3_CARPREP.bin` | `0x3b3b8` | 5,196 B | `0x02cec` (11,500 B) | `1999-12-28T08:26:47Z` | `e2299b93cb4372539a094c3b04caa28672d156e6f7564bd1cf3ffd465115dbda` | Yes |
| 4 | `OVL4_GTMENU.bin` | `0x3c804` | 38,444 B | `0x429e0` (272,864 B) | `1999-12-28T08:26:47Z` | `eca4f857d9b257e130a0e901701373abd4c6b4dce17327e01806c0efcd6a26c9` | Yes |
| 5 | `OVL5_MOVIE.bin` | `0x45e30` | 3,592 B | `0x020c4` (8,388 B) | `1999-12-28T08:26:48Z` | `207da2d779adeb0d3b5eded78c1df74cf331c322873cbb2446ae9930847668d4` | Yes |

### `europe/arcade`: `SCES_023.80` (Europe Disc 1 Arcade Mode, Single PAL Pressing)

| Idx | Overlay | `GT2.OVL` offset | Compressed | Raw size (hex / dec) | Gzip mtime (UTC) | Raw SHA-256 | GNU `gzip -9` exact |
| ---: | --- | --- | ---: | --- | --- | --- | --- |
| 0 | `OVL0_RACE.bin` | `0x00030` | 144,763 B | `0x4d640` (316,992 B) | `1999-12-28T08:26:34Z` | `a2c0df684233e7096243c57eb7072fe8fc9ca4f537ae1bc4e932f8fa556d98d1` | Yes |
| 1 | `OVL1_TITLE.bin` | `0x235ac` | 44,414 B | `0x3c950` (248,144 B) | `1999-12-28T08:26:34Z` | `258a3d63b04a8182a9b0d82d23ba7817ffd5dc7c107f04e35163fa1623db896d` | Yes |
| 2 | `OVL2_ARCADE.bin` | `0x2e32c` | 53,411 B | `0x434f0` (275,696 B) | `1999-12-28T08:26:35Z` | `218d8253d0db6f02c824a642ecf912f815e2aeae7661320b6690fce17d99bac1` | Yes |
| 3 | `OVL3_CARPREP.bin` | `0x3b3d0` | 5,196 B | `0x02cec` (11,500 B) | `1999-12-28T08:26:35Z` | `e2299b93cb4372539a094c3b04caa28672d156e6f7564bd1cf3ffd465115dbda` | Yes |
| 4 | `OVL4_GTMENU.bin` | `0x3c81c` | 38,444 B | `0x429e0` (272,864 B) | `1999-12-28T08:26:35Z` | `cf90979a988b60a9ae826aed42637f21529d18ed7e056dd4dbb108e4b2f725cb` | Yes |
| 5 | `OVL5_MOVIE.bin` | `0x45e48` | 3,590 B | `0x020c4` (8,388 B) | `1999-12-28T08:26:35Z` | `3e0bc54ecca997d8e0e5034e61960a2885a64592742d05f394fb5d419f9bb142` | Yes |

## Pinned reconstruction compiler, assembler, linker, and Sony Runtime Library digests

The SN Systems Win32 PsyQ 4.4 and 4.6 binaries below are the pinned reconstruction compilers whose
upstream GCC 2.8.1 and 2.95.2 backends produce byte-identical objects to the retail images (their
use here reflects backend codegen equivalence, not a claim that Polyphony Digital compiled GT2 on
Win32 PsyQ; the retail discs carry Unix GNU `gzip 1.2.4` `OS = 3` overlay streams, GNU `as`/`ld`
2.9.1 ECOFF + `eco2exe` links rather than `PSYLINK`, and Sony PlayStation Programmer Tool Runtime
Library 4.6/4.7 archives built with Sony's Unix MIPS toolchain). Build strings match the version
text embedded in each pinned executable. GNU `as` 2.9.1 (`mipsel-unknown-elf`) and 4-byte-aligned
GNU `ld` 2.9.1 (`mipsel-unknown-ecoff`) are open-source and build directly from upstream GNU
`binutils-2.9.1` source; the `as.exe` and `ld.exe` SHA-256 digests below record the local Windows
builds pinned in this workspace rather than proprietary period binaries.

| Tool / Archive | Version / Role | SHA-256 |
| --- | --- | --- |
| `CPPPSX.EXE` | PsyQ 4.4 Win32 preprocessor (`2.8.1 SN32 BUILD 4.0.0010`) | `ba19129fc31a1ea8f2c4dba9301b87dc76ee27650ed246dcf5037205e700643f` |
| `CC1PSX.EXE` (4.4) | PsyQ 4.4 Win32 GNU C (`2.8.1 SN32 BUILD 4.0.0010`, game C reconstruction) | `26eb8259fa3e077d1980eb1e0c942006752135953dd03173200bf99ef6f5b6c9` |
| `CC1PLPSX.EXE` (4.4) | PsyQ 4.4 Win32 GNU C++ (`2.8.1 SN32 BUILD 4.0.0010`, game C++ reconstruction) | `70319c94de27924f5720af361afd2aa7e6de051a7718e0c1a7f07b57fa92109c` |
| `CC1PSX.EXE` (4.6) | PsyQ 4.6 Win32 GNU C (`2.95.2 19991024 BUILD 4.0.0030`, `RESIDENT/CRUNTIME.LIB` reconstruction) | `0755e509f148b6018e97e89e798493af37c290a44fc97ecd1ec661182ed56e65` |
| `as.exe` | Source-built GNU `as` 2.9.1 (`mipsel-unknown-elf`, 4-byte section align; from upstream `binutils-2.9.1`) | `10f3f2f28628b633255806622c34726e889070f97f47563c4645b69df3f36802` |
| `ld.exe` | Source-built GNU `ld` 2.9.1 (`mipsel-unknown-ecoff`, 4-byte section align; from upstream `binutils-2.9.1`) | `dde2f1c1c93dae8282eb875c12e8c634e737c0d3f61210656b696969115ab9aa` |
| `LIBAPI.LIB` (4.6) | Sony Runtime Library 4.6 BIOS/event/syscall wrappers | `00fdde1cae2b1ba8affe3f339ea420789fb1726e426d0f1a105b1b0b4d011076` |
| `LIBC.LIB` (4.6) | Sony Runtime Library 4.6 BIOS C library stubs | `9bad4da5c55fdd0a40d734215cdca4962dc0ff383c6d8199fea112448868f46d` |
| `LIBC2.LIB` (4.6) | Sony Runtime Library 4.6 extended C library | `487d28bec55982ba213d649b50e6da9a20288baadc25709b5ec9cfbefc2e2ab6` |
| `LIBCARD.LIB` (4.6) | Sony Runtime Library 4.6 memory card library | `3310af569180c4cd925f10bc2df3d21455d8fc8b2636be56579a6a0c579ec8ba` |
| `LIBCD.LIB` (4.6) | Sony Runtime Library 4.6 CD-ROM driver | `5e21bed04685b5803e694bae1f207de42f139f62f305c42275294658cc9726bf` |
| `LIBETC.LIB` (4.6) | Sony Runtime Library 4.6 interrupt & callback core | `e92e0051169d92be08abc409adcee6ec47f8c8ab234cf3cf9240c8785ca9244d` |
| `LIBGPU.LIB` (4.6) | Sony Runtime Library 4.6 GPU primitives (unreferenced in link) | `a1ac2f563119dabe1466ed64f6d95c933264f47c986abf13b87a44dc572c8625` |
| `LIBGTE.LIB` (4.6) | Sony Runtime Library 4.6 GTE initialization | `9f5b43f234c3037acf38180c8e8c85e778e442f3a216b87b07a8f99fbcffcdf3` |
| `LIBPAD.LIB` (4.7) | Sony Runtime Library 4.7 controller & DualShock driver | `211b6285a453b60c92a4dae4c6b35d05bc051fdec7c09c67952ddec081050547` |
| `LIBPRESS.LIB` (4.6) | Sony Runtime Library 4.6 MDEC decoder | `6ed87fda121f6dfa1a48de964599413cca3480cdb7b28cda438caef35055c159` |
| `LIBSND.LIB` (4.6) | Sony Runtime Library 4.6 sound library (unreferenced in link) | `d19d56b7254c9f6407ee4a0d3ad27d809410cf5139720e46b395a42fd986f01f` |
| `LIBSPU.LIB` (4.6) | Sony Runtime Library 4.6 SPU library (unreferenced in link) | `d471f46615137a1f47bcee6c6f2262f8f6954180283f1f2a6488d82e430584b4` |

## Runtime verification target scenarios

All nine deterministic lockstep runtime traces bind to their corresponding disc `.cue` and main
executable digests above (details in [runtime-verification.md](runtime-verification.md)):

| Scenario | Build & main EXE | Scope / role | Frames |
| --- | --- | --- | ---: |
| `boot_us_sim` | `usa/sim` (`SCUS_944.88`) | Boot-to-title NTSC 60 Hz (`BOOT` -> `OVL1_TITLE`) | 720 |
| `boot_us_arcade` | `usa/arcade` (`SCUS_944.55`) | Boot-to-title NTSC 60 Hz (`BOOT` -> `OVL5_MOVIE` -> `OVL1_TITLE`) | 720 |
| `boot_jp_sim` | `japan/sim` (`SCPS_101.17`) | Boot-to-title NTSC-J 60 Hz (`BOOT` -> `OVL1_TITLE`) | 720 |
| `boot_jp_arcade` | `japan/arcade` (`SCPS_101.16`) | Boot-to-title NTSC-J 60 Hz (`BOOT` -> `OVL5_MOVIE` -> `OVL1_TITLE`) | 720 |
| `boot_eu_sim` | `europe/sim` (`SCES_123.80`) | Boot-to-title PAL 50 Hz (`BOOT` -> `OVL1_TITLE`) | 720 |
| `boot_eu_arcade` | `europe/arcade` (`SCES_023.80`) | Boot-to-title PAL 50 Hz (`BOOT` -> `OVL5_MOVIE` -> `OVL1_TITLE`) | 720 |
| `gtmenu_us_sim` | `usa/sim` (`SCUS_944.88`) | GT Mode entry (`BOOT` -> `OVL1_TITLE` -> `OVL4_GTMENU`) | 1,600 |
| `race_us_arcade` | `usa/arcade` (`SCUS_944.55`) | Full Arcade-to-3D race chain (`BOOT` -> `OVL5` -> `OVL1` -> `OVL2` -> `OVL3` -> `OVL0`) | 2,400 |
| `gt2_arcade_race_3d` | `usa/arcade` (`SCUS_944.55`) | Reactive 3D Arcade driving proof (overlay load, launch, steering, braking, active racing) | 3,750 |
