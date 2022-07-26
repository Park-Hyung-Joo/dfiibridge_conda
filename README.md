# DfiiBridge

ATTENTION: This is an alpha version. Any feedback is welcome.

This tool provides a Python based server that enables you to connect to your Virtuoso sessions and control it remotely using SKILL and Python commands.
It is based on the public SKILL bridge (https://github.com/unihd-cag/skillbridge).
But there has been some major changes:

- Authentication added
- Improved session management (multiple hosts, search and filtering options)
- Keep Cadence camel case naming
- Introduced c++ SWIG to support other languages than Python (currently only Python is compiled)
- Improved logging
- Added reverse communication channel (calling Python methods from Skill) (will be added soon)

## Installation

Prerequisits:

- cmake 3.14 
- gcc >=10.3

To run the component tests, just call:
```
tox
```
All tests in the subdirectory test are executed and must pass.

Verify that the DfiiBridge is installed:
```
pip list | grep DfiiBridge
```

You can verify your installation when you execute the following python commands:open the python interpreter and 
```
python -c "import DfiiBridgeCore; csm = DfiiBridgeCore.CoreSessionManager(); print(csm.get_root_directory())"
```
Should get an output like this
```
/home/user/.dfiiBridge
```

## Getting started

To start a Virtuoso session and get the workspace object call the following:

``` python
from DfiiBridge import VirtuosoSessionManager

vm = VirtuosoSessionManager()
ws = vm.create_virtuoso_workspace()
ws.skill.println("Hello World")
```

Virtuoso should come up, the server should be started via the `-replay` option and a Workspace instance is returned.
