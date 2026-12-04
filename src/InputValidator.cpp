#include "InputValidator.h"

#include <cctype>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

std::string InputValidator::trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }

    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }

    return text.substr(start, end - start);
}

bool InputValidator::isNonEmpty(const std::string& text) {
    return !trim(text).empty();
}

bool InputValidator::isValidPhone(const std::string& phone) {
    std::string cleaned = trim(phone);
    if (cleaned.empty()) {
        return false;
    }

    std::size_t index = 0;
    if (cleaned[0] == '+') {
        index = 1;
    }

    std::size_t digitCount = 0;
    for (; index < cleaned.size(); ++index) {
        if (!std::isdigit(static_cast<unsigned char>(cleaned[index]))) {
            return false;
        }
        ++digitCount;
    }

    return digitCount >= 10 && digitCount <= 15;
}

bool InputValidator::isValidEmail(const std::string& email) {
    std::string cleaned = trim(email);
    if (cleaned.empty()) {
        return false;
    }

    for (char ch : cleaned) {
        if (std::isspace(static_cast<unsigned char>(ch))) {
            return false;
        }
    }

    std::size_t atPos = cleaned.find('@');
    if (atPos == std::string::npos || atPos == 0) {
        return false;
    }

    if (cleaned.find('@', atPos + 1) != std::string::npos) {
        return false;
    }

    std::size_t dotPos = cleaned.find('.', atPos + 1);
    return dotPos != std::string::npos && dotPos > atPos + 1 && dotPos + 1 < cleaned.size();
}

std::int64_t InputValidator::parseRupeesToPaise(const std::string& amountText) {
    std::string cleaned = trim(amountText);
    if (cleaned.empty()) {
        throw std::invalid_argument("Amount cannot be empty");
    }

    std::size_t dotPos = cleaned.find('.');
    std::string rupeePart = (dotPos == std::string::npos) ? cleaned : cleaned.substr(0, dotPos);
    std::string paisePart = (dotPos == std::string::npos) ? "" : cleaned.substr(dotPos + 1);

    if (rupeePart.empty()) {
        throw std::invalid_argument("Missing rupee digits before decimal point");
    }

    if (dotPos != std::string::npos && paisePart.empty()) {
        throw std::invalid_argument("Missing digits after decimal point");
    }

    if (paisePart.size() > 2) {
        throw std::invalid_argument("At most 2 decimal places are allowed");
    }

    for (char ch : rupeePart) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) {
            throw std::invalid_argument("Invalid character in rupee amount");
        }
    }

    for (char ch : paisePart) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) {
            throw std::invalid_argument("Invalid character in paise amount");
        }
    }

    std::int64_t rupees = std::stoll(rupeePart);
    std::int64_t paise = 0;
    if (paisePart.size() == 1) {
        paise = (paisePart[0] - '0') * 10;
    } else if (paisePart.size() == 2) {
        paise = std::stoll(paisePart);
    }

    if (rupees > (std::numeric_limits<std::int64_t>::max() - paise) / 100) {
        throw std::invalid_argument("Amount is too large");
    }

    return rupees * 100 + paise;
}

std::string InputValidator::formatPaise(std::int64_t paise) {
    bool isNegative = paise < 0;
    std::int64_t absPaise = isNegative ? -paise : paise;

    std::int64_t rupees = absPaise / 100;
    std::int64_t remPaise = absPaise % 100;

    std::ostringstream oss;
    if (isNegative) {
        oss << "-";
    }
    oss << "Rs. " << rupees << "." << std::setw(2) << std::setfill('0') << remPaise;
    return oss.str();
}
