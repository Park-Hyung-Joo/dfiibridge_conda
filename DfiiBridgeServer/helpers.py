"""
This module provides functions to communicate between the server and virtuoso
"""

import io
import re
from sys import stdout, stdin, stderr
from select import select
from typing import Optional


def execute_inside_skill(data: str, timeout=None) -> str:
    """
    This combines send_to_skill and read_from_skill to prevent deadlocks.
    If only send_to_skill is used, the returned result from virtuoso will not be read.
    This can cause future commands to become offset by 1, each time a read is forgotten.
    """
    send_to_skill(data)
    return read_from_skill(timeout=timeout)


def send_to_skill(data: str) -> None:
    """
    The virtuoso side will execute everything printed to stdout by this process
    """
    stderr.write(">"+data)
    stderr.write("\n")
    stderr.flush()


def read_from_skill(timeout: Optional[float]) -> str:
    """
    The virtuoso side will print all results into stdin of this process
    """
    readable = data_ready(timeout)

    if readable:
        return stdin.readline()

    return 'failure <timeout>'


def data_ready(timeout: Optional[float]) -> bool:
    """
    Check if something can be read from stdin
    """
    readable, _, _ = select([stdin], [], [], timeout)

    return bool(readable)


def parse_input_message(input_str):
    """
    Decode the message coming from the SKILL dfiiBridgeClient.
    These messages are used when remote functions are called within SKILL.
    """
    # convert input string to buffer, for readline() function
    buf = io.StringIO(input_str)

    # read the origin hostname and port from buffer
    # and clean it up (remove \\n and \n and ")
    host_port = buf.readline().strip()
    host_port = re.sub(r"\\n|\n|\"", "", host_port)
    host_port = host_port.split(":")
    host, port = str(host_port[0]), int(host_port[1])

    # read the search_criteria in string form from buffer
    search_criteria_str = buf.readline().strip()
    search_criteria_str = re.sub(r"\\n|\n|\"", "", search_criteria_str)

    # read the function name from buffer
    # and clean it up (remove \\n and \n and ")
    funcname = buf.readline().strip()
    funcname = re.sub(r"\\n|\n|\"", "", funcname)

    # read all arguments, line by line, until end marker found
    arglist = []
    while True:
        argline = buf.readline().strip()
        if argline == "<<<<END>>>>":
            break
        arglist.append(argline)

    # return parsed arguments
    return host, port, search_criteria_str, funcname, arglist
