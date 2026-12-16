import base64,re,sys
from ab import send
r=send('SCREENSHOT').decode('latin-1')
open('/root/work/vm/cur.png','wb').write(base64.b64decode(re.search(r'STDOUT:\d+(.*)STDERR',r,re.S).group(1)))
print('snap ok')
