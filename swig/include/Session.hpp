#pragma once

#include <string>

#include <nlohmann/json.hpp>

#include "globals.hpp"

class Session
{
public:
    int port;
    std::string hostname;
    std::string key;
    std::string version;
    UserDataMap userdata;
    bool valid;

public:
    Session();
    Session(bool invalid);
    Session(const nlohmann::json& json);
    Session(const std::string& hostname,
            int port,
            const std::string& key,
            const std::string& version=DFIIBRIDGE_VERSION,
            UserDataMap userdata={});

    bool is_valid() const {return valid;};

    bool operator==(const Session& rhs) const;
    bool operator!=(const Session& rhs) const;

    static Session from_string(const std::string& json);

    nlohmann::json get_json() const;
    void set_userdata(const UserDataMap& userdata);
    void set_userdata(const nlohmann::json& userdata);
};
