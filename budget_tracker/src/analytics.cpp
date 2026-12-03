#include "analytics.hpp"

#include "input.hpp"

namespace {

std::size_t categoryToIndex(Category category) {
    switch (category) {
        case Category::FOOD:
            return 0;
        case Category::TRANSPORT:
            return 1;
        case Category::STUDY:
            return 2;
        case Category::FUN:
            return 3;
        case Category::OTHER:
            return 4;
    }
    return 4;
}

} // namespace

Money calculateTotalExpenses(const ExpenseList& list) {
    Money total{};
    for (std::size_t i = 0; i < list.size; ++i) {
        total = total + list.data[i].amount;
    }
    return total;
}

void calculateCategoryBreakdown(const ExpenseList& list, CategoryStat outStats[kCategoryCount]) {
    const Category orderedCategories[kCategoryCount] = {
        Category::FOOD,
        Category::TRANSPORT,
        Category::STUDY,
        Category::FUN,
        Category::OTHER
    };

    Money categoryTotals[kCategoryCount]{};
    Money total{};

    for (std::size_t i = 0; i < list.size; ++i) {
        const Money amount = list.data[i].amount;
        const std::size_t catIdx = categoryToIndex(list.data[i].category);
        categoryTotals[catIdx] = categoryTotals[catIdx] + amount;
        total = total + amount;
    }

    for (std::size_t i = 0; i < kCategoryCount; ++i) {
        outStats[i].category = orderedCategories[i];
        outStats[i].total = categoryTotals[i];
        if (toKopiyky(total) == 0) {
            outStats[i].percentage = 0.0;
        } else {
            outStats[i].percentage =
                (static_cast<double>(toKopiyky(categoryTotals[i])) * 100.0) /
                static_cast<double>(toKopiyky(total));
        }
    }
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    const std::string lowerHaystack = toLowerAscii(haystack);
    const std::string lowerNeedle = toLowerAscii(needle);
    return lowerHaystack.find(lowerNeedle) != std::string::npos;
}

std::size_t findExpensesByNote(
    const ExpenseList& list,
    const std::string& query,
    std::size_t* outIndices,
    std::size_t maxResults
) {
    if (outIndices == nullptr || maxResults == 0) {
        return 0;
    }

    std::size_t foundCount = 0;
    for (std::size_t i = 0; i < list.size; ++i) {
        if (containsIgnoreCase(list.data[i].note, query)) {
            outIndices[foundCount] = i;
            ++foundCount;
            if (foundCount == maxResults) {
                break;
            }
        }
    }
    return foundCount;
}

std::size_t findMaxExpenseIndex(const ExpenseList& list) {
    if (list.size == 0) {
        return list.size;
    }

    std::size_t maxIdx = 0;
    for (std::size_t i = 1; i < list.size; ++i) {
        if (list.data[i].amount > list.data[maxIdx].amount) {
            maxIdx = i;
        }
    }
    return maxIdx;
}

BudgetReport evaluateMonthlyBudget(const ExpenseList& list, Money monthlyLimit) {
    const Money spent = calculateTotalExpenses(list);

    BudgetReport report{};
    report.limit = monthlyLimit;
    report.spent = spent;

    if (spent > monthlyLimit) {
        report.isExceeded = true;
        report.difference = spent - monthlyLimit;
    } else {
        report.isExceeded = false;
        report.difference = monthlyLimit - spent;
    }

    return report;
}

Money sumExpensesInRangeRecursive(
    const ExpenseList& list,
    int dayFrom,
    int dayTo,
    std::size_t index
) {
    if (index >= list.size) {
        return Money{0, 0};
    }

    const Money tailSum = sumExpensesInRangeRecursive(list, dayFrom, dayTo, index + 1);
    const int currentDay = list.data[index].day;

    if (currentDay >= dayFrom && currentDay <= dayTo) {
        return list.data[index].amount + tailSum;
    }
    return tailSum;
}