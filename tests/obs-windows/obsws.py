#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""A small obs-websocket 5 client, standard library only, for the Windows test (run.sh): OBS in the VM is reached
through an SSH tunnel to its 127.0.0.1, so its websocket server is never on any network.

    python3 -I obsws.py PORT PASSWORD COMMAND [ARGS]
      wait                       until OBS answers (up to 120 s); prints its version
      record-status              prints whether it records, and for how long
      text INPUT                 prints a Text source's text
      filter INPUT FILTER        prints a filter's settings (JSON)
      set-filter INPUT FILTER JSON   changes some of a filter's settings
      screenshot SOURCE OUT.png  a screenshot of a source or scene, 1280x720
      stop-record                stops recording; prints the file
      start-record               starts recording
      set-input INPUT JSON       changes some of a source's settings (a Media Source's file starts playing)
"""
import base64
import hashlib
import json
import os
import socket
import struct
import sys
import time


class Socket:
    def __init__(self, port):
        self.s = socket.create_connection(('127.0.0.1', port), timeout=30)
        key = base64.b64encode(os.urandom(16)).decode()
        self.s.sendall((f'GET / HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n'
                        f'Sec-WebSocket-Key: {key}\r\nSec-WebSocket-Version: 13\r\n'
                        'Sec-WebSocket-Protocol: obswebsocket.json\r\n\r\n').encode())
        head = b''
        while b'\r\n\r\n' not in head:
            chunk = self.s.recv(1)
            if not chunk:
                raise ConnectionError('closed during the handshake')
            head += chunk
        if b' 101 ' not in head.split(b'\r\n')[0]:
            raise ConnectionError(head.decode(errors='replace'))

    def _exact(self, n):
        out = b''
        while len(out) < n:
            chunk = self.s.recv(n - len(out))
            if not chunk:
                raise ConnectionError('closed')
            out += chunk
        return out

    def send(self, obj):
        data = json.dumps(obj).encode()
        mask = os.urandom(4)
        n = len(data)
        head = bytes([0x81]) + (bytes([0x80 | n]) if n < 126 else bytes([0x80 | 126]) + struct.pack('>H', n)
                                if n < 65536 else bytes([0x80 | 127]) + struct.pack('>Q', n))
        self.s.sendall(head + mask + bytes(b ^ mask[i % 4] for i, b in enumerate(data)))

    def recv(self):
        message = b''
        while True:
            b1, b2 = self._exact(2)
            n = b2 & 0x7F
            if n == 126:
                n = struct.unpack('>H', self._exact(2))[0]
            elif n == 127:
                n = struct.unpack('>Q', self._exact(8))[0]
            payload = self._exact(n)
            op = b1 & 0x0F
            if op == 9:  # ping
                continue
            message += payload
            if b1 & 0x80:
                return json.loads(message)


def connect(port, password):
    ws = Socket(port)
    hello = ws.recv()['d']
    ident = {'rpcVersion': 1, 'eventSubscriptions': 0}
    if 'authentication' in hello:
        a = hello['authentication']
        secret = base64.b64encode(hashlib.sha256((password + a['salt']).encode()).digest()).decode()
        ident['authentication'] = base64.b64encode(hashlib.sha256((secret + a['challenge']).encode()).digest()).decode()
    ws.send({'op': 1, 'd': ident})
    assert ws.recv()['op'] == 2, 'not identified'
    return ws, hello.get('obsWebSocketVersion')


def request(ws, kind, data=None):
    ws.send({'op': 6, 'd': {'requestType': kind, 'requestId': kind, 'requestData': data or {}}})
    while True:
        m = ws.recv()
        if m['op'] == 7 and m['d']['requestId'] == kind:
            status = m['d']['requestStatus']
            if not status['result']:
                raise RuntimeError(f"{kind}: {status.get('comment', status)}")
            return m['d'].get('responseData', {})


def main():
    port, password, cmd, args = int(sys.argv[1]), sys.argv[2], sys.argv[3], sys.argv[4:]
    if cmd == 'wait':
        end = time.time() + 120
        while True:
            try:
                ws, version = connect(port, password)
                print('obs-websocket', version, 'OBS', request(ws, 'GetVersion')['obsVersion'])
                return
            except (OSError, ConnectionError, AssertionError, ValueError):
                if time.time() > end:
                    raise
                time.sleep(2)
    ws, _ = connect(port, password)
    if cmd == 'record-status':
        r = request(ws, 'GetRecordStatus')
        print('recording' if r['outputActive'] else 'not recording', r.get('outputTimecode'))
    elif cmd == 'text':
        print(request(ws, 'GetInputSettings', {'inputName': args[0]})['inputSettings'].get('text', ''))
    elif cmd == 'filter':
        print(json.dumps(request(ws, 'GetSourceFilter', {'sourceName': args[0], 'filterName': args[1]}), indent=1))
    elif cmd == 'screenshot':
        r = request(ws, 'GetSourceScreenshot', {'sourceName': args[0], 'imageFormat': 'png', 'imageWidth': 1280,
                                                'imageHeight': 720})
        with open(args[1], 'wb') as f:
            f.write(base64.b64decode(r['imageData'].split(',', 1)[1]))
        print('saved', args[1])
    elif cmd == 'set-filter':
        request(ws, 'SetSourceFilterSettings', {'sourceName': args[0], 'filterName': args[1],
                                                'filterSettings': json.loads(args[2])})
        print('set')
    elif cmd == 'start-record':
        request(ws, 'StartRecord')
        print('recording')
    elif cmd == 'set-input':
        request(ws, 'SetInputSettings', {'inputName': args[0], 'inputSettings': json.loads(args[1])})
        print('set')
    elif cmd == 'stop-record':
        print(request(ws, 'StopRecord').get('outputPath', ''))
    else:
        sys.exit(f'unknown command {cmd}')


if __name__ == '__main__':
    main()
