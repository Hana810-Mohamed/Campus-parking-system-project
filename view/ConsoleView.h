#pragma once
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include "../services/Util.h"

struct InputClosed {};   // thrown when stdin ends

// VIEW: only input/output.
class ConsoleView {
public:
    void line(const std::string& s = "") const { std::cout << s << "\n"; }
    void header(const std::string& t) const { std::cout << "\n=== " << t << " ===\n"; }

    std::string prompt(const std::string& label) const {
        std::cout << label << ": " << std::flush;
        std::string s;
        if (!std::getline(std::cin, s)) throw InputClosed();
        return util::trim(s);
    }
    int promptInt(const std::string& label) const {          // -1 on invalid input
        std::string s = prompt(label);
        try { size_t pos; int v = std::stoi(s, &pos); return pos == s.size() ? v : -1; }
        catch (...) { return -1; }
    }
    bool confirm(const std::string& label) const {
        std::string s = prompt(label + " (y/n)");
        return !s.empty() && (s[0] == 'y' || s[0] == 'Y');
    }
    // Prints a numbered menu, returns the choice (0 = back), or -1 if invalid.
    int menu(const std::string& title, const std::vector<std::string>& items) const {
        header(title);
        for (size_t i = 0; i < items.size(); ++i) std::cout << std::right << std::setw(2) << (i + 1) << ". " << items[i] << "\n";
        std::cout << " 0. Back / Logout\n";
        int c = promptInt("Choose");
        if (c < 0 || c > (int)items.size()) { line("Invalid choice."); return -1; }
        return c;
    }
    void table(const std::vector<std::string>& heads, const std::vector<std::vector<std::string>>& rows) const {
        if (rows.empty()) { line("(nothing to show)"); return; }
        std::vector<size_t> w(heads.size());
        for (size_t i = 0; i < heads.size(); ++i) w[i] = heads[i].size();
        for (auto& r : rows) for (size_t i = 0; i < r.size() && i < w.size(); ++i) w[i] = std::max(w[i], r[i].size());
        auto print = [&](const std::vector<std::string>& r) {
            for (size_t i = 0; i < w.size(); ++i) std::cout << std::left << std::setw((int)w[i] + 2) << (i < r.size() ? r[i] : "");
            std::cout << "\n";
        };
        print(heads);
        size_t total = 0; for (auto x : w) total += x + 2;
        std::cout << std::string(total, '-') << "\n";
        for (auto& r : rows) print(r);
    }
};
