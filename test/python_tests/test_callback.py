import pytest
from dfiibridge import callback, skill_callback
from dfiibridge_core import DfiiBridgeServer, DfiiBridgeClient
from dfiibridge import Workspace
from time import sleep
from traceability_report import verifies_tickets


@callback
def test(_, *args):
    return f"Hallo: {args}"


@skill_callback
def skill_example(_, *args):
    return {"complex": args[0], 123: "Example", 13: {"test": [1, 2, 3]}}

@pytest.fixture
def server():
    server = DfiiBridgeServer({
        "type": "test"
    })
    server.register_function("test", test)
    server.register_function("skill_example", skill_example)

    server.listen_async()
    sleep(1)

    yield server

    server.stop()

server_dummy = server

def test_callback_decorator(server, server_dummy, verifies_tickets):
    verifies_tickets("DFIIBRIDGE-24")

    client = DfiiBridgeClient()
    client.connect_to_endpoint(server.get_session())
    # dummy setup -> client is pointing to the dummy server... just need for decoding
    client.set_origin_session(server_dummy.get_session())

    assert client.execute("test", ["hello", "test"], True, 100)[0] == "Hallo: ('hello', 'test')"

    # Check if number and string are encoded correctly
    assert client.execute("skill_example", ["[1,2,3, \"test\"]"], True, 100)[0] == "DfiiBridge__pyReconstructSkillObjects('(nil complex (1 2 3 \"test\") 123 \"Example\" 13 (nil test (1 2 3))))"
