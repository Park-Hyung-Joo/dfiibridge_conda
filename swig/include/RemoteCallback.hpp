#pragma once

#include "globals.hpp"

class DfiiBridgeClient;

/**
 Functor for executing remote callback. We can not use function pointers
 here since it is not allowed by SWIG.
**/
class RemoteCallback
{
public:
    virtual std::string callback(DfiiBridgeClient* ws, ExecArgumentVector args) = 0;
    virtual ~RemoteCallback(){};
};
