import socket, threading, sys
def tcp():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(('0.0.0.0', 7777)); s.listen(5)
    while 1:
        c, a = s.accept()
        data = c.recv(4096)
        c.sendall(b'tcp:' + data)
        c.close()
def udp():
    u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    u.bind(('0.0.0.0', 7778))
    while 1:
        d, a = u.recvfrom(4096)
        u.sendto(b'udp:' + d, a)
threading.Thread(target=tcp, daemon=True).start()
threading.Thread(target=udp, daemon=True).start()
import time
time.sleep(600)
