import time
from shutil import ExecError
import pytest

from DfiiBridgeCore import ChannelServer, ChannelClient


def test_polling_connection():
    ch = ChannelClient()
    # Throw an exception upon unsuccessful connection
    with pytest.raises(RuntimeError):
        ch.connect("tcp://veryverybadstringEXawDrZVC:93029")

    assert not ch.connected


def test_recv_timeout():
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
