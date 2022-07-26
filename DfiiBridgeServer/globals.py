import os
import re

COMMAND_VIRTUOSO = lambda gui, init, path_to_skill_server: ["virtuoso", gui, init, "-replay", path_to_skill_server]

# Session creation pattern to find DfiiBridge information in Virtuoso stdout
DFII_LABEL_PATTERN = r"^\[INFO\]\s+DfiiBridge\s+running\s+on\s+(.*?):(\d+)\s+status:(\w+)"

DFII_LABEL_PATTERN = re.compile(DFII_LABEL_PATTERN, re.VERBOSE)
