#ifndef VALIDATION_HPP
#define VALIDATION_HPP

#include "Expense.hpp"
#include <string>
#include <cctype>

// Helper functions for string manipulation and validation

inline std::string trim(const std::string& str) {
    size_t first = 0;
    while (first < str.size() && (str[first] == ' ' || str[first] == '\t' || str[first] == '\r' || str[first] == '\n')) {
        ++first;
    }
    if (first == str.size()) {
        return "";
    }
    size_t last = str.size() - 1;
    while (last > first && (str[last] == ' ' || str[last] == '\t' || str[last] == '\r' || str[last] == '\n')) {
        --last;
    }
    return str.substr(first, last - first + 1);
}

inline std::string toUpper(const std::string& str) {
    std::string res = str;
    for (char& c : res) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return res;
}

inline std::string toLower(const std::string& str) {
    std::string res = str;
    for (char& c : res) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return res;
}

// Validate day of month (1 - 31)
inline bool validateDay(const std::string& rawDay, int& outDay, std::string& error) {
    std::string s = trim(rawDay);
    if (s.empty()) {
        error = "День не може бути порожнім. Введіть число від 1 до 31.";
        return false;
    }
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            error = "Некоректний формат дня: '" + rawDay + "'. День повинен бути цілим числом від 1 до 31.";
            return false;
        }
    }
    long val = 0;
    for (char c : s) {
        val = val * 10 + (c - '0');
        if (val > 1000) break; // Prevent overflow
    }
    if (val < 1 || val > 31) {
        error = "Неприпустимий день місяця: " + std::to_string(val) + ". Допустимий діапазон: від 1 до 31.";
        return false;
    }
    outDay = static_cast<int>(val);
    return true;
}

// Validate Category (FOOD, TRANSPORT, STUDY, FUN, OTHER) - case-insensitive
inline bool validateCategory(const std::string& rawCat, Category& outCat, std::string& error) {
    std::string cat = toUpper(trim(rawCat));
    if (cat.empty()) {
        error = "Категорія не може бути порожньою. Допустимі категорії: FOOD, TRANSPORT, STUDY, FUN, OTHER.";
        return false;
    }
    if (cat == "FOOD") {
        outCat = Category::FOOD;
        return true;
    } else if (cat == "TRANSPORT") {
        outCat = Category::TRANSPORT;
        return true;
    } else if (cat == "STUDY") {
        outCat = Category::STUDY;
        return true;
    } else if (cat == "FUN") {
        outCat = Category::FUN;
        return true;
    } else if (cat == "OTHER") {
        outCat = Category::OTHER;
        return true;
    }
    error = "Невідома категорія: '" + rawCat + "'. Допустимі категорії: FOOD, TRANSPORT, STUDY, FUN, OTHER.";
    return false;
}

// Validate Amount (> 0, non-negative, valid number)
inline bool validateAmount(const std::string& rawAmount, double& outAmount, std::string& error) {
    std::string s = trim(rawAmount);
    if (s.empty()) {
        error = "Сума не може бути порожньою.";
        return false;
    }
    if (s[0] == '-') {
        error = "Сума не може бути від’ємною: '" + rawAmount + "'. Сума повинна бути більшою за 0.";
        return false;
    }
    size_t start = 0;
    if (s[0] == '+') {
        start = 1;
        if (s.size() == 1) {
            error = "Некоректний формат суми: '" + rawAmount + "'.";
            return false;
        }
    }
    int dotCount = 0;
    int digitCount = 0;
    for (size_t i = start; i < s.size(); ++i) {
        char c = s[i];
        if (c == '.') {
            ++dotCount;
            if (dotCount > 1) {
                error = "Некоректний формат суми: '" + rawAmount + "' містить більше однієї десяткової крапки.";
                return false;
            }
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            ++digitCount;
        } else {
            error = "Некоректний символ у сумі: '" + std::string(1, c) + "'. Очікується додатне число.";
            return false;
        }
    }
    if (digitCount == 0) {
        error = "Некоректний формат суми: '" + rawAmount + "'. Відсутні цифри.";
        return false;
    }

    double val = 0.0;
    try {
        size_t idx = 0;
        val = std::stod(s, &idx);
        if (idx != s.size()) {
            error = "Некоректний формат суми: '" + rawAmount + "'.";
            return false;
        }
    } catch (...) {
        error = "Помилка при перетворенні суми: '" + rawAmount + "'.";
        return false;
    }

    if (val <= 0.0) {
        error = "Сума повинна бути більшою за 0. Введено: " + rawAmount + ".";
        return false;
    }
    outAmount = val;
    return true;
}

// Validate Note (Latin characters, spaces allowed, cannot be empty)
inline bool validateNote(const std::string& rawNote, std::string& outNote, std::string& error) {
    std::string s = trim(rawNote);
    if (s.empty()) {
        error = "Примітка не може бути порожньою.";
        return false;
    }
    bool hasAlphanumeric = false;
    for (unsigned char c : s) {
        // Printable ASCII only (range 32 to 126)
        if (c < 32 || c > 126) {
            error = "Примітка повинна бути записана латиницею (знайдено нелатинські або неприпустимі символи).";
            return false;
        }
        if (std::isalnum(c)) {
            hasAlphanumeric = true;
        }
    }
    if (!hasAlphanumeric) {
        error = "Примітка повинна містити хоча б один латинський символ або цифру.";
        return false;
    }
    outNote = s;
    return true;
}

// Manual parsing of single line: "day category amount note"
// NO stringstream used, only std::string::find and substr as strictly required!
inline bool parseExpenseLine(const std::string& line, Expense& outExpense, std::string& error) {
    size_t len = line.size();

    auto skipSpaces = [&](size_t p) -> size_t {
        while (p < len && (line[p] == ' ' || line[p] == '\t')) {
            ++p;
        }
        return p;
    };

    size_t pos = skipSpaces(0);
    if (pos >= len) {
        error = "Рядок порожній. Введіть дані у форматі: <день> <категорія> <сума> <примітка>.";
        return false;
    }

    // 1. Day
    size_t dayEnd = line.find_first_of(" \t", pos);
    if (dayEnd == std::string::npos) {
        error = "Недостатньо параметрів у рядку. Очікується формат: <день> <категорія> <сума> <примітка>.";
        return false;
    }
    std::string dayStr = line.substr(pos, dayEnd - pos);
    int day = 0;
    if (!validateDay(dayStr, day, error)) {
        return false;
    }

    // 2. Category
    pos = skipSpaces(dayEnd);
    if (pos >= len) {
        error = "Недостатньо параметрів у рядку: відсутні категорія, сума та примітка.";
        return false;
    }
    size_t catEnd = line.find_first_of(" \t", pos);
    if (catEnd == std::string::npos) {
        error = "Недостатньо параметрів у рядку: відсутні сума та примітка.";
        return false;
    }
    std::string catStr = line.substr(pos, catEnd - pos);
    Category category = Category::OTHER;
    if (!validateCategory(catStr, category, error)) {
        return false;
    }

    // 3. Amount
    pos = skipSpaces(catEnd);
    if (pos >= len) {
        error = "Недостатньо параметрів у рядку: відсутні сума та примітка.";
        return false;
    }
    size_t amountEnd = line.find_first_of(" \t", pos);
    if (amountEnd == std::string::npos) {
        error = "Недостатньо параметрів у рядку: відсутня примітка.";
        return false;
    }
    std::string amountStr = line.substr(pos, amountEnd - pos);
    double amount = 0.0;
    if (!validateAmount(amountStr, amount, error)) {
        return false;
    }

    // 4. Note (rest of the line)
    pos = skipSpaces(amountEnd);
    if (pos >= len) {
        error = "Відсутня примітка. Примітка є обов’язковим полем.";
        return false;
    }
    std::string rawNote = line.substr(pos);
    std::string note;
    if (!validateNote(rawNote, note, error)) {
        return false;
    }

    outExpense.day = day;
    outExpense.category = category;
    outExpense.amount = amount;
    outExpense.note = note;
    return true;
}

#endif // VALIDATION_HPP
