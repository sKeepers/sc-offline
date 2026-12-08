"""Find an installed Python on Windows and run the local service in this folder."""
import os
import http.client
from pathlib import Path
import subprocess
import sys
import webbrowser

root = Path(__file__).resolve().parent
if __name__ == '__main__':
    if '--open' in sys.argv and len(sys.argv) == 2:
        try:
            token = (root/'server-state'/'api-token.txt').read_text(encoding='ascii').strip()
            connection = http.client.HTTPConnection('127.0.0.1', 18870, timeout=2)
            connection.request('GET', '/api/v1/state', headers={'Authorization':'Bearer '+token})
            reply = connection.getresponse()
            matched = reply.status == 200
            reply.read()
            connection.close()
            if matched:
                webbrowser.open('http://127.0.0.1:18870')
                print('Сервер уже запущен. Открыта страница управления.')
                raise SystemExit(0)
        except (OSError, http.client.HTTPException):
            pass
    raise SystemExit(subprocess.call([sys.executable, str(root / 'server.py'), *sys.argv[1:]], cwd=root))
