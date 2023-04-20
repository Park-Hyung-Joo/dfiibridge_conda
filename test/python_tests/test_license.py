import pytest
from traceability_report import verifies_tickets
import pkg_resources
import os
import glob
import dfiibridge

def test_license_file(verifies_tickets):
    verifies_tickets("DFIIBRIDGE-26")

    final_dir = ""
    dist_dir = glob.glob(dfiibridge.__path__[0]+"*dist-info")
    if dist_dir:
        final_dir = dist_dir[0]

    egg_dir = glob.glob(dfiibridge.__path__[0]+"*egg-info")
    if egg_dir:
        final_dir = egg_dir[0]

    license_file = os.path.join(final_dir, "LICENSE")

    with open(license_file, "r") as f:
        content = f.read()
        assert " Copyright (C) 2021-2022 Infineon Technologies AG <https://infineon.com/> - dfiibridge" in content
        assert " Copyright (C) 2007 Free Software Foundation, Inc. <https://fsf.org/> - skillbridge" in content
