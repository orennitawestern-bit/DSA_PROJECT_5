#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif

#include "ChuyenBay.h"
#include "KhachHang.h"
#include "MayBay.h"
#include "AirlineManager.h"

#include "Utils.h"
#include "ConsoleUI.h"

#include <algorithm>
#include <vector>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <sstream>
#include <cctype>
#include <cstdio>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace {

constexpr const char* MAU_XANH = "\033[1;36m";
constexpr const char* MAU_LUC = "\033[1;32m";
constexpr const char* MAU_DO = "\033[1;31m";
constexpr const char* MAU_VANG = "\033[1;33m";
constexpr const char* MAU_TIM = "\033[1;35m";
constexpr const char* MAU_RESET = "\033[0m";

const char* mau(const char* ma) {
    return ConsoleUI::coMau() ? ma : "";
}

void dongCanGiua(const std::string& noiDung, const char* maMau = "") {
    std::cout << ConsoleUI::leCanGiua(static_cast<int>(noiDung.size()))
              << mau(maMau) << noiDung << mau(MAU_RESET) << '\n';
}

// Cung mot le cho cac truong nhap lieu, khong thay doi form dang nhap cu.
std::string leBieuMau() {
    return ConsoleUI::leCanGiua(58);
}

void baoKetQua(bool thanhCong, const std::string& noiDung) {
    std::cout << '\n';
    dongCanGiua((thanhCong ? "[THANH CONG] " : "[LOI] ") + noiDung,
                thanhCong ? MAU_LUC : MAU_DO);
}

// Dem ky tu UTF-8 (cac chu cai tieng Viet co do rong 1 o console).
std::size_t rongChu(const std::string& value) {
    std::size_t count = 0;
    for (unsigned char c : value) if ((c & 0xC0) != 0x80) ++count;
    return count;
}

std::string canCot(const std::string& value, std::size_t width, bool giua, bool phai) {
    const auto thua = width > rongChu(value) ? width - rongChu(value) : 0;
    const auto trai = giua ? thua / 2 : phai ? thua : 0;
    return std::string(trai, ' ') + value + std::string(thua - trai, ' ');
}

// Bang tu tinh do rong theo du lieu, giu cac cot thang hang.
void inBang(const std::vector<std::string>& tieuDe,
            const std::vector<std::vector<std::string>>& hang) {
    std::vector<std::size_t> rong;
    for (const auto& cot : tieuDe) rong.push_back(rongChu(cot));
    for (const auto& dong : hang)
        for (std::size_t i = 0; i < rong.size(); ++i)
            rong[i] = (std::max)(rong[i], rongChu(dong[i]));
    std::string vien = "+";
    for (auto r : rong) vien += std::string(r + 2, '-') + "+";
    const auto le = ConsoleUI::leCanGiua(static_cast<int>(vien.size()));
    auto inVien = [&] { std::cout << le << mau(MAU_TIM) << vien << mau(MAU_RESET) << '\n'; };
    auto inDong = [&](const std::vector<std::string>& dong, bool dau) {
        std::cout << le << mau(dau ? MAU_XANH : MAU_RESET) << '|';
        for (std::size_t i = 0; i < rong.size(); ++i) {
            const bool so = !dong[i].empty() && std::all_of(dong[i].begin(), dong[i].end(),
                [](unsigned char c) { return std::isdigit(c) != 0; });
            std::cout << ' ' << canCot(dong[i], rong[i], dau, so) << " |";
        }
        std::cout << mau(MAU_RESET) << std::right << '\n';
    };
    std::cout << '\n';
    inVien(); inDong(tieuDe, true); inVien();
    for (const auto& dong : hang) inDong(dong, false);
    if (!hang.empty()) inVien();
    if (hang.empty()) dongCanGiua("(Danh sach rong)", MAU_VANG);
}

std::string nhapDong(const std::string& prompt) {
    std::cout << (prompt.empty() || prompt.front() == ' ' || prompt.find("Username :") != std::string::npos ? "" : leBieuMau())
              << mau(MAU_XANH) << prompt << mau(MAU_RESET);
    std::string input;
    if (!std::getline(std::cin, input)) {
        std::cin.clear();
        std::cout << '\n';
        std::exit(0);
    }
    return Utils::catKhoangTrang(input);
}

// ESC huy bieu mau ngay, khong can bam Enter. Dau vao chuyen huong van doc tung dong.
struct HuyNhap {};

std::string nhapDongHuy(const std::string& prompt) {
    std::cout << leBieuMau() << mau(MAU_XANH) << prompt << mau(MAU_RESET) << std::flush;
    std::string input;
    bool esc = false;
#ifdef _WIN32
    DWORD mode{};
    if (GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode)) {
        std::wstring text;
        for (;;) {
            INPUT_RECORD event{};
            DWORD read = 0;
            if (!ReadConsoleInputW(GetStdHandle(STD_INPUT_HANDLE), &event, 1, &read)) { esc = true; break; }
            if (!read || event.EventType != KEY_EVENT || !event.Event.KeyEvent.bKeyDown) continue;
            const auto& key = event.Event.KeyEvent;
            if (key.wVirtualKeyCode == VK_ESCAPE) { esc = true; break; }
            if (key.wVirtualKeyCode == VK_RETURN) break;
            const int c = key.uChar.UnicodeChar;
            if (c == 8) {
                if (!text.empty()) { text.pop_back(); std::cout << "\b \b" << std::flush; }
            } else if (c >= 32) {
                const wchar_t ch = static_cast<wchar_t>(c);
                text += ch;
                char bytes[4]{};
                const int n = WideCharToMultiByte(CP_UTF8, 0, &ch, 1, bytes, 4, nullptr, nullptr);
                std::cout.write(bytes, n); std::cout.flush();
            }
        }
        if (!text.empty()) {
            const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
            input.resize(n);
            WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &input[0], n, nullptr, nullptr);
        }
        std::cout << '\n';
    } else
#else
    termios oldSettings{};
    if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &oldSettings) == 0) {
        auto settings = oldSettings;
        settings.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
        settings.c_cc[VMIN] = 1; settings.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &settings);
        for (;;) {
            const int c = std::getchar();
            if (c == 27 || c == EOF) { esc = true; break; }
            if (c == 13 || c == 10) break;
            if (c == 8 || c == 127) {
                if (!input.empty()) {
                    while (!input.empty() && (static_cast<unsigned char>(input.back()) & 0xC0) == 0x80) input.pop_back();
                    if (!input.empty()) input.pop_back();
                    std::cout << "\b \b" << std::flush;
                }
            } else if (c >= 32) { input += static_cast<char>(c); std::cout << static_cast<char>(c) << std::flush; }
        }
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
        std::cout << '\n';
    } else
#endif
    {
        if (!std::getline(std::cin, input)) throw HuyNhap{};
        esc = input == "ESC" || input == "\033";
    }
    if (esc) throw HuyNhap{};
    return Utils::catKhoangTrang(input);
}

template <typename Validate>
std::string nhapHopLe(const std::string& prompt, Validate validate) {
    for (;;) {
        const auto value = nhapDongHuy(prompt);
        const std::string error = validate(value);
        if (error.empty()) return value;
        baoKetQua(false, error);
    }
}

const ChuyenBay* nhapChuyenBay(const AirlineManager& quanLy, bool dat = false) {
    const auto code = nhapHopLe("Ma chuyen bay: ", [&](const std::string& value) -> std::string {
        const auto* flight = quanLy.timChuyenBay(value);
        if (value.empty()) return "Ma chuyen bay khong duoc rong.";
        if (!Utils::hopLeMa(value)) return "Ma chuyen bay chi gom chu, so, _ hoac -.";
        if (!flight) return "Ma chuyen bay khong ton tai.";
        if (dat && flight->layTrangThai() == 0) return "Chuyen bay da bi huy.";
        if (dat && flight->layTrangThai() == 3) return "Chuyen bay da hoan tat.";
        if (dat && (flight->layTrangThai() == 2 || flight->laySoGheTrong() == 0)) return "Chuyen bay da het ve.";
        if (dat) {
            int cho = 0;
            quanLy.layHangDoiKhachHang().duyet([&](const KhachHang& k) { if (k.layMaChuyenBay() == value) ++cho; });
            if (static_cast<std::size_t>(cho) >= flight->laySoGheTrong()) return "Khong con ghe de chon.";
        }
        return "";
    });
    return quanLy.timChuyenBay(code);
}

int nhapSo(const std::string& prompt, int minValue, int maxValue) {
    int answer = 0;
    nhapHopLe(prompt, [&](const std::string& input) -> std::string {
        if (!Utils::chuyenSoNguyen(input, answer)) return "Phai nhap so nguyen.";
        if (answer < minValue || answer > maxValue)
            return "Nhap so trong khoang [" + std::to_string(minValue) +
                   ", " + std::to_string(maxValue) + "].";
        return "";
    });
    return answer;
}

// Loi ghi file khong phai loi nhap: giu nguyen tat ca truong, chi thu lai khi nguoi dung yeu cau.
template <typename Action>
void thucHienLai(Action action, const std::string& thanhCong) {
    for (;;) {
        std::string message;
        if (action(message)) { baoKetQua(true, thanhCong); return; }
        baoKetQua(false, message);
        nhapHopLe("Enter: Thu lai thao tac | ESC: Huy: ", [](const std::string& value) {
            return value.empty() ? "" : "Nhan Enter de thu lai hoac ESC de huy.";
        });
    }
}

void tamDung() {
    std::cout << '\n' << ConsoleUI::leCanGiua(25) << mau(MAU_VANG)
              << "Nhan Enter de tiep tuc..." << mau(MAU_RESET) << std::flush;
    std::string input;
    std::getline(std::cin, input);
}

std::string nhapMatKhau(bool& nhanEsc, const std::string& prompt) {
    nhanEsc = false;
    std::cout << prompt << std::flush;
#ifdef _WIN32
    DWORD mode{};
    if (!GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode)) {
        std::string input;
        nhanEsc = !std::getline(std::cin, input) || input == "ESC" || input == "\033";
        return input;
    }
    std::string password;
    while (true) {
        const int c = _getch();
        if (c == 27) { nhanEsc = true; std::cout << '\n'; return ""; }
        if (c == '\r' || c == '\n') { std::cout << '\n'; return password; }
        if (c == 8 || c == 127) {
            if (!password.empty()) {
                password.pop_back();
                std::cout << "\b \b" << std::flush;
            }
        } else if (c >= 32 && c < 127) {
            password.push_back(static_cast<char>(c));
            std::cout << '*' << std::flush;
        }
    }
#else
    if (!isatty(STDIN_FILENO)) {
        std::string input;
        nhanEsc = !std::getline(std::cin, input) || input == "ESC" || input == "\033";
        return input;
    }
    termios oldSettings{};
    if (tcgetattr(STDIN_FILENO, &oldSettings) != 0) return nhapDong("");
    termios newSettings = oldSettings;
    newSettings.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    tcsetattr(STDIN_FILENO, TCSANOW, &newSettings);
    std::string password;
    while (true) {
        const int c = std::getchar();
        if (c == 27 || c == EOF) {
            nhanEsc = true;
            break;
        }
        if (c == '\r' || c == '\n') break;
        if (c == 8 || c == 127) {
            if (!password.empty()) {
                password.pop_back();
                std::cout << "\b \b" << std::flush;
            }
        } else if (c >= 32 && c <= 126) {
            password.push_back(static_cast<char>(c));
            std::cout << '*' << std::flush;
        }
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
    std::cout << '\n';
    return password;    
#endif
}

void hienThiMayBay(const AirlineManager& quanLy) {
    ConsoleUI::tieuDe("DANH SACH MAY BAY");
    std::vector<std::vector<std::string>> hang;
    quanLy.layDanhSachMayBay().duyet([&](const MayBay& mayBay) {
        hang.push_back({mayBay.laySoHieu(), std::to_string(mayBay.laySoCho())});
    });
    inBang({"So hieu may bay", "So cho"}, hang);
}

enum class Ghe { Trong, Cho, DaCap };

std::vector<Ghe> lapSoDo(const AirlineManager& quanLy, const ChuyenBay& flight) {
    std::vector<Ghe> ghe(flight.laySoCho(), Ghe::Trong);
    flight.layDanhSachVe().duyet([&](const Ve& ve) {
        ghe.at(ve.laySoGhe() - 1) = Ghe::DaCap;
    });
    quanLy.layHangDoiKhachHang().duyet([&](const KhachHang& khach) {
        if (khach.layMaChuyenBay() == flight.layMaChuyenBay())
            ghe.at(khach.laySoGhe() - 1) = Ghe::Cho;
    });
    return ghe;
}

const char* mauTrangThai(int trangThai) {
    switch (trangThai) {
        case 0: return MAU_DO;
        case 1: return MAU_LUC;
        case 2: return MAU_VANG;
        case 3: return MAU_XANH;
        default: return MAU_RESET;
    }
}

void hienThiChuyenBay(const AirlineManager& quanLy) {
    ConsoleUI::tieuDe("DANH SACH CHUYEN BAY");
    int rongMa = 10, rongMayBay = 10, rongSanBay = 17;
    quanLy.layDanhSachChuyenBay().duyet([&](const ChuyenBay& flight) {
        rongMa = (std::max)(rongMa, static_cast<int>(flight.layMaChuyenBay().size()));
        rongMayBay = (std::max)(rongMayBay, static_cast<int>(flight.laySoHieuMayBay().size()));
        rongSanBay = (std::max)(rongSanBay, static_cast<int>(rongChu(flight.laySanBayDen())));
    });
    const std::string vien = "+" + std::string(rongMa + 2, '-') + "+"
        + std::string(rongMayBay + 2, '-') + "+------------+"
        + std::string(rongSanBay + 2, '-') + "+-------------+-------+-------+";
    const std::string le = ConsoleUI::leCanGiua(static_cast<int>(vien.size()));
    auto inVien = [&] { std::cout << le << mau(MAU_TIM) << vien << mau(MAU_RESET) << '\n'; };
    std::cout << '\n';
    inVien();
    std::cout << le << mau(MAU_XANH) << std::left
              << "| " << canCot("Ma CB", rongMa, true, false)
              << " | " << canCot("May bay", rongMayBay, true, false)
              << " | " << canCot("Ngay di", 10, true, false)
              << " | " << canCot("San bay den", rongSanBay, true, false)
              << " | " << canCot("Trang thai", 11, true, false)
              << " | " << canCot("Ve", 5, true, false)
              << " | " << canCot("Trong", 5, true, false) << " |" << mau(MAU_RESET) << '\n';
    inVien();
    quanLy.layDanhSachChuyenBay().duyet([&](const ChuyenBay& flight) {
        const auto ghe = lapSoDo(quanLy, flight);
        std::cout << le << "| " << mau(MAU_XANH) << std::left
                  << std::setw(rongMa) << flight.layMaChuyenBay() << mau(MAU_RESET)
                  << " | " << std::setw(rongMayBay) << flight.laySoHieuMayBay()
                  << " | " << std::setw(10) << flight.layNgayKhoiHanh()
                  << " | " << canCot(flight.laySanBayDen(), rongSanBay, false, false)
                  << " | " << mau(mauTrangThai(flight.layTrangThai()))
                  << std::setw(11) << Utils::tenTrangThai(flight.layTrangThai()) << mau(MAU_RESET)
                  << " | " << std::right << std::setw(5) << flight.laySoVe()
                  << " | " << std::setw(5) << std::count(ghe.begin(), ghe.end(), Ghe::Trong) << " |\n";
    });
    inVien();
    if (quanLy.layDanhSachChuyenBay().rong()) dongCanGiua("(Chua co chuyen bay)", MAU_VANG);
    std::cout << '\n';
}

std::string dinhDangSoGhe(int soGhe) {
    std::ostringstream out;
    out << std::setfill('0') << std::setw(4) << soGhe;
    return out.str();
}

void hienThiSoDo(const std::vector<Ghe>& ghe) {
    const std::string chuThich = "[ ] Trong   ( ) Cho duyet   < > Da cap ve";
    std::cout << '\n' << ConsoleUI::leCanGiua(static_cast<int>(chuThich.size()))
              << mau(MAU_LUC) << "[ ] Trong   " << mau(MAU_VANG) << "( ) Cho duyet   "
              << mau(MAU_DO) << "< > Da cap ve" << mau(MAU_RESET) << '\n';
    dongCanGiua("DAU MAY BAY", MAU_XANH);
    const int manHinh = ConsoleUI::rongManHinh();
    const bool coLoiDi = manHinh >= 50;
    const int cot = coLoiDi ? 6 : std::clamp((manHinh - 4) / 7, 1, 5);
    const int rong = cot * 7 + (coLoiDi ? 4 : 0) + 4;
    const std::string le = ConsoleUI::leCanGiua(rong);
    const std::string vien = "+" + std::string(static_cast<std::size_t>(rong - 2), '-') + "+";
    std::cout << le << mau(MAU_TIM) << vien << mau(MAU_RESET) << '\n';
    for (std::size_t i = 0; i < ghe.size(); ++i) {
        const int c = static_cast<int>(i % static_cast<std::size_t>(cot));
        if (c == 0) std::cout << le << mau(MAU_TIM) << "| " << mau(MAU_RESET);
        if (coLoiDi && c == 3) std::cout << "    ";
        const bool trong = ghe[i] == Ghe::Trong;
        const bool cho = ghe[i] == Ghe::Cho;
        std::cout << mau(trong ? MAU_LUC : cho ? MAU_VANG : MAU_DO)
                  << (trong ? '[' : cho ? '(' : '<') << dinhDangSoGhe(static_cast<int>(i + 1))
                  << (trong ? ']' : cho ? ')' : '>') << mau(MAU_RESET) << ' ';
        if (c == cot - 1 || i + 1 == ghe.size()) {
            int thieu = (cot - c - 1) * 7 + (coLoiDi && c < 3 ? 4 : 0);
            std::cout << std::string(static_cast<std::size_t>(thieu), ' ')
                      << mau(MAU_TIM) << " |" << mau(MAU_RESET) << '\n';
        }
    }
    std::cout << le << mau(MAU_TIM) << vien << mau(MAU_RESET) << '\n';
    dongCanGiua("Trong: " + std::to_string(std::count(ghe.begin(), ghe.end(), Ghe::Trong)) +
        " | Cho: " + std::to_string(std::count(ghe.begin(), ghe.end(), Ghe::Cho)) +
        " | Da cap: " + std::to_string(std::count(ghe.begin(), ghe.end(), Ghe::DaCap)), MAU_XANH);
}

void xemChoDaDat(const AirlineManager& quanLy) {
    hienThiChuyenBay(quanLy);
    dongCanGiua("ESC: Quay lai", MAU_VANG);
    const auto* flight = nhapChuyenBay(quanLy);
    ConsoleUI::tieuDe(flight->layMaChuyenBay() + "  >  " + flight->laySanBayDen()
           + "  |  " + flight->layNgayKhoiHanh());
    const auto ghe = lapSoDo(quanLy, *flight);
    hienThiSoDo(ghe);
    for (Ghe loai : {Ghe::Cho, Ghe::DaCap}) {
        std::ostringstream dong;
        dong << (loai == Ghe::Cho ? "Cho duyet" : "Da cap ve") << " ("
             << std::count(ghe.begin(), ghe.end(), loai) << "):";
        for (std::size_t i = 0; i < ghe.size(); ++i) {
            if (ghe[i] != loai) continue;
            const auto so = dinhDangSoGhe(static_cast<int>(i + 1));
            if (static_cast<int>(dong.str().size() + so.size() + 1) > ConsoleUI::rongManHinh()) {
                dongCanGiua(dong.str(), loai == Ghe::Cho ? MAU_VANG : MAU_DO);
                dong.str(""); dong.clear();
            }
            dong << ' ' << so;
        }
        dongCanGiua(dong.str(), loai == Ghe::Cho ? MAU_VANG : MAU_DO);
    }
}

void hienThiKhachHangCho(const AirlineManager& quanLy) {
    ConsoleUI::tieuDe("HANG DOI MUA VE");
    std::vector<std::vector<std::string>> hang;
    quanLy.layHangDoiKhachHang().duyet([&](const KhachHang& khach) {
        hang.push_back({std::to_string(khach.laySoThuTu()), khach.layHoTen(),
            khach.layCmnd(), khach.layMaChuyenBay(), dinhDangSoGhe(khach.laySoGhe())});
    });
    inBang({"STT", "Ho va ten", "CMND/CCCD", "Ma CB", "So ghe"}, hang);
}

void datVe(AirlineManager& quanLy) {
    ConsoleUI::xoaManHinh();
    hienThiChuyenBay(quanLy);
    ConsoleUI::tieuDe("GHI NHAN YEU CAU DAT VE");
    dongCanGiua("ESC: Quay lai", MAU_VANG);
    const ChuyenBay* flight = nhapChuyenBay(quanLy, true);
    const auto code = flight->layMaChuyenBay();
    const auto ghe = lapSoDo(quanLy, *flight);
    hienThiSoDo(ghe);
    int seat;
    for (;;) {
        seat = nhapSo("Chon ghe trong (0 de quay lai): ", 0, flight->laySoCho());
        if (seat == 0) return;
        if (ghe[seat - 1] == Ghe::Trong) break;
        baoKetQua(false, ghe[seat - 1] == Ghe::Cho ? "Ghe " + dinhDangSoGhe(seat) + " dang cho duyet. Chon ghe trong." : "Ghe " + dinhDangSoGhe(seat) + " da cap ve. Chon ghe trong.");
    }
    const std::string cmnd = nhapHopLe("CMND/CCCD (9 hoac 12 chu so): ", [&](const std::string& value) -> std::string {
        if (value.empty()) return "CMND/CCCD khong duoc rong.";
        if (!std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) return "CMND/CCCD chi duoc chua chu so.";
        if (!Utils::hopLeCmnd(value)) return "CMND/CCCD phai co dung 9 hoac 12 chu so.";
        if (flight->daCoKhach(value)) return "Khach da co ve tren chuyen bay.";
        bool trung = false;
        quanLy.layHangDoiKhachHang().duyet([&](const KhachHang& k) {
            if (k.layMaChuyenBay() == code && k.layCmnd() == value) trung = true;
        });
        return trung ? "Khach da co yeu cau cho tren chuyen bay." : "";
    });
    const std::string name = Utils::chuanHoaHoTen(nhapHopLe("Ho ten: ", [](const std::string& value) {
        if (value.empty()) return "Ho ten khong duoc rong.";
        return Utils::hopLeHoTen(value) ? "" : "Ho ten chi gom chu cai va khoang trang (khong nhap so hay ky tu dac biet).";
    }));
    thucHienLai([&](std::string& message) { return quanLy.datVe(code, cmnd, name, seat, message); },
                "Da them vao hang doi. Admin se xu ly va phat hanh ve.");
}

void xuLyDatVe(AirlineManager& quanLy) {
    for (;;) {
        // Lam moi cung man hinh sau khi xac nhan Enter; khong in bang noi tiep.
        ConsoleUI::xoaManHinh();
        hienThiKhachHangCho(quanLy);
        if (quanLy.layHangDoiKhachHang().rong()) dongCanGiua("Hang doi da rong.", MAU_VANG);
        dongCanGiua("THAO TAC HANG DOI", MAU_XANH);
        const auto le = leBieuMau();
        std::cout << le << "1. Duyet yeu cau dau hang va cap ve\n"
                  << le << "2. Huy yeu cau dau hang\n"
                  << le << "0. Quay lai | ESC. Thoat\n";
        const auto option = nhapHopLe("Chon: ", [&](const std::string& value) -> std::string {
            if (value == "0") return "";
            if (value != "1" && value != "2") return "Lua chon khong hop le. Chi nhap 1, 2 hoac 0.";
            if (quanLy.layHangDoiKhachHang().rong()) return "Hang doi rong, khong co yeu cau de xu ly. Chon 0 hoac ESC.";
            return "";
        });
        if (option == "0") return;
        std::string message, maVe;
        const bool result = option == "2" ? quanLy.huyYeuCauDatVe(message)
                                           : quanLy.xuLyDatVe(maVe, message);
        baoKetQua(result, result ? (option == "2" ? "Da huy yeu cau cho dau hang." : "Da cap ve: " + maVe) : message);
        nhapHopLe("Enter: Tiep tuc | ESC: Thoat: ", [](const std::string& value) {
            return value.empty() ? "" : "Nhan Enter de tiep tuc hoac ESC de thoat.";
        });
    }
}

void thongKe(AirlineManager& quanLy) {
    for (;;) {
        const int option = 1 + ConsoleUI::chon(
            "THONG KE", {
                "Danh sach khach theo chuyen bay",
                "So do ghe theo chuyen bay",
                "So chuyen bay cua may bay"},
            "Quay lai");
        if (option == 0) return;
        ConsoleUI::xoaManHinh();
        ConsoleUI::tieuDe(option == 3 ? "THONG KE MAY BAY" : option == 1 ? "DANH SACH KHACH" : "SO DO GHE");
        try {
            if (option == 3) {
                const std::string code = nhapHopLe("So hieu may bay: ", [&](const std::string& value) -> std::string {
                    if (value.empty()) return "So hieu may bay khong duoc rong.";
                    if (!Utils::hopLeMa(value)) return "So hieu may bay chi gom chu, so, _ hoac -.";
                    return quanLy.timMayBay(value) ? "" : "Khong tim thay may bay.";
                });
                inBang({"Noi dung", "So chuyen"}, {
                    {"Da hoan tat (trang thai 3)", std::to_string(quanLy.thongKeSoChuyenBay(code, true))},
                    {"Tong so duoc phan cong", std::to_string(quanLy.thongKeSoChuyenBay(code, false))}});
            } else {
                const ChuyenBay* flight = nhapChuyenBay(quanLy);
                if (option == 1) {
                    std::vector<std::vector<std::string>> hang;
                    flight->layDanhSachVe().duyet([&](const Ve& ve) {
                        hang.push_back({ve.layMaVe(), ve.layHoTen(), ve.layCmnd(), dinhDangSoGhe(ve.laySoGhe())});
                    });
                    inBang({"Ma ve", "Ho va ten", "CMND/CCCD", "So ghe"}, hang);
                } else hienThiSoDo(lapSoDo(quanLy, *flight));
            }
            tamDung();
        } catch (const HuyNhap&) { continue; }
    }
}

void themMayBay(AirlineManager& quanLy) {
    ConsoleUI::tieuDe("THEM MAY BAY");
    std::cout << '\n';
    dongCanGiua("ESC: Quay lai", MAU_VANG);
    const std::string code = nhapHopLe("So hieu may bay moi: ", [&](const std::string& value) -> std::string {
        if (value.empty()) return "So hieu may bay khong duoc rong.";
        if (!Utils::hopLeMa(value)) return "So hieu may bay chi gom chu, so, _ hoac -.";
        return quanLy.timMayBay(value) ? "So hieu may bay da ton tai." : "";
    });
    const int seats = nhapSo("So cho (1..1000): ", 1, 1000);
    thucHienLai([&](std::string& message) { return quanLy.themMayBay(code, seats, message); },
                "Da them may bay.");
}

void themChuyenBay(AirlineManager& quanLy) {
    hienThiMayBay(quanLy);
    ConsoleUI::tieuDe("THEM CHUYEN BAY");
    std::cout << '\n';
    dongCanGiua("ESC: Huy them chuyen bay", MAU_VANG);
    const auto code = nhapHopLe("Ma chuyen bay moi: ", [&](const std::string& value) -> std::string {
        if (value.empty()) return "Ma chuyen bay khong duoc rong.";
        if (!Utils::hopLeMa(value)) return "Ma chuyen bay chi gom chu, so, _ hoac -.";
        return quanLy.timChuyenBay(value) ? "Ma chuyen bay da ton tai." : "";
    });
    const auto plane = nhapHopLe("So hieu may bay: ", [&](const std::string& value) -> std::string {
        if (value.empty()) return "So hieu may bay khong duoc rong.";
        if (!Utils::hopLeMa(value)) return "So hieu may bay chi gom chu, so, _ hoac -.";
        return quanLy.timMayBay(value) ? "" : "So hieu may bay khong ton tai.";
    });
    auto date = nhapHopLe("Ngay khoi hanh (DD-MM-YYYY): ", Utils::loiNgayKhoiHanh);
    const auto arrival = nhapHopLe("San bay den: ", [](const std::string& value) {
        if (value.empty()) return std::string("San bay den khong duoc rong.");
        return Utils::hopLeVanBan(value) ? std::string() : std::string("San bay den khong duoc chua ky tu |.");
    });
    thucHienLai([&](std::string& message) {
        // Neu ngay thay doi khi dang nhap form, chi nhap lai ngay.
        if (!Utils::hopLeNgayKhoiHanh(date)) {
            baoKetQua(false, Utils::loiNgayKhoiHanh(date));
            date = nhapHopLe("Ngay khoi hanh (DD-MM-YYYY): ", Utils::loiNgayKhoiHanh);
        }
        return quanLy.themChuyenBay(code, plane, date, arrival, message);
    }, "Da them chuyen bay.");
}

void hienThiTongQuan(const AirlineManager& quanLy) {
    ConsoleUI::tieuDe("TONG QUAN HE THONG");
    std::size_t soVe = 0;
    quanLy.layDanhSachChuyenBay().duyet([&](const ChuyenBay& flight) {
        soVe += flight.laySoVe();
    });
    const std::string nhan[] = {"MAY BAY", "CHUYEN BAY", "VE DA CAP (HIEN CO)", "KHACH DANG CHO"};
    const std::size_t giaTri[] = {quanLy.layDanhSachMayBay().kichThuoc(),
        quanLy.layDanhSachChuyenBay().kichThuoc(), soVe,
        quanLy.layHangDoiKhachHang().kichThuoc()};
    const char* const mauThe[] = {MAU_XANH, MAU_TIM, MAU_LUC, MAU_VANG};
    constexpr int RONG_THE = 25;
    const int cot = ConsoleUI::rongManHinh() >= 2 * (RONG_THE + 2) + 3 ? 2 : 1;
    if (ConsoleUI::rongManHinh() < RONG_THE + 2) {
        for (int i = 0; i < 4; ++i)
            dongCanGiua(nhan[i] + ": " + std::to_string(giaTri[i]), mauThe[i]);
        return;
    }
    const std::string le = ConsoleUI::leCanGiua(cot * (RONG_THE + 2) + (cot - 1) * 3);
    const std::string vien = "+" + std::string(RONG_THE, '-') + "+";
    auto giuaThe = [RONG_THE](const std::string& chu) {
        const int thua = (std::max)(0, RONG_THE - static_cast<int>(chu.size()));
        return std::string(static_cast<std::size_t>(thua / 2), ' ') + chu + std::string(static_cast<std::size_t>(thua - thua / 2), ' ');
    };
    std::cout << '\n';
    for (int i = 0; i < 4; i += cot) {
        for (int dong = 0; dong < 4; ++dong) {
            std::cout << le;
            for (int j = 0; j < cot; ++j) {
                if (j) std::cout << "   ";
                const int k = i + j;
                std::cout << mau(mauThe[k]);
                if (dong == 0 || dong == 3) std::cout << vien;
                else std::cout << '|' << giuaThe(dong == 1 ? nhan[k] : std::to_string(giaTri[k])) << '|';
                std::cout << mau(MAU_RESET);
            }
            std::cout << '\n';
        }
        std::cout << '\n';
    }
    dongCanGiua("So lieu hien tai tu du lieu he thong.");
}

void menuQuanLy(AirlineManager& quanLy) {
    for (;;) {
        const int option = 1 + ConsoleUI::chon(
            "QUAY QUAN LY", {
                "Xu ly dat ve",
                "Xu ly tra ve",
                "Thong ke",
                "Them may bay",
                "Them chuyen bay",
                "Huy/hoan tat chuyen bay",
                "Danh sach may bay",
                "Danh sach khach dang cho",
                "Tong quan he thong",
                "Danh sach chuyen bay"},
            "Dang xuat");
        if (option == 0) return;
        ConsoleUI::xoaManHinh();
        try {
            if (option == 1) { xuLyDatVe(quanLy); continue; }
            if (option == 2) {
                ConsoleUI::tieuDe("TRA VE");
                dongCanGiua("ESC: Quay lai", MAU_VANG);
                const auto ticket = nhapHopLe("Ma ve can tra: ", [&](const std::string& value) -> std::string {
                    if (value.empty()) return "Ma ve khong duoc rong.";
                    if (!Utils::hopLeMa(value)) return "Ma ve chi gom chu, so, _ hoac -.";
                    std::string message;
                    return quanLy.coTheTraVe(value, message) ? "" : message;
                });
                thucHienLai([&](std::string& message) { return quanLy.traVe(ticket, message); },
                            "Da tra ve, ghe duoc mo lai.");
            }
            if (option == 3) thongKe(quanLy);
            if (option == 4) themMayBay(quanLy);
            if (option == 5) themChuyenBay(quanLy);
            if (option == 6) {
                ConsoleUI::tieuDe("CAP NHAT TRANG THAI");
                dongCanGiua("ESC: Quay lai", MAU_VANG);
                const auto code = nhapHopLe("Ma chuyen bay: ", [&](const std::string& value) -> std::string {
                    if (value.empty()) return "Ma chuyen bay khong duoc rong.";
                    if (!Utils::hopLeMa(value)) return "Ma chuyen bay chi gom chu, so, _ hoac -.";
                    std::string message;
                    return quanLy.coTheCapNhatTrangThai(value, message) ? "" : message;
                });
                const auto statusText = nhapHopLe("0 = Huy, 3 = Hoan tat: ", [](const std::string& value) {
                    return value == "0" || value == "3" ? "" : "Chi nhap 0 hoac 3.";
                });
                const int status = std::stoi(statusText);
                thucHienLai([&](std::string& message) {
                    return quanLy.capNhatTrangThaiChuyenBay(code, status, message);
                }, "Da cap nhat trang thai.");
            }
            if (option == 7) hienThiMayBay(quanLy);
            if (option == 8) hienThiKhachHangCho(quanLy);
            if (option == 9) hienThiTongQuan(quanLy);
            if (option == 10) hienThiChuyenBay(quanLy);
            tamDung();
        } catch (const HuyNhap&) { continue; }
    }
}

// Dem chung so lan sai username/password; ESC khong dat lai bo dem.
bool dangNhapQuanLy(AirlineManager& quanLy, int& soLanSai) {
    constexpr int SO_LAN_TOI_DA = 3;
    ConsoleUI::xoaManHinh();
    ConsoleUI::tieuDe("DANG NHAP HE THONG");
    dongCanGiua("ADMIN LOGIN", MAU_XANH);
    dongCanGiua("ESC: Quay lai", MAU_VANG);

    auto baoLoiDangNhap = [&](const std::string& loi) {
        ++soLanSai;
        baoKetQua(false, loi + " Con " + std::to_string(SO_LAN_TOI_DA - soLanSai) + " lan thu.");
        if (soLanSai >= SO_LAN_TOI_DA) {
            dongCanGiua("Dang nhap sai 3 lan. Chuong trinh se thoat.", MAU_DO);
            return false;
        }
        return true;
    };

    std::string user;
    for (;;) {
        user = nhapDongHuy("Username : ");
        if (quanLy.dungTaiKhoan(user)) break;
        if (!baoLoiDangNhap(user.empty() ? "Username khong duoc rong." : "Sai username.")) return false;
    }
    for (;;) {
        bool esc = false;
        const auto password = nhapMatKhau(esc, leBieuMau() + "Password : ");
        if (esc) throw HuyNhap{};
        if (quanLy.dangNhap(user, password)) break;
        if (!baoLoiDangNhap(password.empty() ? "Password khong duoc rong." : "Sai password.")) return false;
    }
    soLanSai = 0;
    baoKetQua(true, "Dang nhap thanh cong.");
    menuQuanLy(quanLy);
    return true;
}

} // namespace

int main(int argc, char* argv[]) {
    ConsoleUI::khoiTao();
    const std::string folder = (argc >= 2) ? argv[1] : "data";
	std::cout << "Da nap san du lieu. Du lieu duoc luu trong thu muc"<< '\n';
    std::cout << "Nhan Enter de tiep tuc...";
    std::cin.get();
    AirlineManager quanLy(folder);
    std::string info;
    while (!quanLy.docDuLieu(info)) {
        baoKetQua(false, info);
        dongCanGiua("Kiem tra thu muc du lieu, sau do thu lai.", MAU_VANG);
        try {
            nhapHopLe("Enter: Nap lai du lieu | ESC: Thoat: ", [](const std::string& value) {
                return value.empty() ? "" : "Nhan Enter hoac ESC.";
            });
        } catch (const HuyNhap&) { return 1; }
    }
    dongCanGiua(info, MAU_VANG);
    int soLanSaiAdmin = 0;
    for (;;) {
        const int option = 1 + ConsoleUI::chon(
            "SANH KHOI HANH", {
                "Bang chuyen bay",
                "Chon ghe va dat ve",
                "Quay quan ly (dang nhap)",
                "So do khoang khach va danh sach ghe da dat"},
            "Thoat", "", true);
        if (option == 0) break;
        ConsoleUI::xoaManHinh();
        try {
            if (option == 1) hienThiChuyenBay(quanLy);
            if (option == 4) xemChoDaDat(quanLy);
            if (option == 2) datVe(quanLy);
            if (option == 3) {
                if (!dangNhapQuanLy(quanLy, soLanSaiAdmin)) return 0;
                continue;
            }
            tamDung();
        } catch (const HuyNhap&) { continue; }
    }
    ConsoleUI::xoaManHinh();
    dongCanGiua("Tam biet!", MAU_LUC);
    return 0;
}
