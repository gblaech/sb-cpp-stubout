"""Exercise real HTTP routes, credentials and invalid configuration."""
import base64
import json
import pathlib
import socket
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request

Executable = str(pathlib.Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory() as Directory:
    SettingsPath = pathlib.Path(Directory) / 'settings.json'
    Settings = dict(AdminUsername='testadmin', AdminPassword='Test-only-password-4829', Host='127.0.0.1', Port=8080)
    # Reserve an ephemeral port for the integration test, then release before starting.
    with socket.socket() as Socket:
        Socket.bind(('127.0.0.1', 0))
        Settings['Port'] = Socket.getsockname()[1]
    SettingsPath.write_text(json.dumps(Settings), encoding='utf-8')
    Process = subprocess.Popen([Executable, str(SettingsPath)], stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    try:
        Url = f"http://127.0.0.1:{Settings['Port']}"
        for Attempt in range(100):
            if Process.poll() is not None:
                raise RuntimeError(Process.stderr.read().decode())
            try:
                urllib.request.urlopen(Url, timeout=1)
            except urllib.error.HTTPError as Error:
                assert Error.code == 401
                break
            except urllib.error.URLError:
                time.sleep(.1)
            else:
                raise AssertionError('Unauthenticated access allowed')
        else:
            raise AssertionError('Server startup timed out')
        Auth = base64.b64encode(b'testadmin:Test-only-password-4829').decode()
        for Route in ['/', '/api/resources']:
            for Credentials in [None, 'Basic wrong']:
                Request = urllib.request.Request(Url + Route, headers={} if Credentials is None else {'Authorization': Credentials})
                try:
                    urllib.request.urlopen(Request, timeout=2)
                except urllib.error.HTTPError as Error:
                    assert Error.code == 401
                else:
                    raise AssertionError('Invalid credentials accepted')
        time.sleep(1.2)
        for Route in ['/', '/api/resources']:
            Request = urllib.request.Request(Url + Route, headers={'Authorization': 'Basic ' + Auth})
            with urllib.request.urlopen(Request, timeout=2) as Response:
                assert Response.headers['Cache-Control'] == 'no-store'
                Body = Response.read().decode()
                if Route == '/':
                    assert 'Show system resources utilization' in Body
                    assert '<canvas' in Body
                else:
                    Snapshot = json.loads(Body)
                    for Name in ['Cpu', 'Memory', 'Disk']:
                        assert Snapshot[Name + 'Available']
                        assert 0 <= Snapshot[Name + 'Percent'] <= 100
    finally:
        Process.terminate()
        Process.wait(timeout=10)
        Process.stderr.close()
    for Field, Value in [('Port', 0), ('Port', 65536), ('AdminPassword', 'CHANGE-ME'), ('AdminUsername', '')]:
        Invalid = dict(Settings)
        Invalid[Field] = Value
        SettingsPath.write_text(json.dumps(Invalid), encoding='utf-8')
        Result = subprocess.run([Executable, str(SettingsPath)], capture_output=True, timeout=10)
        assert Result.returncode != 0
print('HTTP authentication, dashboard, resource API and settings validation passed')
