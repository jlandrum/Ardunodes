#!/usr/bin/env python3
"""USB commands and Wi-Fi setup using only Python's standard library (macOS/Linux)."""
import argparse
import getpass
import glob
import fcntl
import struct
import os
import select
import termios
import time
import tty


def exchange(port, command, timeout=8):
    fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        tty.setraw(fd)
        attrs = termios.tcgetattr(fd)
        attrs[4] = attrs[5] = termios.B115200
        attrs[2] |= termios.CLOCAL | termios.CREAD
        termios.tcsetattr(fd, termios.TCSANOW, attrs)
        fcntl.ioctl(fd, termios.TIOCMBIS, struct.pack('I', termios.TIOCM_DTR | termios.TIOCM_RTS))
        time.sleep(1.5)
        termios.tcflush(fd, termios.TCIFLUSH)
        os.write(fd, command.encode('utf-8') + b'\n')
        chunks = []
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            ready, _, _ = select.select([fd], [], [], min(0.1, max(0, deadline-time.monotonic())))
            if ready:
                chunks.append(os.read(fd, 4096))
        response = b''.join(chunks).decode('utf-8', errors='replace')
        if not response:
            raise TimeoutError('No reply from the board. Check the port, close other serial monitors, and retry.')
        return response
    finally:
        os.close(fd)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=['status', 'demo', 'load', 'stop', 'calibrate', 'cancel', 'wifi', 'wifi-clear', 'setup', 'matrix-code', 'matrix-text', 'editor'])
    parser.add_argument('arg', nargs='?', help='Editor URL for the editor command')
    parser.add_argument('--port')
    args = parser.parse_args()
    ports = sorted(glob.glob('/dev/cu.usbmodem*') + glob.glob('/dev/ttyACM*'))
    if not args.port and len(ports) != 1:
        parser.error('Specify --port; expected exactly one USB board.')
    command = args.command
    if command == 'editor':
        if not args.arg:
            parser.error('Pass the editor pack URL, for example http://192.168.1.10:8765')
        if any(c in args.arg for c in '\t\r\n '):
            parser.error('Editor URL cannot contain spaces or tabs.')
        command = 'editor ' + args.arg
    if command == 'wifi':
        ssid = input('Wi-Fi name (SSID): ')
        password = getpass.getpass('Wi-Fi password (empty for an open network): ')
        if any(c in ssid + password for c in '\t\r\n'):
            parser.error('SSID and password cannot contain tabs or newlines.')
        if not 1 <= len(ssid.encode()) <= 32 or (password and not 8 <= len(password.encode()) <= 63):
            parser.error('SSID must be 1-32 bytes; password must be 8-63 bytes or empty.')
        command = 'wifi ' + ssid + '\t' + password
    try:
        response = exchange(args.port or ports[0], command)
    except (OSError, TimeoutError) as exc:
        parser.exit(1, str(exc) + '\n')
    print(response, end='')
    if args.command == 'wifi':
        if 'Wi-Fi settings saved.' not in response:
            parser.exit(1, 'The board did not confirm saving Wi-Fi settings.\n')
        print('Run status after a few seconds to check the IP.')
    if args.command == 'editor':
        if 'Editor URL saved.' not in response:
            parser.exit(1, 'The board did not confirm saving the editor URL.\n')


if __name__ == '__main__':
    main()
