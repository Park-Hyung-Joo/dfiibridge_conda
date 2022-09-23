import os
import subprocess
import tempfile
from unittest import mock

import pkg_resources
import pytest
from DfiiBridge import VirtuosoSessionManager
from DfiiBridgeCore import Session
from DfiiBridgeServer.session_maker import (
    DfiiBridgeServerNotStartedException, SessionMaker, TimeoutException)

from helpers import MockedProcess
from traceability_report import verifies_tickets

skill = pkg_resources.resource_filename("DfiiBridgeServer", "dfiiBridge.il")

@mock.patch("subprocess.Popen")
def test_creating_virtuoso_session(mock_subprocess_popen, verifies_tickets):

    verifies_tickets("DFIIBRIDGE-13")

    # this will not do anything, because subprocess is patched

    # some helpers
    skill_server_file = skill

    # TEST 1 : outside of Camino
    SessionMaker.create_session(no_cdsinit=False,
                                no_gui=False)

    expected_call = [
        'virtuoso',
        '', '',
        '-replay',
        skill_server_file
    ]

    mock_subprocess_popen.assert_called_with(expected_call, stdout=mock.ANY, stdin=subprocess.PIPE, stderr=mock.ANY, env=mock.ANY)

    # TEST 2 : outside of Camino with options
    SessionMaker.create_session(no_cdsinit=True,
                                no_gui=True)

    expected_call = [
        'virtuoso',
        '-nograph',
        '-nocdsinit',
        '-replay',
        skill_server_file
    ]

    mock_subprocess_popen.assert_called_with(expected_call, stdout=mock.ANY, stdin=subprocess.PIPE, stderr=mock.ANY, env=mock.ANY)

    # TEST 3 : inside of Camino with options
    COMMAND_VIRTUOSO = lambda gui, init, path_to_skill_server: ["A", gui, init, path_to_skill_server]

    SessionMaker.create_session(no_cdsinit=True,
                                no_gui=True, cmd=COMMAND_VIRTUOSO)

    expected_call = COMMAND_VIRTUOSO("-nograph", "-nocdsinit", skill_server_file)

    mock_subprocess_popen.assert_called_with(expected_call, stdout=mock.ANY, stdin=subprocess.PIPE, stderr=mock.ANY, env=mock.ANY)


    # TEST 4 : add environment
    env = {"test": "test"}
    SessionMaker.create_session(no_cdsinit=True, no_gui=True, cmd=COMMAND_VIRTUOSO, env=env)

    mock_subprocess_popen.assert_called_with(expected_call, stdout=mock.ANY, stdin=subprocess.PIPE, stderr=mock.ANY, env=env)


def test_wait_for_virtuoso_session(verifies_tickets):

    verifies_tickets("DFIIBRIDGE-13")

    # create temp session dir
    with tempfile.TemporaryDirectory() as temp_dir:

        # this needs to be left aligned, because of the dfii regex pattern
        example_output = """
[INFO] O.K. module 'kernel/2.0.1' is unloaded.
[INFO] Initializing 'kernel:kernel/1.10.3 (Kernel Release)'...
[INFO] module 'kernel/1.10.3' is loaded
[INFO] O.K. module 'exechandler/1.0' is unloaded.
[INFO] module 'exechandler/1.0' is loaded
[INFO] O.K. module 'dmsystem4flow/1.0' is unloaded.
[INFO] module 'dmsystem4flow/1.0' is loaded
[INFO] O.K. module 'statpro/1.0' is unloaded.
.......
[INFO] DfiiBridge running on myhost123:1234 status:OK
.......
        """

        # create session manager with temp dir as sessions dir
        vsm = VirtuosoSessionManager()
        vsm.set_root_directory(temp_dir)

        # create an emulated process which will produce the example output
        proc = MockedProcess(temp_dir, example_output, 0)

        # create a session file matching this process output
        s = Session()
        s.hostname = "myhost123"
        s.port = 1234
        s.set_userdata({"project": "example_project"})
        vsm.write_as_json(s)

        # wait for the process to finish and get the session
        session = SessionMaker.wait_for_session(proc, vsm, None, None)

        assert session
        assert session.hostname == s.hostname
        assert session.port == s.port


def test_wait_for_virtuoso_session_fail(verifies_tickets):

    verifies_tickets("DFIIBRIDGE-13")

    # create temp session dir
    with tempfile.TemporaryDirectory() as temp_dir:

        # this needs to be left aligned, because of the dfii regex pattern
        example_output = """
[INFO] O.K. module 'kernel/2.0.1' is unloaded.
[INFO] Initializing 'kernel:kernel/1.10.3 (Kernel Release)'...
[INFO] module 'kernel/1.10.3' is loaded
[INFO] O.K. module 'exechandler/1.0' is unloaded.
[INFO] module 'exechandler/1.0' is loaded
[INFO] O.K. module 'dmsystem4flow/1.0' is unloaded.
[INFO] module 'dmsystem4flow/1.0' is loaded
[INFO] O.K. module 'statpro/1.0' is unloaded.
.......
[ERROR] Failed to start virtuoso
.......
        """

        # create session manager with temp dir as sessions dir
        vsm = VirtuosoSessionManager()
        vsm.set_root_directory(temp_dir)

        # create an emulated process which will produce the example output
        proc = MockedProcess(temp_dir, example_output, 1)

        # wait for the process to finish
        with pytest.raises(DfiiBridgeServerNotStartedException):
            session = SessionMaker.wait_for_session(proc, vsm, None, None)
