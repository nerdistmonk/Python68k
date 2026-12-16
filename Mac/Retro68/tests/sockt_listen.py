# Guest-side listen/accept test (Python 1.5). Connects to the guest's own
# address, so it needs no host involvement.
# Run from the Python console: import sockt_listen
import socket, select, sys

out = open('Unix:Python152:sock_out3.txt', 'w')

def say(s):
    out.write(s + '\n')
    out.flush()

try:
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.bind(('', 9090))
    srv.listen(5)
    say('listening on %s' % str(srv.getsockname()))
    r, w, x = select.select([srv], [], [], 1)
    say('select before connect readable=%d' % len(r))
    cli = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    cli.connect(('10.0.2.15', 9090))
    say('client connected from %s' % str(cli.getsockname()))
    r, w, x = select.select([srv], [], [], 10)
    say('select after connect readable=%d' % len(r))
    conn, addr = srv.accept()
    say('accepted from %s' % str(addr))
    cli.send('server test\n')
    data = conn.recv(100)
    say('server got: %s' % data)
    conn.send('reply\n')
    say('client got: %s' % cli.recv(100))
    conn.close()
    cli.close()
    srv.close()
    say('done')
except:
    say('FAILED: %s %s' % (sys.exc_type, sys.exc_value))
out.close()
