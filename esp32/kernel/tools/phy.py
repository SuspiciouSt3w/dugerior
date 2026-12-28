# SPDX-License-Identifier: Apache-2.0
"""Print the 128-byte C array from phy_init_data.c using the IDF default 20 dBm maximum."""
import re, sys
t = re.search(r"phy_init_data\s*=\s*\{\s*\{(.*?)\}\s*\}", open(sys.argv[1]).read(), re.S)[1].replace("CONFIG_ESP_PHY_MAX_TX_POWER", "20")
v = [x for x in re.split(r",\s*\n", t.strip().rstrip(",") + ",\n") if x.strip()]
def say(x):
    m = re.fullmatch(r"LIMIT\((\d+) \* 4, (\d+), (\d+)\)", x.strip())
    return min(max(int(m[1]) * 4, int(m[2])), int(m[3])) if m else int(x, 0)
b = [say(x) for x in v]
b += [0] * (128 - len(b))
assert len(b) == 128 and b[0] == 3
print("\n".join("\t" + ", ".join(f"0x{x:02x}" for x in b[i:i + 8]) + ", \\" for i in range(0, 128, 8)))
