import logging
import time
import pytest


from DfiiBridgeCore import CoreSessionManager, DfiiBridgeClient, DfiiBridgeServer, RemoteCallback, LoggingCallback
from logging_callback import SimpleLogger
from traceability_report import verifies_tickets
from DfiiBridge import callback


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
            print(f"Origin session: {ws.get_origin_session().hostname} {ws.get_origin_session().port}")
            print(f"Target session: {ws.get_connected_sessions()[0].hostname} {ws.get_connected_sessions()[0].port}")
            return f"ERROR: {e}"
        print("After pingpong.")
        return args[0] + result[0]

mpingpong = PingPongRemote()
msum = SumRemote()
mmax = MaxRemote()
mecho = EchoRemote()


@callback
def simple_CB(origin_client, args):
    return f"Hallo: {args}"



def create_server():
    # create target
    target_server = DfiiBridgeServer() # zmq_REQ

    target_server.register_function("ping_pong", mpingpong)
    target_server.register_function("sum_from_str", msum)
    target_server.register_function("max_from_str", mmax)
    target_server.register_function("echo", mecho)

    return target_server


def test_executing():

    csm = CoreSessionManager()

    client = DfiiBridgeClient() # zmq_REQ

    server = create_server()
    server.listen_async()
    time.sleep(2)

    s = csm.get_session(server.get_hostname(), server.get_port())
    assert s is not None
    client.connect_to_endpoint(s)

    assert "5" == client.execute("max_from_str", ["1", "3", "5"])[0]
    assert "66" == client.execute("max_from_str", ["1", "66", "5"])[0]

    assert "9" == client.execute("sum_from_str", ["1", "3", "5"])[0]
    assert "72" == client.execute("sum_from_str", ["1", "66", "5"])[0]


def test_async():
    csm = CoreSessionManager()

    client = DfiiBridgeClient()

    server = create_server()
    # start the server
    server.listen_async()

    time.sleep(2) # wait for json file to be written

    s = csm.get_session(server.get_hostname(), server.get_port())
    assert s is not None

    client.connect_to_endpoint(s)
    assert "5" == client.execute("max_from_str", ["1", "3", "5"])[0]

def test_origin_session(caplog):
    caplog.clear()
    caplog.set_level(logging.DEBUG)

    csm = CoreSessionManager()

    client = DfiiBridgeClient()
    origin_server = create_server()
    target_server = create_server()
    origin_server.listen_async()
    target_server.listen_async()
    time.sleep(2)


    # set the origin server
    client.set_origin_session(origin_server.get_session())
    assert client.get_origin_session().hostname == origin_server.get_session().hostname
    assert client.get_origin_session().port == origin_server.get_session().port


    server_logger = SimpleLogger(logging.DEBUG)
    origin_server.register_logging_function(server_logger)
    target_server.register_logging_function(server_logger)
    client.register_logging_function(server_logger)

    # set the target server session
    client.connect_to_endpoint(target_server.get_session())

    ###########################################################

    assert csm.ping_session(client.get_connected_sessions()[0])
    assert csm.ping_session(client.get_origin_session())

    # ping the target session, it will call origin server and receive
    # pong and append it to the result. In the end, we will have pingpong
    assert "pingpong" == client.execute("ping_pong", ["ping"])[0]

    print("Logging content:")
    print(caplog.text)


# For different log levels, a different number of entries in the log file are expected.
@pytest.mark.parametrize("register_logging, log_level, callback, log_is_not_empty, expected_contents",
                    [(True,  logging.INFO,  simple_CB, True, ["INFO", "max_from_str", "981", "request_reply\": true"]),
                     (False,  logging.INFO,  simple_CB, False, None),
                     (True,  logging.DEBUG,   simple_CB, True, ["INFO", "max_from_str"]),
                     (True,  logging.CRITICAL, None, False, None),   # no log enties are expected
                     (True,  logging.ERROR, None, False, None),   # no log enties are expected
                     (False, logging.WARNING, None, False, None),   # no log enties are expected
                     ])

def test_server_logging(verifies_tickets,
            caplog,
            register_logging,
            log_level,
            callback,
            log_is_not_empty,
            expected_contents):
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
    my_server = create_server()

    server_logger = SimpleLogger(log_level)
    if register_logging:
        my_server.register_logging_function(server_logger)

    my_server.listen_async()
    time.sleep(2) # wait for json file to be written

    my_client = DfiiBridgeClient()

    s = csm.get_session(my_server.get_hostname(), my_server.get_port())
    assert s is not None
    my_client.connect_to_endpoint(s)

    # execute some client action and verify that corresponding entries are created
    assert "986" == my_client.execute("max_from_str", ["986", "981", "718"])[0]

    # is the log content empyt or not?
    assert (caplog.text != "") == log_is_not_empty

    # check
    if expected_contents is not None:
        for expected in expected_contents:
            assert expected in caplog.text

    my_server.unregister_logging_function(server_logger)


# For different log levels, a different number of entries in the log file are expected.
@pytest.mark.parametrize("register_logging, log_level, callback, log_is_not_empty, expected_contents", 
                    [ (True,  logging.INFO,  simple_CB, False, None), 
                      (False, logging.INFO,  simple_CB, False, None),
                      (True,  logging.DEBUG, simple_CB, True, ["DEBUG", "Hallo: ('Egbert'"]),
                      (True,  logging.CRITICAL, None, False, None),
                      (True,  logging.ERROR, None, False, None)
                     ])

def test_client_logging(verifies_tickets,
            caplog,
            register_logging,
            log_level,
            callback,
            log_is_not_empty,
            expected_contents):

    """
    This tests creates a new server and client instances, registers a logging callback for the client
    instance. The tests verifies whether the log content is empty if expected and whether the expected
    test snippets can be found in the logging content.
    The pytest caplog feature is used to access the logging content.
    """

    verifies_tickets("DFIIBRIDGE-12")
    caplog.clear()
    caplog.set_level(logging.NOTSET)

    my_server = DfiiBridgeServer({"type": "test"})
    if callback is not None:
        my_server.register_function("my_cb", callback)

    my_server.listen_async()
    time.sleep(1)

    csm = CoreSessionManager()
    my_client = DfiiBridgeClient()

    simple_logger = SimpleLogger(log_level)
    if register_logging:
        my_client.register_logging_function(simple_logger)

    my_client.connect_to_endpoint(my_server.get_session())
    response = my_client.execute("my_cb", ["Egbert"])

    # is the log content empyt or not?
    assert (caplog.text != "") == log_is_not_empty

    if expected_contents is not None:
        for expected in expected_contents:
            assert expected in caplog.text

    my_server.unregister_logging_function(simple_logger)


if __name__ == "__main__":
    test_executing()
