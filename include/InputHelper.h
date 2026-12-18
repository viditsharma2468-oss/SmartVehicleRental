#ifndef INPUT_HELPER_H
#define INPUT_HELPER_H

#include <string>
#include <vector>

namespace InputHelper {
    std::string trim(const std::string& text);
    std::string toLower(std::string text);
    std::vector<std::string> splitPipe(const std::string& line);

    int readInt(const std::string& prompt, int minVal, int maxVal);
    double readDouble(const std::string& prompt, double minVal, double maxVal);
    std::string readNonEmptyLine(const std::string& prompt, size_t minLen = 1, size_t maxLen = 80);
    std::string readPhone(const std::string& prompt);
    bool readYesNo(const std::string& prompt);
}

#endif // INPUT_HELPER_H
