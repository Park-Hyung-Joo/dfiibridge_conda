from io import FileIO
import os
import uuid


class MockedProcess:
    """
    A subprocess mock that can simulate process output.
    Due to "select.select" expecting a file, this uses a temp file as output buffer.
    This object offers:
    - stdout (selectable, readlines)
    - poll (process exits with given exit code when output exhausted)
    NOTE: This only works in the session_maker context!
    """

    def __init__(self, temp_directory, out_buffer, exit_code):
        # put buffer into temp dir, which will be removed later
        # use a unique name to make it work with multiple objects
        buffer_file = os.path.join(temp_directory, f".stdout_buffer_{uuid.uuid4().hex}")

        # store in temp file, because we need a file for the select call (on the "user side")
        with open(buffer_file, "w") as tmpfile:
            tmpfile.write(out_buffer)
            tmpfile.flush()

        # read the temp file as stdout
        self.stdout = FileIO(buffer_file, "r")
        self.stdout_len = len(out_buffer)

        # poll return value
        self.exit_code = exit_code

    def poll(self):
        """
        Simulate poll, which returns notNone when the process exits.
        """
        if self.stdout.tell() != self.stdout_len:  # end of output not yet reached
            return None  # still running
        else:
            return self.exit_code  # returncode on exit


class CommandLineArgs:

    def __init__(self):
        pass

    def set(self, name, value):
        self.__setattr__(name, value)

    def rm(self, name):
        self.__delattr__(name)
