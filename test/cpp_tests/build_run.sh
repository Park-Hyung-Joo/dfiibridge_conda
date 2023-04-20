#!/usr/bin/env bash

set -e

SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )

export CC=`which gcc`
export CXX=`which g++`

BUILD_DIR="`pwd`/`uname -n`_cpp"

echo "Build C++ unit tests in " $BUILD_DIR

mkdir -p $BUILD_DIR
cd $BUILD_DIR
cmake $SCRIPT_DIR
make -j4

pwd

UNIT_TEST=DfiiBridgeCore_test
if [ -z $UNIT_TEST ]; then
    echo "$UNIT_TEST does not exist."
    exit 1
fi
./$UNIT_TEST --gtest_color=yes
