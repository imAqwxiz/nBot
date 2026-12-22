# .nbm version 1 (little-endian)
| Field | Bytes |
|---|---|
| magic `NBM\x1A` | 4 |
| format version | 2 |
| TPS | 4 |
| game version (22091) | 4 |
| level ID | 4 |
| event count | 4 |
| events: frame (4), button (1), player (1), down (1) | 7 each |
| CRC-32 of everything before it | 4 |
