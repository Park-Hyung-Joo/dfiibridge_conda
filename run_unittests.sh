#!/usr/bin/bash

export CC=`which gcc`
export CXX=`which g++`

BUILD_DIR=build

if [ ! -z "$1" ]; then
    BUILD_DIR=${BUILD_DIR}_$1
fi

echo "Build C++ unit tests in " $BUILD_DIR

mkdir -p $BUILD_DIR
cd $BUILD_DIR
cmake ..
make -j4

UNIT_TEST=test/cpp_tests/DfiiBridgeCore_test
if [ -z $UNIT_TEST ]; then
    echo "$UNIT_TEST does not exist."
    exit 1
fi

$UNIT_TEST
