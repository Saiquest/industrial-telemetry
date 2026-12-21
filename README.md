# Industrial monitoring and telemetry

A simulated bearing temperature travels through a binary serial protocol to a Linux TCP server. A separate Zephyr application runs the same sampling and framing code in two threads. This is a learning prototype using synthetic data.

## Run on Linux

Requires GCC, binutils, GNU Make and Python 3. No board or Python packages required.

    make demo
    make test
    make sanitize

The six-sample demo passes through 78°C twice. The first time the alarm is clear. After reaching 80°C the alarm stays high at 78°C and clears at 75°C. Temperatures use integer tenths of a degree.

In terminal A run the source and server.

    ./build/source | ./build/server 9090

In terminal B request one snapshot.

    python3 -c 'import socket; s=socket.create_connection(("127.0.0.1",9090)); print(s.makefile().readline().strip())'

Example output

    LIVE seq=2 temp_dC=800 alarm=1 rejected=0

The server polls stdin and a loopback listener. Each connection receives one line. Before any valid frame it reports NO_DATA. To reproduce a dropout, restart the pipeline with ./build/source --once in place of ./build/source. After 1.5 seconds without a valid frame the snapshot becomes STALE. The timestamp measures arrival time, so delayed samples can appear fresh.

## Wire format

| Offset | Bytes | Field |
|---|---|---|
| 0 | 2 | A5 5A sync |
| 2 | 2 | Sequence modulo 65536 |
| 4 | 2 | Temperature in tenths of °C |
| 6 | 1 | Alarm flag, 0 or 1 |
| 7 | 2 | CRC-16/CCITT-FALSE over bytes 0–6 |

Multibyte fields use big-endian order. The decoder slides one byte after an invalid frame to retain overlapping sync words. The rejection counter counts failed candidates with intact sync. CRC detects transmission errors and provides no authentication.

## Verification

- tests/unit.c flips each of the 72 bits of a sample frame independently and checks recovery on the following frame.
- tests/integration.py exercises a raw pseudo-terminal, a fragmented stream, a dropped suffix, a corrupt checksum, TCP timeouts and recovery. It also checks the console bridge using synthetic lines.
- make sanitize runs the C unit suite with AddressSanitizer and UndefinedBehaviorSanitizer.
- GitHub Actions and Jenkins run the host targets. Jenkins needs a Linux agent labelled linux. Remote pipeline execution is pending.

## Zephyr target • pending verification

With a configured Zephyr workspace, active west environment and native_sim dependencies, start from the repository root. Replace the workspace path below.

    APP="$PWD"
    cd /path/to/zephyrproject
    west build -p always -b native_sim/native/64 -d "$APP/zbuild" "$APP/monitor"
    cd "$APP"
    ./zbuild/zephyr/zephyr.exe 2>&1 | python3 monitor/bridge.py | ./build/server 9090

The priority 2 producer samples every roughly 500 ms. A priority 5 consumer drains a four-entry message queue and prints hex frames. A full queue increments the drop counter. The console bridge extracts binary frames. Physical UART and board timing remain untested.

## Next experiments

1. Add a sequence-gap counter. Test 65535 followed by 0 as a normal rollover.
2. Delay the consumer by 1200 ms per frame and record drops and queue latency.
3. Capture real UART traffic and compare it byte for byte with the host encoder.

The optional ./build/source --device mode reads /dev/plant_temp from the companion embedded-c-driver project. The default demo has no dependency on that module.
