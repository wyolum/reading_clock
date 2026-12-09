"""A time server that lies about the date, for testing the clock in other years.

It answers NTP requests on UDP port 123 with the real time plus a shift read from a
file, so the shift can be changed while it runs. The answer is what a real server
would send on that date: 32 bits of seconds since 1900, wrapped (NTP "eras").

On the clock's serial port, `s <this computer's address>` makes the clock ask this
server; `s 0` or a restart puts it back on the real ones.

Usage:
    python3 2026-12-09_fake_ntp_server.py shift.txt
shift.txt holds one integer: seconds to add to the real time (0 if the file is missing).
"""
import socket
import struct
import sys
import time

NTP_1900_TO_1970 = 2208988800


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: fake_ntp_server.py SHIFT_FILE")
    shift_file = sys.argv[1]
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", 123))
    print("fake NTP server on UDP 123", flush=True)
    while True:
        req, addr = sock.recvfrom(512)
        if len(req) < 48:
            print(f"ERROR: short request ({len(req)} bytes) from {addr[0]}", flush=True)
            continue
        try:
            shift = int(open(shift_file).read().strip())
        except FileNotFoundError:
            shift = 0
        now = time.time() + shift
        sec = int(now)
        raw = (sec + NTP_1900_TO_1970) % 2**32          # what fits in the packet
        frac = int((now - sec) * 2**32)
        version = (req[0] >> 3) & 7
        head = struct.pack("!BBbb", (version << 3) | 4, 1, 6, -20)   # server mode, stratum 1
        body = struct.pack("!II4s", 0, 0, b"FAKE")
        stamp = struct.pack("!II", raw, frac)
        reply = head + body + stamp + req[40:48] + stamp + stamp   # reference, origin (echoed), receive, transmit
        sock.sendto(reply, addr)
        print(f"to {addr[0]}: {time.strftime('%Y-%m-%d %H:%M:%S', time.gmtime(sec))} UTC, "
              f"seconds since 1970 {sec}, NTP seconds sent 0x{raw:08X}, era {(sec + NTP_1900_TO_1970) // 2**32}", flush=True)


if __name__ == "__main__":
    main()
