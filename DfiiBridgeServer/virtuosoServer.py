#!/usr/bin/env python3
"""
Python server that receives requests and, if they are valid, executes them in virtuoso.
"""

import sys
import os
import re
from argparse import ArgumentParser
import subprocess
import json
import datetime

from DfiiBridgeServer.helpers import execute_inside_skill
from DfiiBridge import VirtuosoSessionManager
from DfiiBridgeCore import DfiiBridgeServer, RemoteCallback, LoggingCallback

import logging
class VirtuosoLoggingCallback(LoggingCallback):

    def __init__(self, file_name, log_level=logging.INFO):
        super().__init__()

        self.file_name = file_name
        self.log_level = log_level

    def log(self, log_level, log_message):
        with open(self.file_name,'a') as f:
            f.write(f"{datetime.datetime.now()} {log_level}: {log_message}\n")


class SkillCallback (RemoteCallback):

    def __init__(self, timeout):
        super().__init__()
        self.timeout = timeout

    def callback(self, origin_client, args)->str:
        """When something comes in, then execute it as skill and send
        the result back as string

        Args:
            origin_client (DfiiBridgeClient): Calling Client - Not used here
            args (list[str]): Only one entry with the skill code to be run

        Returns:
            str: Pythonized version of the response of the skill code
        """
        if not args:
            return f"ERROR is not {len(args)} {args}"
        if len(args) != 1:
            return f"ERROR len not 1: {len(args)} {args}"

        return execute_inside_skill(args[0], timeout=self.timeout)



class VirtuosoServer:

    def __init__(self, timeout):
        """ VirtuosoServer
        Extend this class and define our custom userdata structure for your design environment.
        """

        csm = VirtuosoSessionManager()

        # Additional extra fields can be passed by the environment variable $DFIIBRIDGE_EXTRA
        # It can be set in the session_maker.py create_session() function call
        extra_fields = json.loads(os.environ.get("DFIIBRIDGE_EXTRA", "{}"))

        if "DFIIBRIDGE_SESSION_ROOT" in os.environ:
            csm.set_root_directory(os.environ["DFIIBRIDGE_SESSION_ROOT"])

        self.server = DfiiBridgeServer(csm, {
                "type": "virtuoso",
                **extra_fields
            })

        # Register the skill callback handler
        self.callback = SkillCallback(timeout)
        log_file_name = os.path.join(csm.get_root_directory(), f"{self.server.get_hostname()}_{self.server.get_port()}.log")
        self.log = VirtuosoLoggingCallback(log_file_name, logging.DEBUG)
        self.server.register_function("skill", self.callback)
        self.server.register_logging_function(self.log)

        # Echo for Session Manager GUI
        execute_inside_skill(
            """system("echo [INFO] DfiiBridge running on """ +
            f"""{self.server.get_hostname()}:{self.server.get_port()} status:OK")""")

        # Save session information for skill
        execute_inside_skill(f"DfiiBridgeServer.log = \"{log_file_name}\"")
        execute_inside_skill(f"DfiiBridgeServer.hostname = \"{self.server.get_hostname()}\"")
        execute_inside_skill(f"DfiiBridgeServer.port = {self.server.get_port()}")
        execute_inside_skill(f"DfiiBridgeServer.session_file = \"{self.server.get_session_file_path()}\"")
        execute_inside_skill(f"setShellEnvVar(\"DFIIBRIDGE_VIRTUOSO_SESSION_FILE\" \"{self.server.get_session_file_path()}\")")

    def listen(self):
        """Start listening
        """
        try:
            self.server.listen() # blocking
        except Exception:
            pass

if __name__ == '__main__':

    argument_parser = ArgumentParser(sys.argv[0])
    argument_parser.add_argument('--timeout',
                                type=float,
                                default=None,
                                help='timeout for commands in seconds (default: infinite)')

    args = argument_parser.parse_args()

    server = VirtuosoServer(args.timeout)
    server.listen()
    exit(0)