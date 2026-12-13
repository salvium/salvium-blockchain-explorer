#pragma once

#include <algorithm>
#include <cctype>
#include <string>

namespace myxmr
{
inline std::string
query_value_or(const crow::request& request,
               const char* name,
               const char* fallback)
{
    const char* value = request.url_params.get(name);
    return value && *value ? value : fallback;
}

inline std::string
decimal_query_value_or(const crow::request& request,
                       const char* name,
                       const char* fallback)
{
    const std::string value = query_value_or(request, name, fallback);
    if (value.empty()
        || !std::all_of(value.begin(), value.end(), [](unsigned char character) {
               return std::isdigit(character) != 0;
           }))
    {
        return fallback;
    }
    return value;
}

inline std::string
word_query_value_or(const crow::request& request,
                    const char* name,
                    const char* fallback)
{
    const std::string value = query_value_or(request, name, fallback);
    if (value.empty()
        || !std::all_of(value.begin(), value.end(), [](unsigned char character) {
               return std::isalnum(character) != 0 || character == '_';
           }))
    {
        return fallback;
    }
    return value;
}
}
