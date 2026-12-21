"""Extract only complete hex frames from Zephyr console lines."""
import re
import sys

for line in sys.stdin:
    found = re.search(r"FRAME ([0-9a-fA-F]{18}) drops=([0-9]+)", line)
    if found:
        sys.stdout.buffer.write(bytes.fromhex(found[1]))
        sys.stdout.buffer.flush()
