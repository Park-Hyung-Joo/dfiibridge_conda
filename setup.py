#!/usr/bin/env python
# -*- coding:utf-8 -*-

"""Setup this SWIG library."""
from glob import glob
from pathlib import Path
import runpy
import os
import sys
import re
import tarfile
import shutil
import subprocess
from signal import pthread_kill
from urllib.request import urlopen
import shutil

from setuptools import Extension, setup
from setuptools.command.build_py import build_py
from setuptools.command.install import install

STD_EXT = Extension(
    name='_DfiiBridgeCore',
    swig_opts=['-c++', '-Iswig/include', '-threads'],
    sources=[
        'swig/src/DfiiBridgeServer.cpp',
        'swig/src/Channel.cpp',
        'swig/src/ChannelClient.cpp',
        'swig/src/ChannelServer.cpp',
        'swig/src/CoreSessionManager.cpp',
        'swig/src/DfiiBridgeClient.cpp',
        'swig/src/DfiiBridgeCore.cpp',
        'swig/src/Session.cpp',
        'swig/src/DfiiBridge.i'
    ],
    include_dirs=[
        'swig/include',
    ],
    extra_compile_args=['-std=c++17'],
    libraries = ['stdc++fs' ,'rt', 'pthread']
)



# Build extensions before python modules,
# or the generated SWIG python files will be missing.
class BuildPy(build_py):

    def setup_libzmq(self):
     
        libs_stdout = subprocess.run(["gcc", "-lzmq"], stderr=subprocess.PIPE).stderr

        if "cannot find -lzmq" in libs_stdout.decode():
            raise Exception("Libzmq is not present on your system. Please install it.")

        print("Libzmq is already installed. I'll link to it.")
        STD_EXT.libraries += ["zmq"]

    def setup_swig(self):
        stdout_swig_version = subprocess.check_output(["swig", "-version"])
        swig_version = re.findall(r"(\d+)\.(\d+)\.(\d+)", stdout_swig_version.decode())
        if swig_version:
            if swig_version[0][0]!="4":
                raise Exception(f"The swig version {swig_version} that is installed is too old")
                # we need a new version of swig!


    def run(self):
        self.setup_libzmq()
        self.setup_swig()	
        self.run_command('build_ext')
        super(build_py, self).run()


class PostInstallCommand(install):
    """
    We need to copy the SWIG generated python file DfiiBridgeCore.py in the installation directory.
    This file copy isn't done by the framework. Without this python script, none of our python classes
    are available.
    """

    def run(self):
        print(f"Copy the SWIG generated python file to {self.install_libbase}")
        install.run(self)
        shutil.copyfile("swig/src/DfiiBridgeCore.py", os.path.join(self.install_libbase, "DfiiBridgeCore.py"))

setup(
    ext_modules=[STD_EXT],
    cmdclass={'build_py': BuildPy , 'install': PostInstallCommand}
)
