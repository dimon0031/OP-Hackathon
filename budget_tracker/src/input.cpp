#include "input.hpp"

#include <cctype>
#include <climits>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

bool isAllDigits(const std::string& str) {
    if (str.empty()) {
        return false;
    }
    for (std::size_t i = 0; i < str.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(str[i]);
        if (ch < '0' || ch > '9') {
            return false;
        }
    }
    return true;
}

} // namespace

// --- Validation & low-level parsing utilities ---

bool isLatinPrintable(const std::string& text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(text[i]);
        if (ch < 32 || ch > 126) {
            return false;
        }
    }
    return true;
}

std::string trimSpaces(const std::string& text) {
    const std::size_t first = text.find_first_not_of(' ');
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = text.find_last_not_of(' ');
    return text.substr(first, last - first + 1);
}

std::string toLowerAscii(const std::string& text) {
    std::string result = text;
    for (std::size_t i = 0; i < result.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(result[i]);
        result[i] = static_cast<char>(std::tolower(ch));
    }
    return result;
}

bool parseStrictInt(const std::string& token, int& outValue) {
    if (!isAllDigits(token)) {
        return false;
    }

    try {
        std::size_t processed = 0;
        const int parsed = std::stoi(token, &processed);
        if (processed != token.size()) {
            return false;
        }
        outValue = parsed;
        return true;
    } catch (const std::invalid_argument&) {
        return false;
    } catch (const std::out_of_range&) {
        return false;
    }
}

bool parseCategory(const std::string& token, Category& outCategory) {
    if (token.empty() || !isLatinPrintable(token)) {
        return false;
    }

    const std::string lower = toLowerAscii(token);
    if (lower == "food") {
        outCategory = Category::FOOD;
        return true;
    }
    if (lower == "transport") {
        outCategory = Category::TRANSPORT;
        return true;
    }
    if (lower == "study") {
        outCategory = Category::STUDY;
        return true;
    }
    if (lower == "fun") {
        outCategory = Category::FUN;
        return true;
    }
    if (lower == "other") {
        outCategory = Category::OTHER;
        return true;
    }
    return false;
}

bool parseMoney(const std::string& token, Money& outMoney) {
    if (token.empty() || !isLatinPrintable(token)) {
        return false;
    }

    const std::size_t dotPos = token.find('.');
    long long hryvnias = 0;
    int kopiyky = 0;

    if (dotPos == std::string::npos) {
        if (!isAllDigits(token)) {
            return false;
        }
        try {
            std::size_t processed = 0;
            hryvnias = std::stoll(token, &processed);
            if (processed != token.size()) {
                return false;
            }
        } catch (const std::invalid_argument&) {
            return false;
        } catch (const std::out_of_range&) {
            return false;
        }
    } else {
        // Reject multiple decimal dots
        if (token.find('.', dotPos + 1) != std::string::npos) {
            return false;
        }

        const std::string wholePart = token.substr(0, dotPos);
        const std::string fracPart = token.substr(dotPos + 1);

        if (!isAllDigits(wholePart) || !isAllDigits(fracPart)) {
            return false;
        }
        if (fracPart.size() != 1 && fracPart.size() != 2) {
            return false;
        }

        try {
            std::size_t processedWhole = 0;
            hryvnias = std::stoll(wholePart, &processedWhole);
            if (processedWhole != wholePart.size()) {
                return false;
            }

            std::size_t processedFrac = 0;
            kopiyky = std::stoi(fracPart, &processedFrac);
            if (processedFrac != fracPart.size()) {
                return false;
            }
            if (fracPart.size() == 1) {
                kopiyky *= 10;
            }
        } catch (const std::invalid_argument&) {
            return false;
        } catch (const std::out_of_range&) {
            return false;
        }
    }

    if (hryvnias > (LLONG_MAX - static_cast<long long>(kopiyky)) / 100LL) {
        return false;
    }

    const long long totalKop = hryvnias * 100LL + static_cast<long long>(kopiyky);
    if (totalKop <= 0) {
        return false;
    }

    outMoney = fromKopiyky(totalKop);
    return true;
}

// --- Safe console input wrappers ---

bool readLineFromConsole(const std::string& prompt, std::string& outLine) {
    std::cout << prompt;
    if (!std::getline(std::cin, outLine)) {
        return false;
    }

    if (!isLatinPrintable(outLine)) {
        std::cout << "Error: only printable Latin ASCII characters are allowed.\n";
        return false;
    }

    return true;
}

bool readIntInRange(const std::string& prompt, int minVal, int maxVal, int& outValue) {
    while (true) {
        std::string line;
        if (!readLineFromConsole(prompt, line)) {
            if (!std::cin) {
                return false;
            }
            continue;
        }

        const std::string trimmed = trimSpaces(line);
        int parsed = 0;
        if (!parseStrictInt(trimmed, parsed) || parsed < minVal || parsed > maxVal) {
            std::cout << "Error: enter an integer between " << minVal << " and " << maxVal << ".\n";
            continue;
        }

        outValue = parsed;
        return true;
    }
}

bool readPositiveMoney(const std::string& prompt, Money& outMoney) {
    while (true) {
        std::string line;
        if (!readLineFromConsole(prompt, line)) {
            if (!std::cin) {
                return false;
            }
            continue;
        }

        const std::string trimmed = trimSpaces(line);
        Money parsed{};
        if (!parseMoney(trimmed, parsed)) {
            std::cout << "Error: enter a positive amount (e.g. 120.50).\n";
            continue;
        }

        outMoney = parsed;
        return true;
    }
}

// --- Menu 1 & Menu 2 input builders ---

bool readExpenseStepByStep(Expense& outExpense) {
    int day = 0;
    if (!readIntInRange("Enter day (1-31): ", 1, 31, day)) {
        return false;
    }

    Category category = Category::OTHER;
    while (true) {
        std::string catLine;
        if (!readLineFromConsole("Enter category (FOOD, TRANSPORT, STUDY, FUN, OTHER): ", catLine)) {
            if (!std::cin) {
                return false;
            }
            continue;
        }

        const std::string trimmed = trimSpaces(catLine);
        if (!parseCategory(trimmed, category)) {
            std::cout << "Error: unknown category. Allowed: FOOD, TRANSPORT, STUDY, FUN, OTHER.\n";
            continue;
        }
        break;
    }

    Money amount{};
    if (!readPositiveMoney("Enter amount: ", amount)) {
        return false;
    }

    std::string note;
    while (true) {
        std::string noteLine;
        if (!readLineFromConsole("Enter note (optional, Latin only): ", noteLine)) {
            if (!std::cin) {
                return false;
            }
            continue;
        }
        note = trimSpaces(noteLine);
        break;
    }

    outExpense.day = day;
    outExpense.category = category;
    outExpense.amount = amount;
    outExpense.note = note;
    return true;
}

bool parseExpenseLine(const std::string& line, Expense& outExpense, std::string& outError) {
    if (!isLatinPrintable(line)) {
        outError = "Only printable Latin ASCII characters are allowed.";
        return false;
    }

    std::size_t pos = line.find_first_not_of(' ');
    if (pos == std::string::npos) {
        outError = "Input line cannot be empty.";
        return false;
    }

    // 1. Parse day token
    std::size_t spacePos = line.find(' ', pos);
    const std::string dayToken = (spacePos == std::string::npos)
        ? line.substr(pos)
        : line.substr(pos, spacePos - pos);

    int day = 0;
    if (!parseStrictInt(dayToken, day) || day < 1 || day > 31) {
        outError = "Invalid day '" + dayToken + "'. Day must be between 1 and 31.";
        return false;
    }

    // 2. Parse category token
    if (spacePos == std::string::npos) {
        outError = "Missing category and amount. Format: <day> <category> <amount> [note].";
        return false;
    }
    pos = line.find_first_not_of(' ', spacePos);
    if (pos == std::string::npos) {
        outError = "Missing category and amount. Format: <day> <category> <amount> [note].";
        return false;
    }

    spacePos = line.find(' ', pos);
    const std::string catToken = (spacePos == std::string::npos)
        ? line.substr(pos)
        : line.substr(pos, spacePos - pos);

    Category category = Category::OTHER;
    if (!parseCategory(catToken, category)) {
        outError = "Unknown category '" + catToken + "'. Allowed: FOOD, TRANSPORT, STUDY, FUN, OTHER.";
        return false;
    }

    // 3. Parse amount token
    if (spacePos == std::string::npos) {
        outError = "Missing amount. Format: <day> <category> <amount> [note].";
        return false;
    }
    pos = line.find_first_not_of(' ', spacePos);
    if (pos == std::string::npos) {
        outError = "Missing amount. Format: <day> <category> <amount> [note].";
        return false;
    }

    spacePos = line.find(' ', pos);
    const std::string amountToken = (spacePos == std::string::npos)
        ? line.substr(pos)
        : line.substr(pos, spacePos - pos);

    Money amount{};
    if (!parseMoney(amountToken, amount)) {
        outError = "Invalid amount '" + amountToken + "'. Amount must be a positive number.";
        return false;
    }

    // 4. Remainder of line after spaces is the note (may be empty)
    std::string note;
    if (spacePos != std::string::npos) {
        const std::size_t noteStart = line.find_first_not_of(' ', spacePos);
        if (noteStart != std::string::npos) {
            note = trimSpaces(line.substr(noteStart));
        }
    }

    outExpense.day = day;
    outExpense.category = category;
    outExpense.amount = amount;
    outExpense.note = note;
    return true;
}