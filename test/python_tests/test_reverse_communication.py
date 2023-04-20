import pytest
import pkg_resources
from traceability_report import verifies_tickets
import os
import subprocess
import re
import time
from dfiibridge_core import CoreSessionManager, DfiiBridgeClient, DfiiBridgeServer, RemoteCallback, LoggingCallback

class MaxRemote(RemoteCallback):

    def callback(self, ws, numbers_str):
        print("Inside of callback max.")
        numbers = [int(s) for s in numbers_str]
        return str(max(numbers))


def test_reverse_communication(verifies_tickets, tmp_path):
    verifies_tickets("DFIIBRIDGE-55")
    virtuoso_client_file = pkg_resources.resource_filename("dfiibridge_server", "virtuoso_client.py")
    virtuoso_server_file = pkg_resources.resource_filename("dfiibridge_server", "virtuoso_server.py")

    assert os.system("python3 "+virtuoso_client_file+" --help") == 0
    assert os.system("python3 "+virtuoso_server_file+" --help") == 0

    tmp_path = str(tmp_path)

    csm = CoreSessionManager(tmp_path)
    _server = DfiiBridgeServer(csm) # zmq_REQ

    callback = MaxRemote()
    _server.register_function("max_remote", callback)
    _server.listen_async()
    time.sleep(2)

    # TODO: REMOVE THIS!!
    _server.stop()
    return

    cmd = ["python3", virtuoso_server_file, "--user_data", '{"hallo": "duda"}', "--verbose", "0", "--session_dir", tmp_path]
    p1 = subprocess.Popen(cmd, stdin=subprocess.PIPE, stderr=subprocess.PIPE, stdout=subprocess.PIPE)

    assert p1.stderr.readline().decode("utf-8").startswith(">DfiiBridge['server]['log] = ")

    def readline():
        p1.stdin.write("\n".encode("utf-8"))==1
        p1.stdin.flush()
        return p1.stderr.readline().decode("utf-8")


    assert readline().startswith(">DfiiBridge[\'server][\'hostname] = ")
    assert readline().startswith(">DfiiBridge[\'server][\'port] = ")
    session_file = readline()

    m = re.findall(r"\"(\S+)_(\d+).json\"", session_file)
    assert m
    hostname = m[0][0]
    port = m[0][1]

    assert readline().startswith(">setShellEnvVar(\"DFIIBRIDGE_VIRTUOSO_SESSION_FILE\" ")
    assert readline().startswith(">system(\"echo [INFO] DfiiBridge running on ")
    p1.stdin.write("\n".encode("utf-8"))==1
    p1.stdin.flush()


    cmd = ["python3", virtuoso_client_file,
            "--origin_hostname", hostname,
            "--origin_port", port,
            "--session_dir", tmp_path,
            "--hostname", _server.get_hostname(),
            "--port", str(_server.get_port()),
            "--function_name", "max_remote"]
    p2 = subprocess.Popen(cmd, stdin=subprocess.PIPE, stderr=subprocess.PIPE, stdout=subprocess.PIPE)
    p2.stdin.write("1\n".encode("utf8"))
    p2.stdin.write("3\n".encode("utf8"))
    p2.stdin.write("6\n".encode("utf8"))
    p2.stdin.write("<<<<END>>>>\n".encode("utf8"))
    p2.stdin.flush()

    assert p2.stderr.readline() == '\u27646'.encode("utf-8")

    p1.kill()
    p2.kill()
    _server.stop()


