#!/usr/bin/env bash
# Needs the python installation configured!
# So call it from tox. This is the simplest.

set -e

SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )

export CC=`which gcc`
export CXX=`which g++`

BUILD_DIR="`pwd`/`uname -n`_perl"

echo "Perform perl unit tests in " $BUILD_DIR

mkdir -p $BUILD_DIR
cd $BUILD_DIR
cmake $SCRIPT_DIR/../../languages/perl/
make -j4

export PERL5LIB=$BUILD_DIR
export PERL_TESTS=$SCRIPT_DIR

prove --formatter TAP::Formatter::JUnit -v -I $BUILD_DIR/ $SCRIPT_DIR/*t > perl_test.xml


