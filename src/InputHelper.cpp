#include "InputHelper.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>

namespace InputHelper {

std::string trim(const std::string& text) {
    size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(start, end - start);
}

std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return text;
}

std::vector<std::string> splitPipe(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, '|')) {
        parts.push_back(trim(item));
    }
    if (!line.empty() && line.back() == '|') {
        parts.emplace_back("");
    }
    return parts;
}

int readInt(const std::string& prompt, int minVal, int maxVal) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return minVal;
        }
        line = trim(line);
        if (line.empty()) {
            std::cout << "  [Error] Input cannot be empty. Enter a whole number ("
                      << minVal << " - " << maxVal << ").\n";
            continue;
        }

        std::stringstream ss(line);
        int value = 0;
        char extra = '\0';
        if ((ss >> value) && !(ss >> extra)) {
            if (value >= minVal && value <= maxVal) {
                return value;
            }
            std::cout << "  [Error] Value must be between " << minVal << " and " << maxVal << ".\n";
        } else {
            std::cout << "  [Error] Invalid number. Please enter a valid integer.\n";
        }
    }
}

double readDouble(const std::string& prompt, double minVal, double maxVal) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return minVal;
        }
        line = trim(line);
        if (line.empty()) {
            std::cout << "  [Error] Input cannot be empty. Enter a valid amount.\n";
            continue;
        }

        std::stringstream ss(line);
        double value = 0.0;
        char extra = '\0';
        if ((ss >> value) && !(ss >> extra)) {
            if (value >= minVal && value <= maxVal) {
                return value;
            }
            std::cout << "  [Error] Value must be between " << minVal << " and " << maxVal << ".\n";
        } else {
            std::cout << "  [Error] Invalid decimal number.\n";
        }
    }
}

std::string readNonEmptyLine(const std::string& prompt, size_t minLen, size_t maxLen) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return "";
        }
        line = trim(line);
        if (line.size() < minLen || line.size() > maxLen) {
            std::cout << "  [Error] Length must be between " << minLen << " and "
                      << maxLen << " characters.\n";
            continue;
        }
        if (line.find('|') != std::string::npos) {
            std::cout << "  [Error] The '|' character is reserved and cannot be used.\n";
            continue;
        }
        return line;
    }
}

std::string readPhone(const std::string& prompt) {
    while (true) {
        std::string raw = readNonEmptyLine(prompt, 10, 16);
        if (raw.empty()) {
            return "";
        }
        size_t idx = 0;
        if (raw[0] == '+') {
            idx = 1;
        }
        int digits = 0;
        bool valid = true;
        for (; idx < raw.size(); ++idx) {
            unsigned char ch = static_cast<unsigned char>(raw[idx]);
            if (std::isdigit(ch)) {
                ++digits;
            } else if (ch != ' ' && ch != '-') {
                valid = false;
                break;
            }
        }
        if (valid && digits >= 10 && digits <= 15) {
            std::string normalized;
            if (raw[0] == '+') normalized.push_back('+');
            for (char ch : raw) {
                if (std::isdigit(static_cast<unsigned char>(ch))) {
                    normalized.push_back(ch);
                }
            }
            return normalized;
        }
        std::cout << "  [Error] Enter a valid phone number (10 to 15 digits, optional '+').\n";
    }
}

bool readYesNo(const std::string& prompt) {
    while (true) {
        std::string ans = toLower(readNonEmptyLine(prompt + " (y/n): ", 1, 5));
        if (ans == "y" || ans == "yes") return true;
        if (ans == "n" || ans == "no") return false;
        std::cout << "  [Error] Please answer 'y' or 'n'.\n";
    }
}

} // namespace InputHelper
