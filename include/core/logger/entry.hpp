#pragma once

#include "core/logger/severity.hpp"

#include <nlohmann/json.hpp>

#include <string>

namespace core::logger {

class Entry {
  public:
    Entry(core::logger::Severity severity, const char *file, const char *function, int line, std::string message);

    nlohmann::json get_json() const;
    std::string to_string() const;
    std::string to_console_string() const;

    core::logger::Severity severity() const;

  private:
    void to_json();

    core::logger::Severity m_severity;

    nlohmann::json m_json;

    std::string m_backgroundColour;
    std::string m_textColour;
    std::string m_file;
    std::string m_filename;
    std::string m_function;
    std::string m_message;
    std::string m_severityName;
    std::string m_date;
    std::string m_time;

    int m_line;
    int m_severityLevel;
};

} // namespace core::logger
