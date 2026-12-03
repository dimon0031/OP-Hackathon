#include "models.hpp"

#include <cstdlib>
#include <limits>
#include <stdexcept>

namespace {

long long checkedAdd(long long lhs, long long rhs) {
    const long long maximum = std::numeric_limits<long long>::max();
    const long long minimum = std::numeric_limits<long long>::min();
    if ((rhs > 0 && lhs > maximum - rhs) ||
        (rhs < 0 && lhs < minimum - rhs)) {
        throw std::overflow_error("Money amount exceeds the supported range.");
    }
    return lhs + rhs;
}

long long checkedSubtract(long long lhs, long long rhs) {
    const long long maximum = std::numeric_limits<long long>::max();
    const long long minimum = std::numeric_limits<long long>::min();
    if ((rhs > 0 && lhs < minimum + rhs) ||
        (rhs < 0 && lhs > maximum + rhs)) {
        throw std::overflow_error("Money amount exceeds the supported range.");
    }
    return lhs - rhs;
}

void growExpenseList(ExpenseList& list) {
    const std::size_t newCapacity = (list.capacity == 0) ? 8 : list.capacity * 2;
    Expense* newData = new Expense[newCapacity];

    for (std::size_t i = 0; i < list.size; ++i) {
        newData[i] = list.data[i];
    }

    delete[] list.data;
    list.data = newData;
    list.capacity = newCapacity;
}

} // namespace

// --- Money operations ---

long long toKopiyky(Money value) {
    // Normalize mixed signs before multiplication, including boundary values.
    long long whole = checkedAdd(value.hryvnias, value.kopiyky / 100);
    int fraction = value.kopiyky % 100;
    if (whole > 0 && fraction < 0) {
        --whole;
        fraction += 100;
    } else if (whole < 0 && fraction > 0) {
        ++whole;
        fraction -= 100;
    }

    const long long maximum = std::numeric_limits<long long>::max();
    const long long minimum = std::numeric_limits<long long>::min();
    if (whole > maximum / 100 || whole < minimum / 100 ||
        (whole == maximum / 100 && fraction > maximum % 100) ||
        (whole == minimum / 100 && fraction < minimum % 100)) {
        throw std::overflow_error("Money amount exceeds the supported range.");
    }
    return whole * 100LL + fraction;
}

Money fromKopiyky(long long totalKop) {
    Money result{};
    result.hryvnias = totalKop / 100LL;
    result.kopiyky = static_cast<int>(totalKop % 100LL);
    return result;
}

void normalizeMoney(Money& value) {
    value = fromKopiyky(toKopiyky(value));
}

Money operator+(Money lhs, Money rhs) {
    return fromKopiyky(checkedAdd(toKopiyky(lhs), toKopiyky(rhs)));
}

Money operator-(Money lhs, Money rhs) {
    return fromKopiyky(checkedSubtract(toKopiyky(lhs), toKopiyky(rhs)));
}

bool operator==(Money lhs, Money rhs) {
    return toKopiyky(lhs) == toKopiyky(rhs);
}

bool operator!=(Money lhs, Money rhs) {
    return !(lhs == rhs);
}

bool operator<(Money lhs, Money rhs) {
    return toKopiyky(lhs) < toKopiyky(rhs);
}

bool operator<=(Money lhs, Money rhs) {
    return !(rhs < lhs);
}

bool operator>(Money lhs, Money rhs) {
    return rhs < lhs;
}

bool operator>=(Money lhs, Money rhs) {
    return !(lhs < rhs);
}

// --- Stream output operators ---

std::ostream& operator<<(std::ostream& os, Category category) {
    switch (category) {
        case Category::FOOD:
            return os << "FOOD";
        case Category::TRANSPORT:
            return os << "TRANSPORT";
        case Category::STUDY:
            return os << "STUDY";
        case Category::FUN:
            return os << "FUN";
        case Category::OTHER:
            return os << "OTHER";
    }
    return os << "OTHER";
}

std::ostream& operator<<(std::ostream& os, Money value) {
    normalizeMoney(value);
    const long long totalKop = toKopiyky(value);

    // Handle negative amounts between -0.99 and -0.01 where hryvnias == 0
    if (totalKop < 0 && value.hryvnias == 0) {
        os << '-';
    }

    const int absKop = std::abs(value.kopiyky);
    os << value.hryvnias << '.';
    if (absKop < 10) {
        os << '0';
    }
    os << absKop;
    return os;
}

std::ostream& operator<<(std::ostream& os, const Expense& expense) {
    os << expense.day << ' ' << expense.category << ' ' << expense.amount;
    if (!expense.note.empty()) {
        os << ' ' << expense.note;
    }
    return os;
}

// --- Dynamic array lifecycle & operations ---

void initExpenseList(ExpenseList& list, std::size_t initialCapacity) {
    if (initialCapacity == 0) {
        list.data = nullptr;
        list.size = 0;
        list.capacity = 0;
        return;
    }

    list.data = new Expense[initialCapacity];
    list.size = 0;
    list.capacity = initialCapacity;
}

void destroyExpenseList(ExpenseList& list) {
    delete[] list.data;
    list.data = nullptr;
    list.size = 0;
    list.capacity = 0;
}

void pushBackExpense(ExpenseList& list, const Expense& expense) {
    if (list.size == list.capacity) {
        growExpenseList(list);
    }
    list.data[list.size] = expense;
    ++list.size;
}

bool insertExpenseAt(ExpenseList& list, std::size_t index, const Expense& expense) {
    if (index > list.size) {
        return false;
    }

    if (list.size == list.capacity) {
        growExpenseList(list);
    }

    for (std::size_t i = list.size; i > index; --i) {
        list.data[i] = list.data[i - 1];
    }

    list.data[index] = expense;
    ++list.size;
    return true;
}

bool removeExpenseAt(ExpenseList& list, std::size_t index, Expense* outExpense) {
    if (index >= list.size) {
        return false;
    }

    if (outExpense != nullptr) {
        *outExpense = list.data[index];
    }

    for (std::size_t i = index; i + 1 < list.size; ++i) {
        list.data[i] = list.data[i + 1];
    }

    --list.size;
    return true;
}

// --- Linked-list Undo stack operations ---

void initUndoStack(UndoStack& stack) {
    stack.top = nullptr;
}

void destroyUndoStack(UndoStack& stack) {
    while (stack.top != nullptr) {
        ActionNode* oldTop = stack.top;
        stack.top = stack.top->next;
        delete oldTop;
    }
}

bool isUndoStackEmpty(const UndoStack& stack) {
    return stack.top == nullptr;
}

void pushUndoAction(UndoStack& stack, ActionType type, const Expense& expense, std::size_t index) {
    ActionNode* node = new ActionNode{type, expense, index, stack.top};
    stack.top = node;
}

bool popUndoAction(UndoStack& stack, ActionNode& outAction) {
    if (stack.top == nullptr) {
        return false;
    }

    ActionNode* oldTop = stack.top;
    outAction = *oldTop;
    outAction.next = nullptr;
    stack.top = oldTop->next;
    delete oldTop;
    return true;
}

// --- BudgetState helpers ---

void initBudgetState(BudgetState& state) {
    initExpenseList(state.expenses);
    initUndoStack(state.history);
    state.monthlyLimit = Money{0, 0};
    state.isLimitSet = false;
}

void destroyBudgetState(BudgetState& state) {
    destroyExpenseList(state.expenses);
    destroyUndoStack(state.history);
    state.monthlyLimit = Money{0, 0};
    state.isLimitSet = false;
}