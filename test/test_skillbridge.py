import pytest
from traceability_report import verifies_tickets

@pytest.fixture(scope="module")
def get_source_dir(request):
    '''
    Return the source directory of the currently running test script
    Normally the tests are executed in the directory test/test_skillbridge.py/basedir
    '''

    return request.fspath.join('..').join('..')

def test_license_file(verifies_tickets, get_source_dir):
    verifies_tickets("DFIIBRIDGE-26")

    license_file = get_source_dir.join('LICENSE')

    with open(license_file, "r") as f:
        assert "skillbridge" in f.read()
