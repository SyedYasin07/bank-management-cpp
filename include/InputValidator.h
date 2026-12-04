#ifndef INPUT_VALIDATOR_H
#define INPUT_VALIDATOR_H

#include <cstdint>
#include <string>

class InputValidator {
public:
    static std::string trim(const std::string& text);
    static bool isNonEmpty(const std::string& text);
    static bool isValidPhone(const std::string& phone);
    static bool isValidEmail(const std::string& email);

    // Parses rupee strings like "150", "150.5", "150.75" into exact integer paise.
    static std::int64_t parseRupeesToPaise(const std::string& amountText);

    // Formats integer paise into a human-readable rupee string (e.g., "Rs. 150.75").
    static std::string formatPaise(std::int64_t paise);
};

#endif // INPUT_VALIDATOR_H
