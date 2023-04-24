import logging
import time
import pytest
from traceability_report import verifies_tickets


from dfiibridge_core import (
    CoreSessionManager,
    DfiiBridgeClient,
    DfiiBridgeServer,
    RemoteCallback,
    LoggingCallback,
)
from logging_callback import SimpleLogger
from traceability_report import verifies_tickets
from dfiibridge import callback


class MaxRemote(RemoteCallback):
    def callback(self, ws, numbers_str):
        print("Inside of callback max.")
        numbers = [int(s) for s in numbers_str]
        return str(max(numbers))


class SumRemote(RemoteCallback):
    def callback(self, ws, numbers_str):
        print("Inside of callback sum.")
        numbers = [int(s) for s in numbers_str]
        return str(sum(numbers))


class EchoRemote(RemoteCallback):
    def callback(self, ws, strings):
        print("Inside of echo.")
        return strings[0]


class PingPongRemote(RemoteCallback):
    def callback(self, ws, args):
        print("Inside of pingpong.")
        try:
            result = ws.execute("echo", ["pong"], True, 1000)
        except Exception as e:
            print(
                f"Origin session: {ws.get_origin_session().hostname} {ws.get_origin_session().port}"
            )
            print(
                f"Target session: {ws.get_connected_sessions()[0].hostname} {ws.get_connected_sessions()[0].port}"
            )
            return f"failure {e}"
        print("After pingpong.")
        return args[0] + result[0]


mpingpong = PingPongRemote()
msum = SumRemote()
mmax = MaxRemote()
mecho = EchoRemote()


@callback
def simple_CB(origin_client, *args):
    return f"Hallo: {args}"


@callback
def long_return(_, *args):
    return "A" * int(1e9)


def create_server():
    _server = DfiiBridgeServer()  # zmq_REQ

    _server.register_function("ping_pong", mpingpong)
    _server.register_function("sum_from_str", msum)
    _server.register_function("max_from_str", mmax)
    _server.register_function("echo", mecho)
    _server.register_function("long_return", long_return)

    _server.listen_async()
    time.sleep(1)
    return _server


@pytest.fixture
def server():
    return create_server()


origin_server = server
target_server = server


def test_set_userdata(verifies_tickets):

    verifies_tickets("DFIIBRIDGE-70")

    _server = DfiiBridgeServer()  # zmq_REQ
    _server.set_userdata({"type": "test"})
    assert _server.get_session().userdata["type"] == "test"


def test_executing(server):

    csm = CoreSessionManager()

    client = DfiiBridgeClient(csm)  # zmq_REQ

    s = csm.get_session(server.get_hostname(), server.get_port())
    assert s is not None
    client.connect_to_endpoint(s)

    assert "5" == client.execute("max_from_str", ["1", "3", "5"], True, 100)[0]
    assert "66" == client.execute("max_from_str", ["1", "66", "5"], True, 100)[0]

    assert "9" == client.execute("sum_from_str", ["1", "3", "5"], True, 100)[0]
    assert "72" == client.execute("sum_from_str", ["1", "66", "5"], True, 100)[0]

    assert "A" * int(1e9) == client.execute("long_return", [], True, 50000)[0]


def test_async(server):

    csm = CoreSessionManager()

    client = DfiiBridgeClient(csm)

    s = csm.get_session(server.get_hostname(), server.get_port())
    assert s is not None

    client.connect_to_endpoint(s)
    assert "5" == client.execute("max_from_str", ["1", "3", "5"], True, 100)[0]


def test_origin_session(target_server, origin_server):

    csm = CoreSessionManager()

    client = DfiiBridgeClient(csm)

    # set the origin server
    client.set_origin_session(origin_server.get_session())
    assert client.get_origin_session().hostname == origin_server.get_session().hostname
    assert client.get_origin_session().port == origin_server.get_session().port

    server_logger1 = SimpleLogger(logging.DEBUG)
    server_logger2 = SimpleLogger(logging.DEBUG)
    client_logger = SimpleLogger(logging.DEBUG)
    origin_server.register_logging_function(server_logger1)
    target_server.register_logging_function(server_logger2)
    client.register_logging_function(client_logger)

    # set the target server session
    client.connect_to_endpoint(target_server.get_session())

    ###########################################################

    assert csm.ping_session(client.get_connected_sessions()[0])
    assert csm.ping_session(client.get_origin_session())

    # ping the target session, it will call origin server and receive
    # pong and append it to the result. In the end, we will have pingpong
    assert "pingpong" == client.execute("ping_pong", ["ping"], True, 100)[0]

    origin_server.unregister_logging_function(server_logger1)
    target_server.unregister_logging_function(server_logger2)
    client.unregister_logging_function(client_logger)


# For different log levels, a different number of entries in the log file are expected.
@pytest.mark.parametrize(
    "register_logging, log_level, callback, log_is_not_empty, expected_contents",
    [
        (
            True,
            logging.INFO,
            simple_CB,
            True,
            ["INFO", "max_from_str", "981", 'request_reply": true'],
        ),
        (False, logging.INFO, simple_CB, False, None),
        (True, logging.DEBUG, simple_CB, True, ["INFO", "max_from_str"]),
        (True, logging.CRITICAL, None, False, None),  # no log enties are expected
        (True, logging.ERROR, None, False, None),  # no log enties are expected
        (False, logging.WARNING, None, False, None),  # no log enties are expected
    ],
)
def test_server_logging(
    verifies_tickets,
    caplog,
    server,
    register_logging,
    log_level,
    callback,
    log_is_not_empty,
    expected_contents,
):
    """
    This tests creates a news server instances and registers a simple file logger callback.
    After that a client is connected and the client tiggers some action on the server.
    The tests verifies whether the log content is empty if expected and whether the expected
    test snippets can be found in the logging content.
    The pytest caplog feature is used to access the logging content.
    """

    verifies_tickets("DFIIBRIDGE-12")

    caplog.clear()
    caplog.set_level(logging.INFO)

    csm = CoreSessionManager()

    server_logger = SimpleLogger(log_level)

    if register_logging:
        server.register_logging_function(server_logger)

    my_client = DfiiBridgeClient()

    s = csm.get_session(server.get_hostname(), server.get_port())
    assert s is not None
    my_client.connect_to_endpoint(s)

    # execute some client action and verify that corresponding entries are created
    assert (
        "986" == my_client.execute("max_from_str", ["986", "981", "718"], True, 1000)[0]
    )

    # is the log content empyt or not?
    assert (caplog.text != "") == log_is_not_empty

    # check
    if expected_contents is not None:
        for expected in expected_contents:
            assert expected in caplog.text

    server.unregister_logging_function(server_logger)


# For different log levels, a different number of entries in the log file are expected.
@pytest.mark.parametrize(
    "register_logging, log_level, callback, log_is_not_empty, expected_contents",
    [
        (True, logging.INFO, simple_CB, False, None),
        (False, logging.INFO, simple_CB, False, None),
        (True, logging.DEBUG, simple_CB, True, ["DEBUG", "Hallo: ('Egbert'"]),
        (True, logging.CRITICAL, None, False, None),
        (True, logging.ERROR, None, False, None),
    ],
)
def test_client_logging(
    verifies_tickets,
    caplog,
    register_logging,
    log_level,
    callback,
    log_is_not_empty,
    expected_contents,
):

    """
    This tests creates a new server and client instances, registers a logging callback for the client
    instance. The tests verifies whether the log content is empty if expected and whether the expected
    test snippets can be found in the logging content.
    The pytest caplog feature is used to access the logging content.
    """

    verifies_tickets("DFIIBRIDGE-12")
    caplog.clear()
    caplog.set_level(logging.NOTSET)

    server = DfiiBridgeServer({"type": "test"})
    if callback is not None:
        server.register_function("my_cb", callback)

    server.listen_async()
    time.sleep(1)

    csm = CoreSessionManager()
    my_client = DfiiBridgeClient()

    simple_logger = SimpleLogger(log_level)
    if register_logging:
        my_client.register_logging_function(simple_logger)

    my_client.connect_to_endpoint(server.get_session())
    response = my_client.execute("my_cb", ["Egbert"], True, 100)

    # is the log content empyt or not?
    assert (caplog.text != "") == log_is_not_empty

    if expected_contents is not None:
        for expected in expected_contents:
            assert expected in caplog.text

    server.unregister_logging_function(simple_logger)


if __name__ == "__main__":
    test_executing()
