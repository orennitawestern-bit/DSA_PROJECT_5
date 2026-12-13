#include "Utils.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <codecvt>
#include <locale>

namespace Utils {

std::string catKhoangTrang(const std::string& value) {
    const std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const std::size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

bool hopLeVanBan(const std::string& value) {
    const std::string trimmed = catKhoangTrang(value);
    return !trimmed.empty() && trimmed.find_first_of("|\r\n") == std::string::npos;
}

bool hopLeMa(const std::string& value) {
    if (value.empty()) return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return std::isalnum(c) != 0 || c == '_' || c == '-';
    });
}

bool hopLeCmnd(const std::string& value) {
    if (value.size() != 9 && value.size() != 12) return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

std::string loiNgay(const std::string& date) {
    if (date.empty()) return "Ngay khoi hanh khong duoc rong.";
    if (date.size() != 10 || date[2] != '-' || date[5] != '-')
        return "Sai dinh dang ngay. Nhap DD-MM-YYYY (vi du 01-12-2026).";
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i != 2 && i != 5 && !std::isdigit(static_cast<unsigned char>(date[i])))
            return "Ngay, thang, nam phai la chu so (DD-MM-YYYY).";
    }
    const int day = std::stoi(date.substr(0, 2));
    const int month = std::stoi(date.substr(3, 2));
    const int year = std::stoi(date.substr(6, 4));
    if (year < 1) return "Nam phai lon hon 0.";
    if (month < 1 || month > 12) return "Thang phai tu 01 den 12.";
    const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    const int maxDay = days[month] + ((month == 2 && leap) ? 1 : 0);
    if (day < 1 || day > maxDay)
        return "Ngay phai tu 01 den " + std::to_string(maxDay) +
               " trong thang " + date.substr(3, 2) + " nam " + date.substr(6, 4) + ".";
    return "";
}

bool hopLeNgay(const std::string& date) { return loiNgay(date).empty(); }

// Chap nhan ngay cu YYYY-MM-DD khi doc file, nhung nhap moi chi dung DD-MM-YYYY.
std::string chuanHoaNgayLuu(const std::string& value) {
    if (hopLeNgay(value)) return value;
    if (value.size() == 10 && value[4] == '-' && value[7] == '-') {
        const auto date = value.substr(8, 2) + "-" + value.substr(5, 2) + "-" + value.substr(0, 4);
        if (hopLeNgay(date)) return date;
    }
    return "";
}

namespace {
const std::u32string CHU_THUONG = U"abcdefghijklmnopqrstuvwxyz\u00E0\u00E1\u1EA3\u00E3\u1EA1\u0103\u1EB1\u1EAF\u1EB3\u1EB5\u1EB7\u00E2\u1EA7\u1EA5\u1EA9\u1EAB\u1EAD\u00E8\u00E9\u1EBB\u1EBD\u1EB9\u00EA\u1EC1\u1EBF\u1EC3\u1EC5\u1EC7\u00EC\u00ED\u1EC9\u0129\u1ECB\u00F2\u00F3\u1ECF\u00F5\u1ECD\u00F4\u1ED3\u1ED1\u1ED5\u1ED7\u1ED9\u01A1\u1EDD\u1EDB\u1EDF\u1EE1\u1EE3\u00F9\u00FA\u1EE7\u0169\u1EE5\u01B0\u1EEB\u1EE9\u1EED\u1EEF\u1EF1\u1EF3\u00FD\u1EF7\u1EF9\u1EF5\u0111";
const std::u32string CHU_HOA = U"ABCDEFGHIJKLMNOPQRSTUVWXYZ\u00C0\u00C1\u1EA2\u00C3\u1EA0\u0102\u1EB0\u1EAE\u1EB2\u1EB4\u1EB6\u00C2\u1EA6\u1EA4\u1EA8\u1EAA\u1EAC\u00C8\u00C9\u1EBA\u1EBC\u1EB8\u00CA\u1EC0\u1EBE\u1EC2\u1EC4\u1EC6\u00CC\u00CD\u1EC8\u0128\u1ECA\u00D2\u00D3\u1ECE\u00D5\u1ECC\u00D4\u1ED2\u1ED0\u1ED4\u1ED6\u1ED8\u01A0\u1EDC\u1EDA\u1EDE\u1EE0\u1EE2\u00D9\u00DA\u1EE6\u0168\u1EE4\u01AF\u1EEA\u1EE8\u1EEC\u1EEE\u1EF0\u1EF2\u00DD\u1EF6\u1EF8\u1EF4\u0110";
}

bool hopLeHoTen(const std::string& value) {
    try {
        std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> cv;
        const auto chars = cv.from_bytes(catKhoangTrang(value));
        bool coChu = false;
        for (char32_t c : chars) {
            if (c == U' ' || c == U'\t') continue;
            if (CHU_THUONG.find(c) == std::u32string::npos &&
                CHU_HOA.find(c) == std::u32string::npos) return false;
            coChu = true;
        }
        return coChu;
    } catch (...) { return false; }
}

std::string chuanHoaHoTen(const std::string& value) {
    try {
        std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> cv;
        std::u32string result;
        bool dauTu = true;
        for (char32_t c : cv.from_bytes(catKhoangTrang(value))) {
            if (c == U' ' || c == U'\t') { dauTu = true; continue; }
            if (dauTu && !result.empty()) result += U' ';
            const auto i = CHU_THUONG.find(c);
            const auto j = CHU_HOA.find(c);
            if (dauTu && i != std::u32string::npos) c = CHU_HOA[i];
            if (!dauTu && j != std::u32string::npos) c = CHU_THUONG[j];
            result += c;
            dauTu = false;
        }
        return cv.to_bytes(result);
    } catch (...) { return catKhoangTrang(value); }
}

std::string loiNgayKhoiHanh(const std::string& value) {
    const auto error = loiNgay(value);
    if (!error.empty()) return error;
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    if (!local) return "Khong doc duoc ngay hien tai cua may.";
    char today[16]{};
    if (!std::strftime(today, sizeof(today), "%Y-%m-%d", local))
        return "Khong doc duoc ngay hien tai cua may.";
    const auto iso = value.substr(6, 4) + "-" + value.substr(3, 2) + "-" + value.substr(0, 2);
    if (iso < today) return "Ngay khoi hanh khong duoc truoc hom nay (" +
        chuanHoaNgayLuu(today) + ").";
    return "";
}

bool hopLeNgayKhoiHanh(const std::string& value) { return loiNgayKhoiHanh(value).empty(); }

bool chuyenSoNguyen(const std::string& value, int& result) {
    const std::string s = catKhoangTrang(value);
    if (s.empty()) return false;
    try {
        std::size_t length = 0;
        const int parsed = std::stoi(s, &length);
        if (length != s.size()) return false;
        result = parsed;
        return true;
    } catch (...) {
        return false;
    }
}

std::vector<std::string> tachChuoi(const std::string& line, char separator) {
    std::vector<std::string> tokens;
    std::string token;
    for (char c : line) {
        if (c == separator) {
            tokens.push_back(token);
            token.clear();
        } else token.push_back(c);
    }
    tokens.push_back(token);
    return tokens;
}

std::string tenTrangThai(int trangThai) {
    switch (trangThai) {
        case 0: return "Huy chuyen";
        case 1: return "Con ve";
        case 2: return "Het ve";
        case 3: return "Hoan tat";
        default: return "Khong ro";
    }
}

} // namespace Utils
