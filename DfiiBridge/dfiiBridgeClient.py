#! /opt/python/3.9/bin/python

"""
Handles the calls from SKILL:
- read origin, search_criteria, function and function arguments from stdin
- parse them and send them to each custom server that matches the criteria given

Stdin contains the following:
    srcHost:srcPort
    search_criteria
    function_name
    [arguments]\n * N
    <<<<END>>>>

"""

import io
import re
import sys
from DfiiBridgeCore import DfiiBridgeClient, Session, RemoteCallback
from DfiiBridge import Workspace
from DfiiBridgeServer.helpers import parse_input_message
from zmq import ZMQError



def skill_callback(func):
    """Decorator for RemoteCallbacks that can be called from skill

    This decorator does the translation of the arguments and the translation of the return type
    for you.

    Args:
        func (Callable): Function that looks like: def my_func(origin_ws:Workspace, args:list)->str

    Returns:
        RemoteCallback: Instance of the RemoteCallback
    """
    class DecoratorCallback(RemoteCallback):
        def callback(self, origin_client:DfiiBridgeClient, raw_args:list)->str:

            if not origin_client:
                raise Exception("No origin client found!")

            origin_session = origin_client.get_origin_session()

            if origin_session:
                origin_ws = Workspace(origin_session)

                func_args = []
                for arg in raw_args:
                    func_args.append( origin_ws._translator.decode(arg) )

                answ = func(origin_ws, func_args)
                return origin_ws._translator.encode(answ)

            raise Exception("No origin session found!")

    return DecoratorCallback()

def callback(func):
    """Decorator for RemoteCallbacks

    Args:
        func (Callable): Function that looks like: def my_func(origin_client:DfiiBridgeClient, raw_args:list)->str

    Returns:
        RemoteCallback: Instance of the RemoteCallback
    """
    class DecoratorCallback(RemoteCallback):
        def callback(self, origin_client:DfiiBridgeClient, raw_args:list)->str:
            return func(origin_client, raw_args)
    return DecoratorCallback()


if __name__ == '__main__':
    # read in all lines including the line break from stdin, until <END> marker hit
    all_input = ""

    while True:
        cur_line = sys.stdin.readline()
        all_input += cur_line
        if cur_line.strip() == "<<<<END>>>>":
            break

    # parse input from stdin
    origin_hostname, origin_port, search_criteria_str, function_name, raw_args = parse_input_message(all_input)

    # extract userdata search from search_criteria_str
    userdata = {}
    if search_criteria_str:
        for var in search_criteria_str.split(","):
            k,v = var.split("=")
            userdata[k] = v

    # find sessions for the criteria provided in the message
    client = DfiiBridgeClient()
    sessions = client.get_session_manager().find_sessions(userdata)

    # check if there is a session with these criteria available
    if not sessions:
        print(f"no sessions found for identifier '{search_criteria_str}'!")
        sys.exit(1)

    # fan out the request to all found sessions
    origin_session = client.get_session_manager().get_session(origin_hostname, int(origin_port), False)

    client.set_origin_session(origin_session)

    client.connect_to_endpoints( sessions )

    replies = client.execute(function_name, raw_args)

    for reply in replies:
        print(reply, file=sys.stderr) # give reponse for each client
