#include "models.hpp"

#include <cstdlib>

namespace {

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
    return value.hryvnias * 100LL + static_cast<long long>(value.kopiyky);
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
    return fromKopiyky(toKopiyky(lhs) + toKopiyky(rhs));
}

Money operator-(Money lhs, Money rhs) {
    return fromKopiyky(toKopiyky(lhs) - toKopiyky(rhs));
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