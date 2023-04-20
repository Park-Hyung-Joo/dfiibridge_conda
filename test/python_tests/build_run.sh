#!/usr/bin/env bash

set -e

SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )

export CC=`which gcc`
export CXX=`which g++`

BUILD_DIR="`pwd`/`uname -n`_python"

echo "Perform python unit tests in " $BUILD_DIR

mkdir -p $BUILD_DIR

cd ${SCRIPT_DIR}/../../

pytest -s -o junit_family=xunit1 --cov=dfiibridge --cov=dfiibridge_server --cov-report xml:$BUILD_DIR/coverage.xml -vvv --junitxml=$BUILD_DIR/test.xml $SCRIPT_DIR/
pylint --fail-under=7 --output=$BUILD_DIR/pylint.log -f parseable --reports=no dfiibridge dfiibridge_server
