import json
import inspect
import pytest

@pytest.fixture
def verifies_tickets(record_property):
    """Pytest fixture to add a linke between a Jira implementation ticket and a pytest
    e.g.
    ``` python
    from traceability_report import verifies_tickets
    def test_abc(verifies_tickets):
        verifies_tickets("DFIIBRIDGE-1", "DFIIBRIDGE-2")
    ```

    Args:
        record_property (Callable): Function that can be used
    """
    def inner(*ticket_list):
        x = inspect.getouterframes( inspect.currentframe() )[1]

        record_property("JIRA",
                        json.dumps({
                            "ticketlist": ticket_list,
                            "testname": x.function,
                            "filename": x.filename,
                            "lineno": x.lineno
                            })
                        )
    return inner