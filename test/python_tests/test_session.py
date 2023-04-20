import os
import json
import tempfile
import pytest

from dfiibridge_core import CoreSessionManager, Session

def test_member_variables():
    s = Session("thost", 1110, "tkey")

    assert isinstance(s.port, int)
    assert isinstance(s.hostname, str)
    assert isinstance(s.version, str)
    assert s.port == 1110
    assert s.version == "1.0.0"

    # string JSON:
    data = "{\"hostname\":\"mhost\",\"port\":1112,\"key\":\"1vcwefqv7890\"}"
    s2 = Session.from_string(data)

    assert s2.hostname == "mhost"
    assert s2.port == 1112
    assert isinstance(s2, Session)
    assert s2.version == "1.0.0"

def test_userdata():
    # set using dict
    s = Session("thost", 1113, "tkey")
    s.set_userdata({"a": "b"})
    assert s.userdata["a"] == "b"

    # set directly from json string
    data = "{\"hostname\":\"mhost\",\"port\":1114,\"key\":\"1vcwefqv7890\", \"userdata\": {\"c\":\"d\"}  }"
    s3 = Session.from_string(data)
    assert s3.userdata["c"] == "d"

    # raise exception on bad parsing
    data_spoiled = "{\"hostnam}\",\"po{}rt\":1}133342,\"key\"1vcwed\"}  }"
    with pytest.raises(RuntimeError):
        Session.from_string(data_spoiled)

def test_session_file():
    csm = CoreSessionManager()

    with tempfile.TemporaryDirectory() as temp_dir:
        # create session manager with temp dir as sessions dir
        csm.set_root_directory(temp_dir)
        assert os.path.isdir(csm.get_root_directory())
        assert csm.get_root_directory() == temp_dir

        s = Session("thost", 1115, "tkey")

        # when check enabled, exception will be raised if file is not present
        with pytest.raises(RuntimeError):
            csm.get_session_file_path(s, True)

        csm.write_as_json(s)
        assert os.path.isfile(csm.get_session_file_path(s))

        csm.delete_session_file(s)
        assert not os.path.isfile(csm.get_session_file_path(s))

def test_session_file_data():
    csm = CoreSessionManager()

    with tempfile.TemporaryDirectory() as temp_dir:

        # create session manager with temp dir as sessions dir
        csm.set_root_directory(temp_dir)

        s = Session("thost", 1116, "tkey")
        csm.write_as_json(s)

        # load already saved json file
        with open(csm.get_session_file_path(s)) as f:
            json_data = json.load(f)

        assert s.port == json_data["port"]
        assert s.hostname == json_data["hostname"]
        assert s.key == json_data["key"]
        assert s.version == json_data["version"]

        csm.delete_session_file(s)
        assert not os.path.isfile(csm.get_session_file_path(s))

def test_active_sessions():

    csm = CoreSessionManager()
    with tempfile.TemporaryDirectory() as temp_dir:

        # create session manager with temp dir as sessions dir
        csm.set_root_directory(temp_dir)

        s1 = Session("thost", 1116, "tkey")
        csm.write_as_json(s1)
        s2 = Session("thost", 1117, "tkey")
        csm.write_as_json(s2)
        s3 = Session("thost", 1118, "tkey")
        csm.write_as_json(s3)
        s4 = Session("thost", 1119, "tkey")
        csm.write_as_json(s4)

        active_sessions = csm.find_sessions()
        assert len(active_sessions) == 4

        assert csm.contains(s1)
        assert csm.contains(s2.hostname, s2.port)
        assert csm.contains("thost", 1119)

        # Delete files altogether
        assert os.path.isfile(csm.get_session_file_path(s1))
        assert os.path.isfile(csm.get_session_file_path(s2))
        csm.delete_session_files([s1, s2, s3])
        assert not os.path.isfile(csm.get_session_file_path(s1))
        assert not os.path.isfile(csm.get_session_file_path(s2))

        # s4 will be deleted while pinging....
        active_sessions = csm.find_sessions(True)
        assert len(active_sessions) == 0

def test_csm_retrieve_session():

    # locals
    csm = CoreSessionManager()

    with tempfile.TemporaryDirectory() as temp_dir:

        # create session manager with temp dir as sessions dir
        csm.set_root_directory(temp_dir)

        # an empty sessions dir should return no active sessions
        assert csm.find_sessions() == ()

        # create a new session file and check its existence
        s1 = Session("thost", 3200, "tkey")
        csm.write_as_json(s1)
        assert csm.contains(s1)
        s2 = Session("thost", 3201, "tkey")
        csm.write_as_json(s2)
        assert csm.contains(s2)

        # try to find a session path using session & (host, port) tuple
        assert csm.get_session_file_path(s1) == os.path.join(temp_dir, f"thost_3200.json")
        assert csm.get_session_file_path("thost", 3201) == os.path.join(temp_dir, f"thost_3201.json")

        # check if it can find a session by host and port
        assert csm.get_session("thost", 3200) == s1

        # no criteria returns all sessions
        assert len(csm.find_sessions()) == 2

        # try to connection check a session, which will fail for all
        assert len(csm.find_sessions()) == 2

        # ping active sessions and which deletes upon failing
        assert not csm.ping_session(s2)
        assert len(os.listdir(temp_dir)) == 1
        assert not csm.ping_session("thost", 3200)
        assert len(os.listdir(temp_dir)) == 0

        # try to remove session file from previously removed session
        assert csm.delete_session_file(s1) == False

def test_csm_parse():

    # locals
    csm = CoreSessionManager()

    with tempfile.TemporaryDirectory() as temp_dir:
        # create a new session file and check its existence
        csm.set_root_directory(temp_dir)

        s1 = Session("thost", 3200, "tkey")
        csm.write_as_json(s1)
        s2 = Session("thost", 3201, "tkey")
        csm.write_as_json(s2)

        assert len(csm.find_sessions()) == 2
        assert len(csm.find_sessions(True)) == 0
        assert len(os.listdir(temp_dir)) == 0

        # try to load a bad session file
        # and check for removal afterwards
        bad_file = os.path.join(temp_dir, "bad.json")

        with open(bad_file, "w") as f:
            f.write("cant parse me")

        assert len(csm.find_sessions(True)) == 0
        assert os.path.exists(bad_file) == False # non-active session has been deleted

        # try to find session file path without any parameters
        with pytest.raises(RuntimeError):
            csm.get_session_file_path("sdxw", 4513, True)

if __name__ == "__main__":
    test_active_sessions()
