import time
from shutil import ExecError
import pytest
from traceability_report import verifies_tickets

from dfiibridge_core import ChannelServer, ChannelClient


def test_polling_connection():
    ch = ChannelClient()
    # Throw an exception upon unsuccessful connection
    with pytest.raises(RuntimeError):
        ch.connect("tcp://veryverybadstringEXawDrZVC:93029")

    assert not ch.connected


def test_recv_timeout(verifies_tickets):
    verifies_tickets("DFIIBRIDGE-60", "DFIIBRIDGE-18")

    ch_serv = ChannelServer()
    with pytest.raises(Exception):
        ch_serv.recv_string(10) # non blocking receive 10msec
    start = time.time()
    with pytest.raises(Exception):
        ch_serv.recv_string(3000) # get "" after 3 seconds (timeout)
    end = time.time()
    assert 2.9 < end - start < 3.1

def test_dctor():
    ch_serv = ChannelServer()
    del ch_serv
    ch_initiator = ChannelClient() # zmq_REQ
    del ch_initiator

def test_recv_send_timeout(verifies_tickets):
    verifies_tickets("DFIIBRIDGE-60", "DFIIBRIDGE-18")
    ch_serv = ChannelServer()
    ch_serv.bind_free_port()

    ch_initiator = ChannelClient()
    ch_initiator.connect(ch_serv.bind_address, 2)

    ch_initiator.send_string("hi")
    assert ch_serv.recv_string() == "hi"
    ch_serv.send_string("hi to you too")
    assert ch_initiator.recv_string(1000) == "hi to you too"

    with pytest.raises(Exception):
        ch_serv.recv_string(10) # let it timeout -> exception thrown

    ch_initiator.send_string("hi") # client sends something
