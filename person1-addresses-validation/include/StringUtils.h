#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <string>

// Small helper functions shared by the parsers and the console menu.
namespace StringUtils {

// Removes leading and trailing whitespace (spaces, tabs, new lines).
std::string trim(const std::string& text);

// True if the text is non-empty and contains only the characters 0-9.
bool isAllDigits(const std::string& text);

// Converts text to lower case (used for yes/no answers in the menu).
std::string toLower(std::string text);

}  // namespace StringUtils

#endif  // STRING_UTILS_H
