import os
import pytest
from traceability_report import verifies_tickets


@pytest.fixture(scope="module")
def get_source_dir(request):
    '''
    Return the source directory of the currently running test script
    Normally the tests are executed in the directory test/test_skillbridge.py/basedir
    '''
    import dfiibridge_core
    return os.path.dirname(dfiibridge_core.__file__)

def test_compilation(verifies_tickets, get_source_dir):
    """Check if all c++ wrappers have been created correctly
    """

    verifies_tickets("DFIIBRIDGE-3")

    assert os.path.isfile(os.path.join(get_source_dir, "_dfiibridge_core.cpython-39-x86_64-linux-gnu.so"))
    assert os.path.isfile(os.path.join(get_source_dir, "dfiibridge_core.py"))
