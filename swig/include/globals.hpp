#pragma once

#define DFIIBRIDGE_VERSION "0.4.0"
#define KEY_LENGTH 20
#define DFIIBRIDGE_HOST_NAME_MAX 40

#include <set>
#include <string>
#include <map>
#include <vector>

class Session;
class LoggingCallback;


using ExecResultVector = std::vector<std::string>;
using ExecArgumentVector = std::vector<std::string>;
using UserDataMap = std::map<std::string, std::string>;

using LoggingCallback_t = LoggingCallback*;
using LoggingCallbackList = std::set<LoggingCallback_t>;
using SessionVector = std::vector<Session>;