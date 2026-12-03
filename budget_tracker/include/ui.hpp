#pragma once

#include "models.hpp"

// --- Formatting & display helpers (implement in src/ui.cpp) ---

// TODO: Print the English menu header and options:
// 1. Add expense (step-by-step)
// 2. Add expense (single line)
// 3. Show all expenses
// 4. Summary by category
// 5. Search by note
// 6. Show largest expense
// 7. Monthly budget check
// 8. Total for date range
// 9. Delete expense by number
// 10. Undo last action
// 0. Exit
void printMainMenu();

// TODO (Menu 3): Print all expenses as a formatted ASCII table with 1-based row numbers (#),
// Day, Category, Amount, and Note, followed by the total sum at the bottom.
// If list is empty, print "No expenses recorded yet."
void printExpensesTable(const ExpenseList& list);

// --- Menu action handlers (implement in src/ui.cpp) ---

// TODO (Menu 1): Call readExpenseStepByStep(). On success, record index = state.expenses.size,
// call pushBackExpense(), pushUndoAction(state.history, ActionType::ADD, expense, index),
// and print confirmation in English.
void handleAddStepByStep(BudgetState& state);

// TODO (Menu 2): Prompt for a single line ("Format: <day> <category> <amount> [note]"),
// call parseExpenseLine(). If invalid, print the returned error explanation without crashing.
// If valid, pushBackExpense(), pushUndoAction(..., ActionType::ADD, ...), and confirm.
void handleAddSingleLine(BudgetState& state);

// TODO (Menu 3): Call printExpensesTable(state.expenses).
void handleShowAllExpenses(const BudgetState& state);

// TODO (Menu 4): Call calculateCategoryBreakdown() and print each category's total and percentage
// formatted to 1 decimal place (e.g. "FOOD: 420.00 (35.0%)"), plus overall total.
void handleShowCategoryStats(const BudgetState& state);

// TODO (Menu 5): Prompt for search substring (Latin printable ASCII). Allocate temporary
// std::size_t* matches = new std::size_t[state.expenses.size], call findExpensesByNote(),
// print matching rows (with 1-based numbers) or "No matching expenses found.", then delete[] matches.
void handleSearchByNote(const BudgetState& state);

// TODO (Menu 6): Call findMaxExpenseIndex(). If list is empty, print "No expenses recorded yet."
// Otherwise print the largest expense amount, note, day, and category.
void handleShowMaxExpense(const BudgetState& state);

// TODO (Menu 7): Prompt user for monthly budget limit (> 0.00) via readPositiveMoney(),
// save into state.monthlyLimit and set state.isLimitSet = true.
// Call evaluateMonthlyBudget() and print either:
// - "Within budget. Remaining: <difference>" (when spent <= limit, including exact match 0.00)
// - "Budget exceeded by: <difference>" (when spent > limit)
void handleSetAndCheckBudget(BudgetState& state);

// TODO (Menu 8): Prompt for start day A (1..31) and end day B (1..31) via readIntInRange().
// If A > B, print an error ("Start day cannot be greater than end day.") and return.
// Call sumExpensesInRangeRecursive(state.expenses, A, B) and print the total.
void handleShowPeriodSum(const BudgetState& state);

// TODO (Menu 9): If state.expenses is empty, print "No expenses to delete." and return.
// Show table (or prompt for 1-based number in [1..state.expenses.size]) via readIntInRange().
// Convert to 0-based index = num - 1, call removeExpenseAt(..., &removed),
// pushUndoAction(state.history, ActionType::REMOVE, removed, index), and print confirmation.
void handleDeleteExpense(BudgetState& state);

// TODO (Menu 10): Call popUndoAction(state.history, action).
// If false, print "Nothing to undo." and return.
// If action.type == ActionType::ADD: call removeExpenseAt(state.expenses, action.index).
// If action.type == ActionType::REMOVE: call insertExpenseAt(state.expenses, action.index, action.expense).
// Print what was undone and the updated total (plus budget status if state.isLimitSet is true).
void handleUndoLastAction(BudgetState& state);

// TODO (Main loop): Initialize BudgetState, loop printing menu and reading choice [0..10]
// via readIntInRange(), dispatch to handlers 1..10, and on 0 (or EOF) destroyBudgetState() and exit.
void runApp();