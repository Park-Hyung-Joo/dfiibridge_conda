"""
This file implements loggers for the tests usage.
"""
import logging
import os

from DfiiBridgeCore import CoreSessionManager, LoggingCallback



LOGGER_NAME = "DFiiBridgePythonTests"

def init_file_logging(file_name = "logfile.log", truncate_file = False):
    """
    Initialize the logging framework for ths usage in the python tests. 
    All logging message are written to a file with the passed name. 
    """
    
    if file_name == None:
        csm = CoreSessionManager()
        file_name = os.path.join(csm.default_root_directory(), "logfile.log")

    if truncate_file:
        file_mode = 'w'
    else:
        file_mode = 'a'

    logger = logging.getLogger(LOGGER_NAME)
    logger.setLevel(logging.INFO)

    fh = logging.FileHandler(file_name, mode=file_mode)
    fh.setLevel(logging.INFO)
    formatter = logging.Formatter('%(asctime)s %(levelname)s %(threadName)s %(message)s', datefmt='%m.%d.%Y %I:%M:%S %p')
    fh.setFormatter(formatter)
    logger.addHandler(fh)

class SimpleFileLogger(LoggingCallback):
    """
    Simple implementation of the logging interface LoggingCallback
    """

    def __init__(self, log_level=logging.INFO):
        super().__init__()
        self.log_level = log_level

    def log(self, log_level, log_message):
        '''Log the passed message if it matches my log level
           The log levels are descending defined: CRITICAL > ERROR > WARING > INFO > DEBUG
        '''
        if log_level >= self.log_level:
            logging.getLogger(LOGGER_NAME).log(log_level, log_message)


class SimpleLogger(LoggingCallback):
    """
    Simple implementation of the logging interface LoggingCallback
    """

    def __init__(self, log_level=logging.INFO):
        super().__init__()
        self.log_level = log_level

    def log(self, log_level, log_message):
        '''Log the passed message if it matches my log level
           The log levels are descending defined: CRITICAL > ERROR > WARING > INFO > DEBUG
        '''
        if log_level >= self.log_level:
            logging.log(log_level, log_message)

