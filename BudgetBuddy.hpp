#ifndef BUDGET_BUDDY_HPP
#define BUDGET_BUDDY_HPP

#include "DynamicArray.hpp"
#include "ActionStack.hpp"
#include "Expense.hpp"
#include "Validation.hpp"
#include "Colors.hpp"
#include <iostream>
#include <iomanip>
#include <string>
#include <cstdio>

// Recursive function to calculate the sum of expenses in the period [startDay, endDay] inclusive.
// Adheres strictly to the requirement: "Хоча б одна функція рекурсивна (наприклад, сума за період)."
inline double calculatePeriodSumRecursive(const DynamicArray<Expense>& arr, int startDay, int endDay, size_t index = 0) {
    if (index >= arr.size()) {
        return 0.0;
    }
    double current = 0.0;
    if (arr[index].day >= startDay && arr[index].day <= endDay) {
        current = arr[index].amount;
    }
    return current + calculatePeriodSumRecursive(arr, startDay, endDay, index + 1);
}

class BudgetBuddy {
private:
    DynamicArray<Expense> expenses_;
    ActionStack history_;
    double monthlyBudgetLimit_{-1.0}; // -1 indicates limit has not been set yet

    static std::string readInput(const std::string& prompt) {
        std::cout << Color::BRIGHT_CYAN << Color::BOLD << prompt << Color::RESET;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return "";
        }
        return line;
    }

    double calculateTotalExpenses() const {
        double total = 0.0;
        for (size_t i = 0; i < expenses_.size(); ++i) {
            total += expenses_[i].amount;
        }
        return total;
    }

    static void printSuccess(const std::string& msg) {
        std::cout << Color::BRIGHT_GREEN << Color::BOLD << "  [✔ УСПІХ] " << Color::RESET 
                  << Color::GREEN << msg << Color::RESET << "\n";
    }

    static void printError(const std::string& msg) {
        std::cout << Color::BRIGHT_RED << Color::BOLD << "  [✖ ПОМИЛКА] " << Color::RESET 
                  << Color::RED << msg << Color::RESET << "\n";
    }

    static void printInfo(const std::string& msg) {
        std::cout << Color::BRIGHT_CYAN << Color::BOLD << "  [ℹ ІНФО] " << Color::RESET 
                  << Color::CYAN << msg << Color::RESET << "\n";
    }

    static size_t utf8DisplayWidth(const std::string& s) {
        size_t width = 0;
        for (size_t i = 0; i < s.size();) {
            unsigned char c = static_cast<unsigned char>(s[i]);
            if (c < 0x80) {
                ++width;
                ++i;
            } else if ((c & 0xE0) == 0xC0) {
                ++width;
                i += 2;
            } else if ((c & 0xF0) == 0xE0) {
                ++width;
                i += 3;
            } else if ((c & 0xF8) == 0xF0) {
                // 4-byte UTF-8 (most emojis render as 2 columns in terminals)
                width += 2;
                i += 4;
            } else {
                ++i;
            }
        }
        return width;
    }

    static std::string padRightUtf8(const std::string& s, size_t targetWidth) {
        size_t w = utf8DisplayWidth(s);
        if (w >= targetWidth) return s;
        return s + std::string(targetWidth - w, ' ');
    }

    static std::string padLeftUtf8(const std::string& s, size_t targetWidth) {
        size_t w = utf8DisplayWidth(s);
        if (w >= targetWidth) return s;
        return std::string(targetWidth - w, ' ') + s;
    }

    static std::string repeatStr(const std::string& s, size_t count) {
        std::string res;
        res.reserve(s.size() * count);
        for (size_t i = 0; i < count; ++i) res += s;
        return res;
    }

    static std::string formatMoney(double val) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.2f", val);
        return std::string(buf);
    }

    static void printSectionHeader(const std::string& title) {
        constexpr size_t innerWidth = 83;
        std::string prefix = "┌─── " + title + " ";
        size_t prefixW = utf8DisplayWidth(prefix);
        size_t dashes = (innerWidth + 1 > prefixW) ? (innerWidth + 1 - prefixW) : 1;
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN
                  << prefix << repeatStr("─", dashes) << "┐\n" << Color::RESET;
    }

    static void printHeaderBanner() {
        std::cout << Color::BRIGHT_BLUE << Color::BOLD;
        std::cout << "\n╔═══════════════════════════════════════════════════════════════════════════════════╗\n";
        std::cout << "║" << Color::BRIGHT_YELLOW << "                           💰 BUDGET BUDDY v1.0 💰                                 " << Color::BRIGHT_BLUE << "║\n";
        std::cout << "║" << Color::BRIGHT_WHITE  << "                 Персональна консольна система обліку витрат                       " << Color::BRIGHT_BLUE << "║\n";
        std::cout << "╚═══════════════════════════════════════════════════════════════════════════════════╝\n";
        std::cout << Color::RESET;
    }

    void printStatusBar() const {
        constexpr size_t innerWidth = 83;
        double total = calculateTotalExpenses();

        std::string topTitle = "┌─── ";
        std::string label = "СТАН БЮДЖЕТУ";
        size_t topUsed = utf8DisplayWidth(topTitle) + utf8DisplayWidth(label) + 1;
        size_t topDashes = (innerWidth + 1 > topUsed) ? (innerWidth + 1 - topUsed) : 1;

        std::cout << Color::BRIGHT_BLUE << topTitle
                  << Color::BOLD << Color::BRIGHT_WHITE << label << Color::RESET
                  << Color::BRIGHT_BLUE << " " << repeatStr("─", topDashes) << "┐\n";

        std::string countStr = std::to_string(expenses_.size());
        if (countStr.size() < 3) countStr = std::string(3 - countStr.size(), ' ') + countStr;

        std::string spentStr = formatMoney(total);
        if (spentStr.size() < 8) spentStr = std::string(8 - spentStr.size(), ' ') + spentStr;

        std::string plainContent = " Записів: " + countStr
                                 + " │ Витрачено: " + spentStr + " грн │ ";

        std::cout << "│" << Color::RESET
                  << Color::DIM << " Записів: " << Color::RESET << Color::BOLD << countStr << Color::RESET
                  << Color::BRIGHT_BLUE << " │ " << Color::RESET
                  << Color::DIM << "Витрачено: " << Color::RESET << Color::BOLD << Color::BRIGHT_YELLOW << spentStr << " грн" << Color::RESET
                  << Color::BRIGHT_BLUE << " │ " << Color::RESET;

        if (monthlyBudgetLimit_ >= 0.0) {
            std::string limitStr = formatMoney(monthlyBudgetLimit_);
            plainContent += "Ліміт: " + limitStr + " │ ";
            std::cout << Color::DIM << "Ліміт: " << Color::RESET << Color::BOLD << limitStr << Color::RESET
                      << Color::BRIGHT_BLUE << " │ " << Color::RESET;
            if (total > monthlyBudgetLimit_) {
                std::string badge = " 🔴 Перевищення: " + formatMoney(total - monthlyBudgetLimit_) + " ";
                plainContent += badge;
                std::cout << Color::BG_RED << Color::BRIGHT_WHITE << Color::BOLD << badge << Color::RESET;
            } else {
                std::string badge = " 🟢 Залишок: " + formatMoney(monthlyBudgetLimit_ - total) + " ";
                plainContent += badge;
                std::cout << Color::BG_GREEN << Color::BLACK << Color::BOLD << badge << Color::RESET;
            }
        } else {
            std::string noLim = "Ліміт: не встановлено";
            plainContent += noLim;
            std::cout << Color::DIM << "Ліміт: " << Color::BRIGHT_BLACK << "не встановлено" << Color::RESET;
        }

        size_t contentW = utf8DisplayWidth(plainContent);
        if (contentW < innerWidth) {
            std::cout << std::string(innerWidth - contentW, ' ');
        }
        std::cout << Color::BRIGHT_BLUE << "│\n"
                  << "└" << repeatStr("─", innerWidth) << "┘\n"
                  << Color::RESET;
    }

    void printTableHeader() const {
        std::cout << Color::BRIGHT_BLUE
                  << "┌──────┬──────┬─────────────┬─────────────┬────────────────────────────────────────┐\n"
                  << "│ " << Color::BOLD << Color::BRIGHT_WHITE << padLeftUtf8("№", 4) << Color::RESET << Color::BRIGHT_BLUE << " │ "
                  << Color::BOLD << Color::BRIGHT_WHITE << padLeftUtf8("День", 4) << Color::RESET << Color::BRIGHT_BLUE << " │ "
                  << Color::BOLD << Color::BRIGHT_WHITE << padRightUtf8("Категорія", 11) << Color::RESET << Color::BRIGHT_BLUE << " │ "
                  << Color::BOLD << Color::BRIGHT_WHITE << padLeftUtf8("Сума (грн)", 11) << Color::RESET << Color::BRIGHT_BLUE << " │ "
                  << Color::BOLD << Color::BRIGHT_WHITE << padRightUtf8("Примітка", 38) << Color::RESET << Color::BRIGHT_BLUE << " │\n"
                  << "├──────┼──────┼─────────────┼─────────────┼────────────────────────────────────────┤\n"
                  << Color::RESET;
    }

    void printExpenseRow(size_t index, const Expense& exp) const {
        std::ios_base::fmtflags origFlags = std::cout.flags();
        std::streamsize origPrec = std::cout.precision();

        const char* catColor = Color::getCategoryColor(exp.category);

        std::cout << Color::BRIGHT_BLUE << "│ " << Color::RESET
                  << Color::BOLD << std::setw(4) << (index + 1) << Color::RESET << Color::BRIGHT_BLUE << " │ " << Color::RESET
                  << std::setw(4) << exp.day << Color::BRIGHT_BLUE << " │ " << Color::RESET
                  << catColor << Color::BOLD << std::setw(11) << std::left << categoryToString(exp.category) << std::right << Color::RESET << Color::BRIGHT_BLUE << " │ " << Color::RESET
                  << Color::BOLD << Color::BRIGHT_YELLOW << std::fixed << std::setprecision(2) << std::setw(11) << exp.amount << Color::RESET << Color::BRIGHT_BLUE << " │ " << Color::RESET
                  << Color::BRIGHT_WHITE << std::setw(38) << std::left << exp.note << std::right << Color::RESET << Color::BRIGHT_BLUE << " │\n"
                  << Color::RESET;

        std::cout.flags(origFlags);
        std::cout.precision(origPrec);
    }

    void printTableFooter() const {
        std::cout << Color::BRIGHT_BLUE 
                  << "└──────┴──────┴─────────────┴─────────────┴────────────────────────────────────────┘\n" 
                  << Color::RESET;
    }

    static void printProgressBar(double percentage, int barWidth = 24) {
        if (percentage < 0.0) percentage = 0.0;
        if (percentage > 100.0) percentage = 100.0;
        int filled = static_cast<int>((percentage / 100.0) * barWidth);

        std::cout << "[";
        for (int i = 0; i < barWidth; ++i) {
            if (i < filled) std::cout << "█";
            else std::cout << "░";
        }
        std::cout << "]";
    }

public:
    BudgetBuddy() = default;

    // 1. Add expense by entering fields one by one
    void addExpenseInteractive() {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [1] Додавання витрати по полях ───────────────────────────────────────────────┐\n" << Color::RESET;
        
        int day = 0;
        while (true) {
            std::string dayInput = readInput("  Введіть день місяця (1-31) [або 'c' для скасування]: ");
            if (dayInput == "c" || dayInput == "C") {
                printInfo("Додавання витрати скасовано.");
                return;
            }
            std::string err;
            if (validateDay(dayInput, day, err)) {
                break;
            }
            printError(err);
        }

        Category cat = Category::OTHER;
        while (true) {
            std::string catInput = readInput("  Введіть категорію (FOOD, TRANSPORT, STUDY, FUN, OTHER) [або 'c']: ");
            if (catInput == "c" || catInput == "C") {
                printInfo("Додавання витрати скасовано.");
                return;
            }
            std::string err;
            if (validateCategory(catInput, cat, err)) {
                break;
            }
            printError(err);
        }

        double amount = 0.0;
        while (true) {
            std::string amountInput = readInput("  Введіть суму (більше 0) [або 'c']: ");
            if (amountInput == "c" || amountInput == "C") {
                printInfo("Додавання витрати скасовано.");
                return;
            }
            std::string err;
            if (validateAmount(amountInput, amount, err)) {
                break;
            }
            printError(err);
        }

        std::string note;
        while (true) {
            std::string noteInput = readInput("  Введіть примітку (латиницею) [або 'c']: ");
            if (noteInput == "c" || noteInput == "C") {
                printInfo("Додавання витрати скасовано.");
                return;
            }
            std::string err;
            if (validateNote(noteInput, note, err)) {
                break;
            }
            printError(err);
        }

        Expense exp{day, cat, amount, note};
        expenses_.push_back(exp);
        history_.push(Action{ActionType::ADD, exp, expenses_.size() - 1});

        printSuccess("Успішно додано витрату:");
        std::cout << "    " << Color::BRIGHT_WHITE << exp << Color::RESET << "\n";
    }

    // 2. Add expense as single line: "day category amount note"
    // Manual string parsing without stringstream
    void addExpenseSingleLine() {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [2] Додавання витрати одним рядком ───────────────────────────────────────────┐\n" << Color::RESET;
        std::cout << Color::DIM << "  Формат: <день> <категорія> <сума> <примітка>\n";
        std::cout << "  Приклад: 12 food 99.50 Pizza night\n" << Color::RESET;
        std::string line = readInput("  Введіть рядок: ");

        Expense exp;
        std::string error;
        if (!parseExpenseLine(line, exp, error)) {
            printError("Помилка введення: " + error);
            printInfo("Витрату НЕ додано.");
            return;
        }

        expenses_.push_back(exp);
        history_.push(Action{ActionType::ADD, exp, expenses_.size() - 1});

        printSuccess("Успішно додано витрату:");
        std::cout << "    " << Color::BRIGHT_WHITE << exp << Color::RESET << "\n";
    }

    // Helper for direct line addition (useful for testing or batch input)
    bool addExpenseFromLine(const std::string& line, std::string& outError) {
        Expense exp;
        if (!parseExpenseLine(line, exp, outError)) {
            return false;
        }
        expenses_.push_back(exp);
        history_.push(Action{ActionType::ADD, exp, expenses_.size() - 1});
        return true;
    }

    void printExpensesTable() const {
        printTableHeader();
        double total = 0.0;
        for (size_t i = 0; i < expenses_.size(); ++i) {
            printExpenseRow(i, expenses_[i]);
            total += expenses_[i].amount;
        }
        printTableFooter();

        std::ios_base::fmtflags origFlags = std::cout.flags();
        std::cout << "  " << Color::BOLD << "Всього записів: " << Color::BRIGHT_CYAN << expenses_.size() << Color::RESET
                  << Color::BOLD << " | Загальна сума: " << Color::BRIGHT_YELLOW 
                  << std::fixed << std::setprecision(2) << total << " грн" << Color::RESET << "\n";
        std::cout.flags(origFlags);
    }

    // 3. Show all expenses as a numbered table
    void showAllExpenses() const {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [3] Таблиця всіх витрат ───────────────────────────────────────────────────────┐\n" << Color::RESET;
        if (expenses_.empty()) {
            printInfo("Список витрат порожній.");
            return;
        }

        printExpensesTable();
    }

    // 4. Expenses by category: sum and percentage of total
    void showExpensesByCategory() const {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [4] Витрати по категоріях ─────────────────────────────────────────────────────┐\n" << Color::RESET;
        if (expenses_.empty()) {
            printInfo("Список витрат порожній. Всі категорії: 0.00 грн (0.0%).");
            return;
        }

        const Category cats[5] = {
            Category::FOOD,
            Category::TRANSPORT,
            Category::STUDY,
            Category::FUN,
            Category::OTHER
        };

        double sums[5] = {0.0, 0.0, 0.0, 0.0, 0.0};
        double total = 0.0;

        for (size_t i = 0; i < expenses_.size(); ++i) {
            double amt = expenses_[i].amount;
            total += amt;
            switch (expenses_[i].category) {
                case Category::FOOD: sums[0] += amt; break;
                case Category::TRANSPORT: sums[1] += amt; break;
                case Category::STUDY: sums[2] += amt; break;
                case Category::FUN: sums[3] += amt; break;
                case Category::OTHER: sums[4] += amt; break;
            }
        }

        std::cout << Color::BRIGHT_BLUE 
                  << "┌─────────────┬─────────────┬──────────┬─────────────────────────────┐\n"
                  << "│ " << Color::BOLD << Color::BRIGHT_WHITE << padRightUtf8("Категорія", 11) << Color::RESET << Color::BRIGHT_BLUE << " │ "
                  << Color::BOLD << Color::BRIGHT_WHITE << padLeftUtf8("Сума (грн)", 11) << Color::RESET << Color::BRIGHT_BLUE << " │ "
                  << Color::BOLD << Color::BRIGHT_WHITE << padLeftUtf8("Відсоток", 8) << Color::RESET << Color::BRIGHT_BLUE << " │ "
                  << Color::BOLD << Color::BRIGHT_WHITE << padRightUtf8("Візуальний розподіл", 27) << Color::RESET << Color::BRIGHT_BLUE << " │\n"
                  << "├─────────────┼─────────────┼──────────┼─────────────────────────────┤\n"
                  << Color::RESET;

        for (int i = 0; i < 5; ++i) {
            double pct = (total > 0.0) ? (sums[i] / total * 100.0) : 0.0;
            const char* catColor = Color::getCategoryColor(cats[i]);

            std::cout << Color::BRIGHT_BLUE << "│ " << Color::RESET
                      << catColor << Color::BOLD << std::setw(11) << std::left << categoryToString(cats[i]) << std::right << Color::RESET << Color::BRIGHT_BLUE << " │ " << Color::RESET
                      << Color::BOLD << Color::BRIGHT_YELLOW << std::fixed << std::setprecision(2) << std::setw(11) << sums[i] << Color::RESET << Color::BRIGHT_BLUE << " │ " << Color::RESET
                      << Color::BOLD << std::fixed << std::setprecision(1) << std::setw(7) << pct << "%" << Color::RESET << Color::BRIGHT_BLUE << " │ " << Color::RESET
                      << catColor;
            printProgressBar(pct, 25);
            std::cout << Color::RESET << Color::BRIGHT_BLUE << " │\n" << Color::RESET;
        }
        std::cout << Color::BRIGHT_BLUE 
                  << "└─────────────┴─────────────┴──────────┴─────────────────────────────┘\n" 
                  << Color::RESET;

        std::cout << "  " << Color::BOLD << "Загальна сума: " << Color::BRIGHT_YELLOW 
                  << std::fixed << std::setprecision(2) << total << " грн" << Color::RESET << "\n\n";

        // Compact format matching the docx example:
        // FOOD 420.00 (35.0%), TRANSPORT 30.00 (2.5%), STUDY 450.00 (37.5%), FUN 300.00 (25.0%), OTHER 0.00 (0.0%)
        std::cout << Color::BOLD << "Підсумок: " << Color::RESET;
        for (int i = 0; i < 5; ++i) {
            double pct = (total > 0.0) ? (sums[i] / total * 100.0) : 0.0;
            const char* catColor = Color::getCategoryColor(cats[i]);
            std::cout << catColor << Color::BOLD << categoryToString(cats[i]) << Color::RESET << " "
                      << std::fixed << std::setprecision(2) << sums[i] << " ("
                      << std::fixed << std::setprecision(1) << pct << "%)";
            if (i < 4) std::cout << ", ";
        }
        std::cout << "\n";
    }

    // 5. Find expense by substring in note (case-insensitive)
    void searchByNote() const {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [5] Пошук витрати за частиною примітки ────────────────────────────────────────┐\n" << Color::RESET;
        std::string query = readInput("  Введіть текст для пошуку: ");
        std::string trimmedQuery = trim(query);
        if (trimmedQuery.empty()) {
            printError("Пошуковий запит не може бути порожнім.");
            return;
        }

        std::string queryLower = toLower(trimmedQuery);
        bool found = false;

        for (size_t i = 0; i < expenses_.size(); ++i) {
            std::string noteLower = toLower(expenses_[i].note);
            if (noteLower.find(queryLower) != std::string::npos) {
                if (!found) {
                    printInfo("Знайдені витрати:");
                    printTableHeader();
                    found = true;
                }
                printExpenseRow(i, expenses_[i]);
            }
        }

        if (!found) {
            printInfo("Витрат із приміткою, що містить '" + trimmedQuery + "', не знайдено.");
        } else {
            printTableFooter();
        }
    }

    // 6. Largest expense
    void showLargestExpense() const {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [6] Найбільша витрата ─────────────────────────────────────────────────────────┐\n" << Color::RESET;
        if (expenses_.empty()) {
            printInfo("Список витрат порожній.");
            return;
        }

        size_t maxIdx = 0;
        double maxAmount = expenses_[0].amount;

        for (size_t i = 1; i < expenses_.size(); ++i) {
            if (expenses_[i].amount > maxAmount) {
                maxAmount = expenses_[i].amount;
                maxIdx = i;
            }
        }

        const Expense& maxExp = expenses_[maxIdx];
        const char* catColor = Color::getCategoryColor(maxExp.category);

        std::cout << Color::BRIGHT_YELLOW << Color::BOLD
                  << "  ★ НАЙБІЛЬША ВИТРАТА ★\n" << Color::RESET;
        std::cout << "  " << Color::BOLD << Color::BRIGHT_YELLOW 
                  << std::fixed << std::setprecision(2) << maxExp.amount << " грн" << Color::RESET
                  << ", примітка: " << Color::BRIGHT_WHITE << Color::BOLD << maxExp.note << Color::RESET << "\n";
        std::cout << "  Деталі: №" << Color::BOLD << (maxIdx + 1) << Color::RESET 
                  << " | День: " << maxExp.day
                  << " | Категорія: " << catColor << Color::BOLD << categoryToString(maxExp.category) << Color::RESET
                  << " | Сума: " << Color::BRIGHT_YELLOW << std::fixed << std::setprecision(2) << maxExp.amount << " грн" << Color::RESET
                  << " | Примітка: " << maxExp.note << "\n";
    }

    // 7. Budget: enter monthly limit, show remaining balance or overrun
    void manageBudget() {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [7] Контроль місячного бюджету ────────────────────────────────────────────────┐\n" << Color::RESET;
        double total = calculateTotalExpenses();
        std::cout << "  Поточна загальна сума витрат: " << Color::BOLD << Color::BRIGHT_YELLOW 
                  << std::fixed << std::setprecision(2) << total << " грн" << Color::RESET << "\n";

        if (monthlyBudgetLimit_ >= 0.0) {
            std::cout << "  Поточний встановлений ліміт: " << Color::BOLD << Color::BRIGHT_CYAN 
                      << std::fixed << std::setprecision(2) << monthlyBudgetLimit_ << " грн" << Color::RESET << "\n";
        }

        std::string input = readInput("  Введіть місячний ліміт бюджету (грн): ");
        double limit = 0.0;
        std::string err;
        if (!validateAmount(input, limit, err)) {
            std::string trimmed = trim(input);
            if (trimmed == "0" || trimmed == "0.0" || trimmed == "0.00") {
                limit = 0.0;
            } else {
                printError("Помилка ліміту: " + err);
                return;
            }
        }

        monthlyBudgetLimit_ = limit;
        displayBudgetStatus(total, monthlyBudgetLimit_);
    }

    static void displayBudgetStatus(double total, double limit) {
        std::cout << "Всього: " << Color::BOLD << std::fixed << std::setprecision(2) << total << " грн" << Color::RESET << "; "
                  << "бюджет: " << Color::BOLD << std::fixed << std::setprecision(2) << limit << " грн" << Color::RESET << ". ";
        if (total > limit) {
            double overrun = total - limit;
            std::cout << Color::BG_RED << Color::BRIGHT_WHITE << Color::BOLD << " Перевищення на " 
                      << std::fixed << std::setprecision(2) << overrun << " грн " << Color::RESET << "\n";
        } else {
            double remaining = limit - total;
            std::cout << Color::BG_GREEN << Color::BLACK << Color::BOLD << " у межах, залишок " 
                      << std::fixed << std::setprecision(2) << remaining << " грн " << Color::RESET << "\n";
        }
    }

    // 8. Expenses for period of days from A to B inclusive (uses recursive function)
    void showExpensesForPeriod() const {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [8] Витрати за період днів від A до B включно ─────────────────────────────────┐\n" << Color::RESET;
        
        int startDay = 0;
        int endDay = 0;
        std::string err;

        std::string aInput = readInput("  Введіть початковий день A (1-31): ");
        if (!validateDay(aInput, startDay, err)) {
            printError("Помилка дня A: " + err);
            return;
        }

        std::string bInput = readInput("  Введіть кінцевий день B (1-31): ");
        if (!validateDay(bInput, endDay, err)) {
            printError("Помилка дня B: " + err);
            return;
        }

        if (startDay > endDay) {
            printInfo("Початковий день більший за кінцевий; дні автоматично поміняно місцями.");
            int tmp = startDay;
            startDay = endDay;
            endDay = tmp;
        }

        std::cout << "\nВитрати за період з " << Color::BOLD << startDay << Color::RESET 
                  << " по " << Color::BOLD << endDay << Color::RESET << " число включно:\n";
        bool found = false;
        for (size_t i = 0; i < expenses_.size(); ++i) {
            if (expenses_[i].day >= startDay && expenses_[i].day <= endDay) {
                if (!found) {
                    printTableHeader();
                    found = true;
                }
                printExpenseRow(i, expenses_[i]);
            }
        }

        if (found) {
            printTableFooter();
        } else {
            printInfo("За цей період витрат не знайдено.");
        }

        // Recursive sum computation
        double periodSum = calculatePeriodSumRecursive(expenses_, startDay, endDay, 0);
        std::cout << Color::BOLD << "Період днів " << startDay << "–" << endDay << ": "
                  << Color::BRIGHT_YELLOW << std::fixed << std::setprecision(2) << periodSum << " грн" 
                  << Color::RESET << "\n";
    }

    // 9. Delete expense by number
    void deleteExpense() {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [9] Видалення витрати за номером ──────────────────────────────────────────────┐\n" << Color::RESET;
        if (expenses_.empty()) {
            printInfo("Список витрат порожній. Нічого видаляти.");
            return;
        }

        printExpensesTable();
        std::string numInput = readInput("  Введіть номер витрати для видалення (або 0 для скасування): ");
        std::string trimmed = trim(numInput);
        if (trimmed == "0") {
            printInfo("Видалення скасовано.");
            return;
        }

        for (char c : trimmed) {
            if (!std::isdigit(static_cast<unsigned char>(c))) {
                printError("Номер повинен бути цілим додатним числом.");
                return;
            }
        }

        long num = 0;
        try {
            num = std::stol(trimmed);
        } catch (...) {
            printError("Некоректне число.");
            return;
        }

        if (num < 1 || static_cast<size_t>(num) > expenses_.size()) {
            printError("Номер витрати поза діапазоном (1 - " + std::to_string(expenses_.size()) + ").");
            return;
        }

        size_t index = static_cast<size_t>(num - 1);
        Expense removedExp = expenses_[index];
        expenses_.remove_at(index);
        history_.push(Action{ActionType::DELETE, removedExp, index});

        printSuccess("Витрату №" + std::to_string(num) + " видалено:");
        std::cout << "    " << Color::BRIGHT_WHITE << removedExp << Color::RESET << "\n";
    }

    // 10. Undo last action (addition or deletion)
    void undoLastAction() {
        std::cout << "\n" << Color::BOLD << Color::BRIGHT_CYAN 
                  << "┌─── [10] Скасування останньої дії ─────────────────────────────────────────────────┐\n" << Color::RESET;
        Action act;
        if (!history_.pop(act)) {
            printInfo("Немає дій для скасування (історія дій порожня).");
            return;
        }

        if (act.type == ActionType::ADD) {
            // Undo addition by removing the expense at its index
            size_t removeIndex = act.index;
            if (removeIndex >= expenses_.size()) {
                removeIndex = expenses_.size() - 1;
            }
            expenses_.remove_at(removeIndex);
            printSuccess("Скасовано додавання витрати (" + act.expense.note + ", " 
                         + std::to_string(act.expense.amount).substr(0, std::to_string(act.expense.amount).find('.') + 3) + " грн).");
        } else if (act.type == ActionType::DELETE) {
            // Undo deletion by inserting the expense back at its index
            size_t insertIndex = act.index;
            if (insertIndex > expenses_.size()) {
                insertIndex = expenses_.size();
            }
            expenses_.insert_at(insertIndex, act.expense);
            printSuccess("Скасовано видалення витрати (" + act.expense.note + ", " 
                         + std::to_string(act.expense.amount).substr(0, std::to_string(act.expense.amount).find('.') + 3) + " грн).");
        }

        double total = calculateTotalExpenses();
        std::cout << Color::BOLD << "Всього: " << Color::BRIGHT_YELLOW << std::fixed << std::setprecision(2) << total << " грн" << Color::RESET;
        if (monthlyBudgetLimit_ >= 0.0) {
            std::cout << "; ";
            if (total <= monthlyBudgetLimit_) {
                std::cout << "бюджет " << std::fixed << std::setprecision(2) << monthlyBudgetLimit_
                          << " " << Color::BG_GREEN << Color::BLACK << Color::BOLD << " у межах, залишок " 
                          << (monthlyBudgetLimit_ - total) << " грн " << Color::RESET;
            } else {
                std::cout << "бюджет " << std::fixed << std::setprecision(2) << monthlyBudgetLimit_
                          << " " << Color::BG_RED << Color::BRIGHT_WHITE << Color::BOLD << " перевищено на " 
                          << (total - monthlyBudgetLimit_) << " грн " << Color::RESET;
            }
        }
        std::cout << "\n";
    }

    // Run the main interactive menu loop
    void runMenu() {
        printHeaderBanner();

        while (true) {
            std::cout << "\n";
            printStatusBar();

            constexpr size_t innerWidth = 83;
            std::string menuLabel = "ГОЛОВНЕ МЕНЮ";
            size_t topUsed = utf8DisplayWidth("┌─── ") + utf8DisplayWidth(menuLabel) + 1;
            size_t topDashes = (innerWidth + 1 > topUsed) ? (innerWidth + 1 - topUsed) : 1;

            std::cout << Color::BRIGHT_BLUE << "┌─── "
                      << Color::BOLD << Color::BRIGHT_WHITE << menuLabel << Color::RESET
                      << Color::BRIGHT_BLUE << " " << repeatStr("─", topDashes) << "┐\n";

            auto printMenuItem = [&](const char* numColor, const std::string& numTag, const std::string& text) {
                std::string plain = "  " + numTag + " " + text;
                std::string pad = (utf8DisplayWidth(plain) < innerWidth)
                                      ? std::string(innerWidth - utf8DisplayWidth(plain), ' ')
                                      : "";
                std::cout << Color::BRIGHT_BLUE << "│  "
                          << numColor << Color::BOLD << numTag << Color::RESET
                          << " " << text << pad
                          << Color::BRIGHT_BLUE << "│\n";
            };

            printMenuItem(Color::BRIGHT_CYAN, "[ 1]", "Додати витрату по полях");
            printMenuItem(Color::BRIGHT_CYAN, "[ 2]", "Додати витрату одним рядком (день категорія сума примітка)");
            printMenuItem(Color::BRIGHT_CYAN, "[ 3]", "Показати всі витрати таблицею з номерами");
            printMenuItem(Color::BRIGHT_CYAN, "[ 4]", "Витрати по категоріях (сума і відсоток від загальної)");
            printMenuItem(Color::BRIGHT_CYAN, "[ 5]", "Знайти витрату за частиною примітки");
            printMenuItem(Color::BRIGHT_CYAN, "[ 6]", "Найбільша витрата");
            printMenuItem(Color::BRIGHT_CYAN, "[ 7]", "Бюджет: місячний ліміт, залишок або перевищення");
            printMenuItem(Color::BRIGHT_CYAN, "[ 8]", "Витрати за період днів від A до B включно (рекурсивно)");
            printMenuItem(Color::BRIGHT_CYAN, "[ 9]", "Видалити витрату за номером");
            printMenuItem(Color::BRIGHT_CYAN, "[10]", "Скасувати останню дію (додавання або видалення)");
            printMenuItem(Color::BRIGHT_RED,  "[ 0]", "Вихід");

            std::cout << Color::BRIGHT_BLUE << "└" << repeatStr("─", innerWidth) << "┘\n" << Color::RESET;

            std::string choiceStr = readInput("➤ Оберіть пункт меню (0-10): ");
            std::string trimmed = trim(choiceStr);

            if (trimmed.empty()) {
                if (std::cin.eof()) {
                    std::cout << "\n" << Color::BRIGHT_GREEN << "Завершення роботи програми. До побачення!\n" << Color::RESET;
                    break;
                }
                printError("Будь ласка, введіть число від 0 до 10.");
                continue;
            }

            int choice = -1;
            bool validNumber = true;
            for (char c : trimmed) {
                if (!std::isdigit(static_cast<unsigned char>(c))) {
                    validNumber = false;
                    break;
                }
            }

            if (!validNumber) {
                printError("'" + choiceStr + "' не є коректним пунктом меню. Введіть число від 0 до 10.");
                continue;
            }

            try {
                choice = std::stoi(trimmed);
            } catch (...) {
                printError("Помилка введення. Введіть число від 0 до 10.");
                continue;
            }

            switch (choice) {
                case 1: addExpenseInteractive(); break;
                case 2: addExpenseSingleLine(); break;
                case 3: showAllExpenses(); break;
                case 4: showExpensesByCategory(); break;
                case 5: searchByNote(); break;
                case 6: showLargestExpense(); break;
                case 7: manageBudget(); break;
                case 8: showExpensesForPeriod(); break;
                case 9: deleteExpense(); break;
                case 10: undoLastAction(); break;
                case 0:
                    std::cout << "\n" << Color::BOLD << Color::BRIGHT_GREEN 
                              << "Дякуємо за використання Budget Buddy! Бажаємо фінансової стабільності! 🌟\n" 
                              << Color::RESET;
                    return;
                default:
                    printError("Невідомий пункт меню: " + std::to_string(choice) + ". Оберіть число від 0 до 10.");
                    break;
            }
        }
    }
};

#endif // BUDGET_BUDDY_HPP
