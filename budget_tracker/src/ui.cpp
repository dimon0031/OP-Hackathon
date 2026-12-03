#include "ui.hpp"

#include "analytics.hpp"
#include "input.hpp"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

bool canAddExpense(const BudgetState& state, const Expense& expense) {
    try {
        // Validate before changing either the expense list or the Undo history.
        (void)(calculateTotalExpenses(state.expenses) + expense.amount);
        return true;
    } catch (const std::overflow_error&) {
        std::cout << "Error: total expenses would exceed the supported maximum "
                  << '(' << fromKopiyky(std::numeric_limits<long long>::max())
                  << "). Expense was not added.\n";
        return false;
    }
}

std::string formatMoneyString(Money value) {
    normalizeMoney(value);
    std::string result;
    if (toKopiyky(value) < 0 && value.hryvnias == 0) {
        result += '-';
    }
    result += std::to_string(value.hryvnias);
    result += '.';
    const int absKop = std::abs(value.kopiyky);
    if (absKop < 10) {
        result += '0';
    }
    result += std::to_string(absKop);
    return result;
}

std::string categoryToString(Category category) {
    switch (category) {
        case Category::FOOD:
            return "FOOD";
        case Category::TRANSPORT:
            return "TRANSPORT";
        case Category::STUDY:
            return "STUDY";
        case Category::FUN:
            return "FUN";
        case Category::OTHER:
            return "OTHER";
    }
    return "OTHER";
}

void printBudgetStatus(const BudgetState& state) {
    const BudgetReport report = evaluateMonthlyBudget(state.expenses, state.monthlyLimit);
    std::cout << "Monthly limit: " << report.limit
              << " | Total spent: " << report.spent << " -> ";
    if (report.isExceeded) {
        std::cout << "Budget exceeded by: " << report.difference << '\n';
    } else {
        std::cout << "Within budget. Remaining: " << report.difference << '\n';
    }
}

} // namespace

// --- Formatting & display helpers ---

void printMainMenu() {
    std::cout << "\n================ BUDGET BUDDY ================\n"
              << "1. Add expense (step-by-step)\n"
              << "2. Add expense (single line)\n"
              << "3. Show all expenses\n"
              << "4. Summary by category\n"
              << "5. Search by note\n"
              << "6. Show largest expense\n"
              << "7. Monthly budget check\n"
              << "8. Total for date range\n"
              << "9. Delete expense by number\n"
              << "10. Undo last action\n"
              << "0. Exit\n"
              << "==============================================\n";
}

void printExpensesTable(const ExpenseList& list) {
    if (list.size == 0) {
        std::cout << "No expenses recorded yet.\n";
        return;
    }

    const std::ios_base::fmtflags savedFlags = std::cout.flags();

    std::cout << "\n-----------------------------------------------------------------\n";
    std::cout << std::left
              << std::setw(5) << "#"
              << std::setw(6) << "Day"
              << std::setw(12) << "Category"
              << std::right << std::setw(12) << "Amount"
              << "   " << std::left << "Note\n";
    std::cout << "-----------------------------------------------------------------\n";

    for (std::size_t i = 0; i < list.size; ++i) {
        const Expense& exp = list.data[i];
        std::cout << std::left
                  << std::setw(5) << (i + 1)
                  << std::setw(6) << exp.day
                  << std::setw(12) << categoryToString(exp.category)
                  << std::right << std::setw(12) << formatMoneyString(exp.amount)
                  << "   " << std::left << exp.note << '\n';
    }

    std::cout << "-----------------------------------------------------------------\n";
    std::cout.flags(savedFlags);
    std::cout << "Total: " << calculateTotalExpenses(list) << '\n';
}

// --- Menu action handlers ---

void handleAddStepByStep(BudgetState& state) {
    Expense expense{};
    if (!readExpenseStepByStep(expense)) {
        std::cout << "Action cancelled.\n";
        return;
    }

    if (!canAddExpense(state, expense)) {
        return;
    }
    const std::size_t insertIndex = state.expenses.size;
    pushBackExpense(state.expenses, expense);
    pushUndoAction(state.history, ActionType::ADD, expense, insertIndex);

    std::cout << "Expense added: " << expense << '\n';
}

void handleAddSingleLine(BudgetState& state) {
    std::string line;
    if (!readLineFromConsole("Enter expense (<day> <category> <amount> [note]): ", line)) {
        return;
    }

    Expense expense{};
    std::string error;
    if (!parseExpenseLine(line, expense, error)) {
        std::cout << "Error: " << error << '\n';
        return;
    }

    if (!canAddExpense(state, expense)) {
        return;
    }
    const std::size_t insertIndex = state.expenses.size;
    pushBackExpense(state.expenses, expense);
    pushUndoAction(state.history, ActionType::ADD, expense, insertIndex);

    std::cout << "Expense added: " << expense << '\n';
}

void handleShowAllExpenses(const BudgetState& state) {
    printExpensesTable(state.expenses);
}

void handleShowCategoryStats(const BudgetState& state) {
    CategoryStat stats[kCategoryCount];
    calculateCategoryBreakdown(state.expenses, stats);
    const Money overallTotal = calculateTotalExpenses(state.expenses);

    const std::ios_base::fmtflags savedFlags = std::cout.flags();
    const std::streamsize savedPrecision = std::cout.precision();

    std::cout << "\n--- Summary by Category ---\n";
    std::cout << std::fixed << std::setprecision(1);
    for (std::size_t i = 0; i < kCategoryCount; ++i) {
        std::cout << stats[i].category << ": "
                  << stats[i].total << " (" << stats[i].percentage << "%)\n";
    }

    std::cout.flags(savedFlags);
    std::cout.precision(savedPrecision);
    std::cout << "Total: " << overallTotal << '\n';
}

void handleSearchByNote(const BudgetState& state) {
    if (state.expenses.size == 0) {
        std::cout << "No expenses recorded yet.\n";
        return;
    }

    std::string rawQuery;
    if (!readLineFromConsole("Enter search query (note substring): ", rawQuery)) {
        return;
    }

    const std::string query = trimSpaces(rawQuery);
    if (query.empty()) {
        std::cout << "Search query cannot be empty.\n";
        return;
    }

    std::size_t* matches = new std::size_t[state.expenses.size];
    const std::size_t matchCount = findExpensesByNote(
        state.expenses,
        query,
        matches,
        state.expenses.size
    );

    if (matchCount == 0) {
        std::cout << "No matching expenses found.\n";
    } else {
        std::cout << "Found " << matchCount << " matching expense(s):\n";
        for (std::size_t i = 0; i < matchCount; ++i) {
            const std::size_t expIndex = matches[i];
            std::cout << (expIndex + 1) << ". " << state.expenses.data[expIndex] << '\n';
        }
    }

    delete[] matches;
}

void handleShowMaxExpense(const BudgetState& state) {
    const std::size_t maxIdx = findMaxExpenseIndex(state.expenses);
    if (maxIdx >= state.expenses.size) {
        std::cout << "No expenses recorded yet.\n";
        return;
    }

    const Expense& maxExp = state.expenses.data[maxIdx];
    std::cout << "Largest expense (#" << (maxIdx + 1) << "): "
              << maxExp.amount
              << " | Category: " << maxExp.category
              << " | Day: " << maxExp.day
              << " | Note: " << (maxExp.note.empty() ? "(none)" : maxExp.note) << '\n';
}

void handleSetAndCheckBudget(BudgetState& state) {
    Money limit{};
    if (!readPositiveMoney("Enter monthly budget limit: ", limit)) {
        return;
    }

    state.monthlyLimit = limit;
    state.isLimitSet = true;
    printBudgetStatus(state);
}

void handleShowPeriodSum(const BudgetState& state) {
    int dayFrom = 0;
    if (!readIntInRange("Enter start day (1-31): ", 1, 31, dayFrom)) {
        return;
    }

    int dayTo = 0;
    if (!readIntInRange("Enter end day (1-31): ", 1, 31, dayTo)) {
        return;
    }

    if (dayFrom > dayTo) {
        std::cout << "Error: start day cannot be greater than end day.\n";
        return;
    }

    const Money periodSum = sumExpensesInRangeRecursive(state.expenses, dayFrom, dayTo);
    std::cout << "Total for days " << dayFrom << "-" << dayTo << ": " << periodSum << '\n';
}

void handleDeleteExpense(BudgetState& state) {
    if (state.expenses.size == 0) {
        std::cout << "No expenses to delete.\n";
        return;
    }

    printExpensesTable(state.expenses);

    int rowNumber = 0;
    const int maxRow = static_cast<int>(state.expenses.size);
    if (!readIntInRange("Enter expense number to delete: ", 1, maxRow, rowNumber)) {
        return;
    }

    const std::size_t index = static_cast<std::size_t>(rowNumber - 1);
    Expense removed{};
    if (removeExpenseAt(state.expenses, index, &removed)) {
        pushUndoAction(state.history, ActionType::REMOVE, removed, index);
        std::cout << "Deleted expense #" << rowNumber << ": " << removed << '\n';
    }
}

void handleUndoLastAction(BudgetState& state) {
    ActionNode action{};
    if (!popUndoAction(state.history, action)) {
        std::cout << "Nothing to undo.\n";
        return;
    }

    if (action.type == ActionType::ADD) {
        removeExpenseAt(state.expenses, action.index);
        std::cout << "Undid ADD: " << action.expense << '\n';
    } else {
        insertExpenseAt(state.expenses, action.index, action.expense);
        std::cout << "Undid REMOVE: " << action.expense << '\n';
    }

    std::cout << "Updated total: " << calculateTotalExpenses(state.expenses) << '\n';
    if (state.isLimitSet) {
        printBudgetStatus(state);
    }
}

// --- Main application entry loop ---

void runApp() {
    BudgetState state{};
    initBudgetState(state);

    while (true) {
        printMainMenu();

        int choice = -1;
        if (!readIntInRange("Select option (0-10): ", 0, 10, choice)) {
            std::cout << "\nInput stream closed. Exiting...\n";
            break;
        }

        if (choice == 0) {
            std::cout << "Goodbye!\n";
            break;
        }

        switch (choice) {
            case 1:
                handleAddStepByStep(state);
                break;
            case 2:
                handleAddSingleLine(state);
                break;
            case 3:
                handleShowAllExpenses(state);
                break;
            case 4:
                handleShowCategoryStats(state);
                break;
            case 5:
                handleSearchByNote(state);
                break;
            case 6:
                handleShowMaxExpense(state);
                break;
            case 7:
                handleSetAndCheckBudget(state);
                break;
            case 8:
                handleShowPeriodSum(state);
                break;
            case 9:
                handleDeleteExpense(state);
                break;
            case 10:
                handleUndoLastAction(state);
                break;
            default:
                break;
        }
    }

    destroyBudgetState(state);
}