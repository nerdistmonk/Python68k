# Guest-side socket smoke test (Python 1.5). Needs tests/host_echo.py running on
# the host (TCP 7777, UDP 7778), reached from the guest at 10.0.2.2.
# Run from the Python console: import sockt_tcp_udp
import socket, select, sys

out = open('Unix:Python152:sock_out2.txt', 'w')

def say(s):
    out.write(s + '\n')
    out.flush()

try:
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    say('tcp socket fd=%d' % s.fileno())
    s.connect(('10.0.2.2', 7777))
    say('tcp connected')
    s.send('hello tcp\n')
    say('tcp sent')
    r, w, x = select.select([s], [], [], 10)
    say('tcp select readable=%d' % len(r))
    data = s.recv(100)
    say('tcp recv: %s' % data)
    s.close()
    say('tcp closed')
except:
    say('TCP FAILED: %s %s' % (sys.exc_type, sys.exc_value))

try:
    u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    say('udp socket fd=%d' % u.fileno())
    u.sendto('ping', ('10.0.2.2', 7778))
    say('udp sent')
    r, w, x = select.select([u], [], [], 10)
    say('udp select readable=%d' % len(r))
    data, addr = u.recvfrom(100)
    say('udp recvfrom: %s from %s' % (data, addr))
    u.close()
    say('udp closed')
except:
    say('UDP FAILED: %s %s' % (sys.exc_type, sys.exc_value))

say('done')
out.close()
