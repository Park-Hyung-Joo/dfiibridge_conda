import pytest
from DfiiBridge import callback, skill_callback
from DfiiBridgeCore import DfiiBridgeServer, DfiiBridgeClient
from DfiiBridge import Workspace
from time import sleep
from traceability_report import verifies_tickets


@callback
def test(origin_client, args):
    return f"Hallo: {args}"


@skill_callback
def skill_example(origin_ws, args):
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
    return server


def test_callback_decorator(server, verifies_tickets):
    verifies_tickets("DFIIBRIDGE-24")

    client = DfiiBridgeClient()
    client.connect_to_endpoint(server.get_session())
    # dummy setup -> client is pointing to the server... just need for decoding
    client.set_origin_session(server.get_session())

    assert client.execute("test", ["hello", "test"])[
        0] == "Hallo: ('hello', 'test')"

    # Check if number and string are encoded correctly
    assert client.execute("skill_example", ["[1,2,3, \"test\"]"])[
        0] == "__pyReconstructSkillObjects('(nil complex (1 2 3 \"test\") 123 \"Example\" 13 (nil test (1 2 3))))"
