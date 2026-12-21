import binascii
import os
import pty
import socket
import subprocess as sp
import time
import tty

raw = sp.check_output(["build/source", "--once"])
assert len(raw) == 54
for i in range(6):
    frame = raw[i*9:i*9+9]
    assert frame[:2] == b"\xa5\x5a"
    assert int.from_bytes(frame[2:4], "big") == i
    assert binascii.crc_hqx(frame[:7], 65535) == int.from_bytes(frame[7:], "big")
    line = f"FRAME {frame.hex()} drops=0\n".encode()
    assert sp.check_output(["python3", "monitor/bridge.py"], input=line) == frame
out = sp.check_output(["build/decode"], input=b"junk" + raw[:7] + raw)
assert out.splitlines() == [b"0 72.0 C OK", b"1 78.0 C OK", b"2 80.0 C HIGH",
                            b"3 83.0 C HIGH", b"4 78.0 C HIGH", b"5 75.0 C OK"]

master, slave = pty.openpty()
tty.setraw(slave)
p = sp.Popen(["build/server", "0"], stdin=slave, stdout=sp.PIPE)
try:
    port = int(p.stdout.readline())
    def expect(prefix):
        deadline = time.monotonic() + 3
        while True:
            with socket.create_connection(("127.0.0.1", port), timeout=1) as s:
                with s.makefile("rb") as stream:
                    reply = stream.readline()
            if reply.startswith(prefix):
                return
            assert time.monotonic() < deadline, reply
            time.sleep(.02)

    expect(b"NO_DATA")
    os.write(master, raw[:4])
    expect(b"NO_DATA")
    os.write(master, raw[4:27])
    expect(b"LIVE seq=2 temp_dC=800 alarm=1 rejected=0")
    os.write(master, raw[27:35] + bytes([raw[35] ^ 1]))
    expect(b"LIVE seq=2 temp_dC=800 alarm=1 rejected=1")
    expect(b"STALE seq=2")
    os.write(master, raw[36:])
    expect(b"LIVE seq=5 temp_dC=750 alarm=0 rejected=1")
    print("PASS console bridge, virtual serial port, TCP, corrupt frame, stale and recovery")
finally:
    p.terminate()
    p.wait()
    os.close(master)
    os.close(slave)
