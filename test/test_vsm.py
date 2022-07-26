import pytest
from traceability_report import verifies_tickets   
import tempfile
import os
from DfiiBridge import VirtuosoSessionManager
from DfiiBridgeCore import Session

def test_finding_virtuoso_session(verifies_tickets, monkeypatch):

    verifies_tickets("DFIIBRIDGE-16")

    # create temp session dir
    with tempfile.TemporaryDirectory() as temp_dir:

        # create session manager with temp dir as sessions dir
        vsm = VirtuosoSessionManager()
        vsm.set_root_directory(temp_dir)
        
        s = Session()
        s.port = 1234
        s.hostname = "somehost"
        s.set_userdata({"project": "example_project"})
        vsm.write_as_json(s)

        monkeypatch.setenv("DFIIBRIDGE_VIRTUOSO_SESSION_FILE", os.path.join(temp_dir, "somehost_1234.json"))

        session = vsm.find_virtuoso_session_from_env(False)

        assert s.port == session.port
        assert s.hostname == session.hostname
        assert session.userdata["project"] == "example_project"
