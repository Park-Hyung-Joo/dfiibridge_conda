#pragma once

#include <string>

#include "globals.hpp"
#include "Session.hpp"

class CoreSessionManager
{
protected:
    std::string ROOT;
public:
    CoreSessionManager();
    CoreSessionManager(const std::string& root_path);

    static std::string default_root_directory();
    void set_root_directory(const std::string& path);
    std::string get_root_directory() const;

    void write_as_json(const Session& s);

    std::string get_session_file_path(const Session& s, bool check=false) const;
    std::string get_session_file_path(const std::string& hostname, int port, bool check=false) const;

    SessionVector find_sessions(bool connection_check=false) noexcept;
    SessionVector find_sessions(const UserDataMap& search_criteria, bool connection_check=false) noexcept;

    Session get_session(const std::string& path, bool connection_check=false);
    Session get_session(const std::string& hostname, int port, bool connection_check=false);

    bool contains(const Session& s) noexcept;
    bool contains(const std::string& hostname, int port) noexcept;

    bool ping_session(const Session& s) noexcept;
    bool ping_session(const std::string& hostname, int port) noexcept;

    bool delete_session_file(const Session& s) noexcept;
    bool delete_session_file(const std::string& hostname, int port) noexcept;
    bool delete_session_files(const SessionVector& sessions) noexcept;
};
