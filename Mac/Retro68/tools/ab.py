import socket, sys
def send(cmd, timeout=120):
    s = socket.create_connection(('127.0.0.1', 9001), timeout=timeout)
    s.sendall((cmd + '\n\n').encode()); s.shutdown(socket.SHUT_WR)
    data = b''
    while True:
        c = s.recv(65536)
        if not c: break
        data += c
    s.close()
    return data
if __name__ == '__main__':
    print(send(sys.argv[1]).decode('latin-1'))
