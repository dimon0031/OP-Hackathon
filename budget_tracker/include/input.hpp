#pragma once

#include "models.hpp"
#include <string>

// --- Validation & low-level parsing utilities (implement in src/input.cpp) ---

// TODO: Return true if every character in text is printable ASCII (32 <= unsigned char <= 126).
// Any non-ASCII character (Cyrillic, emojis, control chars) must return false.
bool isLatinPrintable(const std::string& text);

// TODO: Return a copy of text with leading and trailing spaces (' ') removed.
std::string trimSpaces(const std::string& text);

// TODO: Return a lowercase copy of ASCII text using std::tolower(static_cast<unsigned char>(c)).
std::string toLowerAscii(const std::string& text);

// TODO: Parse a non-negative integer from token without trailing garbage.
// Steps:
// 1. Check token is non-empty and every character is '0'..'9' (reject '+'/'-' signs and spaces).
// 2. Parse with std::stoi inside try/catch (std::out_of_range / std::invalid_argument).
// 3. Write result to outValue and return true.
bool parseStrictInt(const std::string& token, int& outValue);

// TODO: Parse Category case-insensitively ("food" / "FOOD" -> Category::FOOD, etc.).
// Reject non-Latin strings or unknown names (e.g. "dogs") by returning false.
bool parseCategory(const std::string& token, Category& outCategory);

// TODO: Parse a strictly positive Money amount (> 0.00) from token without using std::stringstream.
// Rules:
// 1. Check token is non-empty and contains only digits '0'..'9' and at most one '.'.
// 2. If no '.', parse whole hryvnias and set kopiyky = 0.
// 3. If '.' is present, split via find('.') and substr(): whole part must be non-empty,
//    fractional part must have length 1 or 2 (e.g. "120.5" -> 50 kopiyky, "99.50" -> 50 kopiyky).
// 4. Reject if total kopiyky <= 0 (e.g. "0", "0.00", "-10").
bool parseMoney(const std::string& token, Money& outMoney);

// --- Safe console input wrappers (implement in src/input.cpp) ---

// TODO: Print prompt (in English), read a full line with std::getline(std::cin, outLine).
// Handle EOF cleanly (if !std::cin, return false). Validate isLatinPrintable(outLine);
// if invalid characters are present, print an English error message and return false.
bool readLineFromConsole(const std::string& prompt, std::string& outLine);

// TODO: Loop until user enters a valid integer within [minVal, maxVal] (inclusive).
// Read line via readLineFromConsole, trimSpaces, parseStrictInt, and check range.
// Never use raw `std::cin >> intVar` so bad input cannot break the stream state.
// Return false only on EOF.
bool readIntInRange(const std::string& prompt, int minVal, int maxVal, int& outValue);

// TODO: Loop until user enters a valid strictly positive Money amount (> 0.00).
// Read line via readLineFromConsole, trimSpaces, and parseMoney. Return false only on EOF.
bool readPositiveMoney(const std::string& prompt, Money& outMoney);

// --- Menu 1 & Menu 2 input builders (implement in src/input.cpp) ---

// TODO (Menu 1): Interactively prompt the user in English for each field one by one:
// 1. Day (1..31) via readIntInRange
// 2. Category (FOOD, TRANSPORT, STUDY, FUN, OTHER) in a validation loop
// 3. Amount (> 0.00) via readPositiveMoney
// 4. Note (optional Latin text; empty line is allowed; non-Latin characters re-prompt)
// Populate outExpense and return true (false only on EOF).
bool readExpenseStepByStep(Expense& outExpense);

// TODO (Menu 2): Manually parse a single line "<day> <category> <amount> [note]"
// using ONLY std::string::find / find_first_not_of / substr (NO std::stringstream!).
// Steps:
// 1. Check isLatinPrintable(line). Skip leading spaces; if empty, set outError and return false.
// 2. Extract 1st space-delimited token -> validate day in [1..31]; on failure set clear English outError.
// 3. Extract 2nd space-delimited token -> validate Category; on failure set clear English outError.
// 4. Extract 3rd space-delimited token -> validate positive Money; on failure set clear English outError.
// 5. Everything after spaces following the 3rd token is `note` (may be empty "", may contain spaces).
// 6. Populate outExpense and return true.
bool parseExpenseLine(const std::string& line, Expense& outExpense, std::string& outError);