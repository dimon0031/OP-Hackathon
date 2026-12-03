#ifndef COLORS_HPP
#define COLORS_HPP

#include "Expense.hpp"
#include <string>

namespace Color {
    // Text formatting
    inline constexpr const char* RESET         = "\033[0m";
    inline constexpr const char* BOLD          = "\033[1m";
    inline constexpr const char* DIM           = "\033[2m";
    inline constexpr const char* ITALIC        = "\033[3m";
    inline constexpr const char* UNDERLINE     = "\033[4m";

    // Standard foreground colors
    inline constexpr const char* BLACK         = "\033[30m";
    inline constexpr const char* RED           = "\033[31m";
    inline constexpr const char* GREEN         = "\033[32m";
    inline constexpr const char* YELLOW        = "\033[33m";
    inline constexpr const char* BLUE          = "\033[34m";
    inline constexpr const char* MAGENTA       = "\033[35m";
    inline constexpr const char* CYAN          = "\033[36m";
    inline constexpr const char* WHITE         = "\033[37m";

    // Bright foreground colors
    inline constexpr const char* BRIGHT_BLACK  = "\033[90m"; // Gray
    inline constexpr const char* BRIGHT_RED    = "\033[91m";
    inline constexpr const char* BRIGHT_GREEN  = "\033[92m";
    inline constexpr const char* BRIGHT_YELLOW = "\033[93m";
    inline constexpr const char* BRIGHT_BLUE   = "\033[94m";
    inline constexpr const char* BRIGHT_MAGENTA= "\033[95m";
    inline constexpr const char* BRIGHT_CYAN   = "\033[96m";
    inline constexpr const char* BRIGHT_WHITE  = "\033[97m";

    // Background colors
    inline constexpr const char* BG_BLACK      = "\033[40m";
    inline constexpr const char* BG_RED        = "\033[41m";
    inline constexpr const char* BG_GREEN      = "\033[42m";
    inline constexpr const char* BG_YELLOW     = "\033[43m";
    inline constexpr const char* BG_BLUE       = "\033[44m";
    inline constexpr const char* BG_MAGENTA    = "\033[45m";
    inline constexpr const char* BG_CYAN       = "\033[46m";
    inline constexpr const char* BG_DARK_GRAY  = "\033[100m";

    // Helper functions for category colors
    inline const char* getCategoryColor(Category cat) {
        switch (cat) {
            case Category::FOOD:      return BRIGHT_GREEN;   // Green for food
            case Category::TRANSPORT: return BRIGHT_CYAN;    // Cyan for transport
            case Category::STUDY:     return BRIGHT_YELLOW;  // Yellow for study/education
            case Category::FUN:       return BRIGHT_MAGENTA; // Magenta for entertainment
            case Category::OTHER:     return BRIGHT_WHITE;   // White for other
        }
        return WHITE;
    }

    inline const char* getCategoryBgColor(Category cat) {
        switch (cat) {
            case Category::FOOD:      return BG_GREEN;
            case Category::TRANSPORT: return BG_CYAN;
            case Category::STUDY:     return BG_YELLOW;
            case Category::FUN:       return BG_MAGENTA;
            case Category::OTHER:     return BG_DARK_GRAY;
        }
        return BG_DARK_GRAY;
    }
}

#endif // COLORS_HPP
