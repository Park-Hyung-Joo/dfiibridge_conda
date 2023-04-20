#!/usr/bin/env python3
"""
Python server that echoes the messages it gets back to the sender.
"""

import sys
import os
from argparse import ArgumentParser
import subprocess
import json
import logging

from dfiibridge_server.helpers import execute_inside_skill
from dfiibridge_core import CoreSessionManager, DfiiBridgeServer, RemoteCallback, LoggingCallback


LOGGER_NAME = "EchoLogger"
logger = logging.getLogger(LOGGER_NAME)


class EchoLoggingCallback(LoggingCallback):
    def __init__(self, file_name, file_mode, log_level=logging.INFO):
        super().__init__()

        self.logger = logger
        self.logger.setLevel(log_level)

        fh = logging.FileHandler(file_name, mode=file_mode)
        fh.setLevel(log_level)
        formatter = logging.Formatter('%(asctime)s %(levelname)s %(threadName)s %(message)s',
                                      datefmt='%m.%d.%Y %I:%M:%S %p')
        fh.setFormatter(formatter)
        self.logger.addHandler(fh)

    def log(self, log_level, log_message):
        self.logger.log(log_level, log_message)


class EchoCallback(RemoteCallback):

    def __init__(self):
        super().__init__()

    def callback(self, origin_client, args)->str:
        """When something comes in, just send it back to the sender.

        Args:
            origin_client (DfiiBridgeClient): Calling Client - Not used here
            args (list[str]): Only one entry with the message to echo

        Returns:
            str: Echoed string
        """
        if not args:
            return f"ERROR is not {len(args)} {args}"
        if len(args) != 1:
            return f"ERROR len not 1: {len(args)} {args}"

        return args[0]


class TestEchoServer:

    def __init__(self, session_root):
        """
        TestEchoServer
        """

        csm = CoreSessionManager()
        csm.set_root_directory(session_root)

        self.server = DfiiBridgeServer(csm, {
                "type": "echo_test"
            })

        # Register the skill callback handler
        self.callback = EchoCallback()
        self.server.register_function("echo_callback", self.callback)

        log_file_name = os.path.join(session_root, f"{self.server.get_hostname()}_{self.server.get_port()}.log")
        self.log = EchoLoggingCallback(log_file_name, "w", logging.DEBUG)

    def listen(self):
        """
        Start listening
        """
        try:
            self.server.listen() # blocking
        except Exception:
            pass


if __name__ == '__main__':

    argument_parser = ArgumentParser(sys.argv[0])
    argument_parser.add_argument('--session_root',
                                type=str,
                                default=None,
                                help='root directory to find the sessions')

    args = argument_parser.parse_args()

    server = TestEchoServer(args.session_root)
    server.listen()

    exit(0)
