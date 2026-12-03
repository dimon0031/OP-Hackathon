#pragma once

#include <cstddef>
#include <ostream>
#include <string>

enum class Category {
    FOOD,
    TRANSPORT,
    STUDY,
    FUN,
    OTHER
};

// Stores monetary values accurately without floating-point rounding errors.
// Invariant: if total kopiyky >= 0, then hryvnias >= 0 and 0 <= kopiyky < 100.
// If total kopiyky < 0, then hryvnias <= 0 and -99 <= kopiyky <= 0 (same sign).
struct Money {
    long long hryvnias = 0;
    int kopiyky = 0;
};

struct Expense {
    int day = 1; // 1..31
    Category category = Category::OTHER;
    Money amount{};
    std::string note; // Latin printable ASCII only; may be empty
};

// Custom dynamic array for storing Expense records.
struct ExpenseList {
    Expense* data = nullptr;
    std::size_t size = 0;
    std::size_t capacity = 0;
};

enum class ActionType {
    ADD,
    REMOVE
};

// Singly linked list node for the Undo stack.
struct ActionNode {
    ActionType type = ActionType::ADD;
    Expense expense{};
    std::size_t index = 0; // 0-based position in ExpenseList where action occurred
    ActionNode* next = nullptr;
};

struct UndoStack {
    ActionNode* top = nullptr;
};

// Aggregated application state passed to UI handlers.
struct BudgetState {
    ExpenseList expenses{};
    UndoStack history{};
    Money monthlyLimit{};
    bool isLimitSet = false;
};

// --- Money operations (implement in src/models.cpp) ---

// Money conversion, normalization and arithmetic throw std::overflow_error if
// the result cannot be represented as long long kopiyky. No signed overflow occurs.

// TODO: Convert Money to total kopiyky: hryvnias * 100 + kopiyky.
long long toKopiyky(Money value);

// TODO: Construct a normalized Money struct from total kopiyky.
// Hint: hryvnias = totalKop / 100; kopiyky = static_cast<int>(totalKop % 100);
Money fromKopiyky(long long totalKop);

// TODO: Normalize fields of value in-place using fromKopiyky(toKopiyky(value)).
void normalizeMoney(Money& value);

// TODO: Implement arithmetic and comparison operators via toKopiyky / fromKopiyky.
Money operator+(Money lhs, Money rhs);
Money operator-(Money lhs, Money rhs);
bool operator==(Money lhs, Money rhs);
bool operator!=(Money lhs, Money rhs);
bool operator<(Money lhs, Money rhs);
bool operator<=(Money lhs, Money rhs);
bool operator>(Money lhs, Money rhs);
bool operator>=(Money lhs, Money rhs);

// --- Stream output operators (implement in src/models.cpp) ---

// TODO: Print Category in uppercase Latin: "FOOD", "TRANSPORT", "STUDY", "FUN", "OTHER".
std::ostream& operator<<(std::ostream& os, Category category);

// TODO: Print Money in format "<hryvnias>.<kopiyky with 2 digits>", e.g. "99.50" or "-200.00".
// Hint: Use std::abs(value.kopiyky) and leading '0' if < 10. Do not leave sticky iomanip flags.
std::ostream& operator<<(std::ostream& os, Money value);

// TODO: Print Expense in readable single-line format:
// "<day> <category> <amount>" if note is empty, or "<day> <category> <amount> <note>" otherwise.
std::ostream& operator<<(std::ostream& os, const Expense& expense);

// --- Dynamic array lifecycle & operations (implement in src/models.cpp) ---

// TODO: Initialize ExpenseList with initialCapacity (e.g. 8): allocate new Expense[initialCapacity],
// set size = 0 and capacity = initialCapacity.
void initExpenseList(ExpenseList& list, std::size_t initialCapacity = 8);

// TODO: Free list.data with delete[] and reset data = nullptr, size = 0, capacity = 0.
void destroyExpenseList(ExpenseList& list);

// TODO: Append expense to the end of list. If size == capacity, allocate a new array
// of size (capacity == 0 ? 8 : capacity * 2), copy existing elements, delete[] old data, update pointers.
void pushBackExpense(ExpenseList& list, const Expense& expense);

// TODO: Insert expense at 0-based index (0 <= index <= list.size). Grow array if size == capacity,
// shift elements [index..size-1] one position right, write expense at index, increment size.
// Return false if index > list.size.
bool insertExpenseAt(ExpenseList& list, std::size_t index, const Expense& expense);

// TODO: Remove element at 0-based index (index < list.size). If outExpense != nullptr, copy removed
// element into *outExpense before shifting elements [index+1..size-1] left and decrementing size.
// Return false if index >= list.size.
bool removeExpenseAt(ExpenseList& list, std::size_t index, Expense* outExpense = nullptr);

// --- Linked-list Undo stack operations (implement in src/models.cpp) ---

// TODO: Set stack.top = nullptr.
void initUndoStack(UndoStack& stack);

// TODO: Pop and delete all nodes in stack until top == nullptr.
void destroyUndoStack(UndoStack& stack);

// TODO: Return true if stack.top == nullptr.
bool isUndoStackEmpty(const UndoStack& stack);

// TODO: Allocate a new ActionNode{type, expense, index, stack.top} and set stack.top to it.
void pushUndoAction(UndoStack& stack, ActionType type, const Expense& expense, std::size_t index);

// TODO: If stack is empty, return false. Otherwise copy top node fields into outAction,
// advance stack.top = oldTop->next, delete oldTop, and return true.
bool popUndoAction(UndoStack& stack, ActionNode& outAction);

// --- BudgetState helpers (implement in src/models.cpp) ---

// TODO: Call initExpenseList and initUndoStack, set monthlyLimit = {0, 0} and isLimitSet = false.
void initBudgetState(BudgetState& state);

// TODO: Call destroyExpenseList and destroyUndoStack to release all dynamic memory before exit.
void destroyBudgetState(BudgetState& state);