// InputUtils.cpp
#include "InputUtils.h"

#include <cctype>
#include <iostream>

namespace {

std::string trim(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r");
    return s.substr(first, last - first + 1);
}

// Het du lieu vao (Ctrl+Z / Ctrl+D): dung lai de tranh lap vo han.
bool inputClosed() { return !std::cin; }

}  // namespace

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return trim(line);
}

std::string readNonEmpty(const std::string& prompt, size_t capacity) {
    while (true) {
        std::string s = readLine(prompt);
        if (inputClosed()) return s;
        if (s.empty()) {
            std::cout << "  -> Khong duoc de trong.\n";
        } else if (s.size() >= capacity) {
            std::cout << "  -> Toi da " << capacity - 1 << " ky tu.\n";
        } else {
            return s;
        }
    }
}

int readInt(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::string s = readLine(prompt);
        if (inputClosed()) return minValue;
        try {
            size_t parsed = 0;
            int value = std::stoi(s, &parsed);
            if (parsed == s.size() && value >= minValue && value <= maxValue) return value;
        } catch (const std::exception&) {
            // khong phai so -> nhap lai
        }
        std::cout << "  -> Nhap so tu " << minValue << " den " << maxValue << ".\n";
    }
}

Date readDate(const std::string& prompt) {
    while (true) {
        std::string s = readLine(prompt + " (dd/mm/yyyy, Enter = hom nay): ");
        if (s.empty() || inputClosed()) return today();
        Date d;
        if (parseDate(s, d)) return d;
        std::cout << "  -> Ngay khong hop le.\n";
    }
}

bool isValidEmail(const std::string& email) {
    size_t at = email.find('@');
    return at != std::string::npos && at > 0 && email.find('.', at) != std::string::npos;
}

bool isValidPhone(const std::string& phone) {
    if (phone.size() < 9) return false;
    for (char c : phone)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    return true;
}

std::string readEmail(const std::string& prompt, size_t capacity) {
    while (true) {
        std::string s = readNonEmpty(prompt, capacity);
        if (inputClosed() || isValidEmail(s)) return s;
        std::cout << "  -> Email khong hop le (vd: ten@gmail.com).\n";
    }
}

std::string readPhone(const std::string& prompt, size_t capacity) {
    while (true) {
        std::string s = readNonEmpty(prompt, capacity);
        if (inputClosed() || isValidPhone(s)) return s;
        std::cout << "  -> SDT chi gom chu so, toi thieu 9 so.\n";
    }
}

bool confirm(const std::string& prompt) {
    std::string s = readLine(prompt + " (y/n): ");
    return s == "y" || s == "Y";
}

void waitForEnter() {
    readLine("\nNhan Enter de tiep tuc...");
}
