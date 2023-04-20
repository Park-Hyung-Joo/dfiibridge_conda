#!/usr/bin/env bash

set -e

SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )

cd $SCRIPT_DIR

# The environment variable for the output directories are set in the tox.ini file.
# If not we set theses variables to the local directories instead.
# Sphinx moves into the source directories when the file setup.py is excuted.
# To prevent issues with path and file names, we use the absolute names!
export DOXYGEN_OUTPUT_DIR="${DOXYGEN_OUTPUT_DIR:-${SCRIPT_DIR}/output_doxygen}"
export SPHINX_OUTPUT_DIR="${SPHINX_OUTPUT_DIR:-${SCRIPT_DIR}/output_sphinx}"

# clean the output directories to get an fresh environment
rm -rf ${SPHINX_OUTPUT_DIR} ${DOXYGEN_OUTPUT_DIR}

echo "doxygen output " ${DOXYGEN_OUTPUT_DIR}
echo "sphinx output  " ${SPHINX_OUTPUT_DIR}

doxygen doxygen.conf

# Recreate the Python API if new classes or packages are added
# sphinx-apidoc -f -o source/ --tocfile index_dfiibridge ../dfiibridge
# sphinx-apidoc -f -o source/ --tocfile index_dfiibridge_server ../dfiibridge_server
sphinx-build -M html "source" ${SPHINX_OUTPUT_DIR}
