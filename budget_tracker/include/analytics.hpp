#pragma once

#include "models.hpp"
#include <cstddef>
#include <string>

constexpr std::size_t kCategoryCount = 5;

struct CategoryStat {
    Category category = Category::OTHER;
    Money total{};
    double percentage = 0.0;
};

struct BudgetReport {
    Money limit{};
    Money spent{};
    Money difference{}; // Absolute difference: |limit - spent|
    bool isExceeded = false; // true if spent > limit; false if spent <= limit
};

// TODO (General): Sum amounts of all expenses in list and return total Money.
// Return {0, 0} if list is empty.
Money calculateTotalExpenses(const ExpenseList& list);

// TODO (Menu 4): Fill outStats[0..4] in fixed order: FOOD, TRANSPORT, STUDY, FUN, OTHER.
// For each category, compute its total Money and percentage = (catKop * 100.0) / totalKop.
// Edge case: if totalKop == 0 (no expenses), set percentage = 0.0 for all categories (avoid division by zero).
void calculateCategoryBreakdown(const ExpenseList& list, CategoryStat outStats[kCategoryCount]);

// TODO (Menu 5 helper): Return true if haystack contains needle ignoring ASCII case.
// Hint: Convert both strings with toLowerAscii() and check std::string::find() != std::string::npos.
// Note: An empty needle matches any string (returns true).
bool containsIgnoreCase(const std::string& haystack, const std::string& needle);

// TODO (Menu 5): Find all expenses whose note contains query (case-insensitive).
// Write matching 0-based indices into outIndices (up to maxResults) and return the number of matches found.
std::size_t findExpensesByNote(
    const ExpenseList& list,
    const std::string& query,
    std::size_t* outIndices,
    std::size_t maxResults
);

// TODO (Menu 6): Return the 0-based index of the expense with the largest amount.
// If there is a tie, return the first occurrence.
// Return list.size (invalid index sentinel) if list is empty.
std::size_t findMaxExpenseIndex(const ExpenseList& list);

// TODO (Menu 7): Compare total spent expenses against monthlyLimit.
// Fill BudgetReport:
// - If spent > limit: isExceeded = true, difference = spent - limit
// - If spent <= limit (including spent == limit): isExceeded = false, difference = limit - spent
BudgetReport evaluateMonthlyBudget(const ExpenseList& list, Money monthlyLimit);

// TODO (Menu 8 - MANDATORY RECURSION): Recursively compute the sum of expenses
// whose day falls within [dayFrom, dayTo] inclusive.
// Base case: if index >= list.size, return Money{0, 0}.
// Recursive step: add list.data[index].amount if (dayFrom <= day && day <= dayTo),
// plus sumExpensesInRangeRecursive(list, dayFrom, dayTo, index + 1).
Money sumExpensesInRangeRecursive(
    const ExpenseList& list,
    int dayFrom,
    int dayTo,
    std::size_t index = 0
);