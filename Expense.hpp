#ifndef EXPENSE_HPP
#define EXPENSE_HPP

#include <string>
#include <iostream>
#include <iomanip>

enum class Category {
    FOOD,
    TRANSPORT,
    STUDY,
    FUN,
    OTHER
};

inline std::string categoryToString(Category cat) {
    switch (cat) {
        case Category::FOOD: return "FOOD";
        case Category::TRANSPORT: return "TRANSPORT";
        case Category::STUDY: return "STUDY";
        case Category::FUN: return "FUN";
        case Category::OTHER: return "OTHER";
    }
    return "UNKNOWN";
}

struct Expense {
    int day{0};
    Category category{Category::OTHER};
    double amount{0.0};
    std::string note;
};

// operator<< for Category
inline std::ostream& operator<<(std::ostream& os, const Category& cat) {
    os << categoryToString(cat);
    return os;
}

// operator<< for Expense
inline std::ostream& operator<<(std::ostream& os, const Expense& exp) {
    std::ios_base::fmtflags origFlags = os.flags();
    std::streamsize origPrec = os.precision();

    os << "День: " << std::setw(2) << exp.day
       << " | Категорія: " << std::setw(9) << std::left << categoryToString(exp.category) << std::right
       << " | Сума: " << std::fixed << std::setprecision(2) << std::setw(8) << exp.amount
       << " грн | Примітка: " << exp.note;

    os.flags(origFlags);
    os.precision(origPrec);
    return os;
}

#endif // EXPENSE_HPP
