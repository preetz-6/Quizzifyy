#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <algorithm>
#include <cctype>

namespace Utils {
    // Trim whitespace from beginning and end of string
    inline std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";
        size_t last = str.find_last_not_of(" \t\r\n");
        return str.substr(first, (last - first + 1));
    }

    // Convert string to uppercase
    inline std::string toUpper(std::string str) {
        std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
            return std::toupper(c);
        });
        return str;
    }

    // Escape special characters for shell arguments or JSON safety if needed
    // Simple escaper that doubles quotes for batch, or replaces quotes to keep simple.
    inline std::string escapeQuotesForWindowsCmd(const std::string& str) {
        std::string result = "";
        for (char c : str) {
            if (c == '"') {
                // In windows cmd with curl inside system/popen, we sometimes need double escape.
                // We can escape quotes as \". Let's do \"
                result += "\\\"";
            } else if (c == '\n') {
                result += " ";
            } else if (c == '\r') {
                // skip
            } else if (c == '\\') {
                result += "\\\\";
            } else {
                result += c;
            }
        }
        return result;
    }
}

#endif // UTILS_H
