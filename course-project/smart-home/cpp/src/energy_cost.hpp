#ifndef ENERGY_COST_HPP
#define ENERGY_COST_HPP

#include "exceptions.hpp"
#include <compare>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace smarthome {

/// Значимый класс: стоимость потреблённой электроэнергии / тарифа.
/// Хранит сумму в копейках для точных вычислений без погрешностей IEEE 754.
/// Демонстрирует перегрузку операторов (+, +=, *, *=, <=>, friend operator<<).
class EnergyCost {
private:
    long long m_kopecks{ 0 };

public:
    EnergyCost() = default;

    explicit EnergyCost(long long rubles, int kopecks = 0)
        : m_kopecks{ rubles * 100 + kopecks } {
        if (rubles < 0 || kopecks < 0 || kopecks >= 100) {
            throw InvalidParameterException(
                "стоимость электроэнергии",
                "рубли должны быть >= 0, а копейки в диапазоне [0; 99].");
        }
    }

    [[nodiscard]] static EnergyCost FromKopecks(long long totalKopecks) {
        if (totalKopecks < 0) {
            throw InvalidParameterException("копейки", "сумма не может быть отрицательной.");
        }
        return EnergyCost{ totalKopecks / 100, static_cast<int>(totalKopecks % 100) };
    }

    [[nodiscard]] long long GetTotalKopecks() const noexcept {
        return m_kopecks;
    }

    EnergyCost& operator+=(EnergyCost other) noexcept {
        m_kopecks += other.m_kopecks;
        return *this;
    }

    EnergyCost& operator*=(int multiplier) {
        if (multiplier < 0) {
            throw InvalidParameterException("множитель стоимости", "не может быть отрицательным.");
        }
        m_kopecks *= multiplier;
        return *this;
    }

    friend EnergyCost operator+(EnergyCost left, EnergyCost right) noexcept {
        left += right;
        return left;
    }

    friend EnergyCost operator*(EnergyCost cost, int multiplier) {
        cost *= multiplier;
        return cost;
    }

    friend EnergyCost operator*(int multiplier, EnergyCost cost) {
        return cost * multiplier;
    }

    auto operator<=>(const EnergyCost&) const = default;

    [[nodiscard]] std::string ToString() const {
        std::ostringstream oss;
        oss << *this;
        return oss.str();
    }

    friend std::ostream& operator<<(std::ostream& out, EnergyCost cost) {
        const long long rub = cost.m_kopecks / 100;
        const long long kop = std::abs(cost.m_kopecks % 100);
        return out << rub << "," << std::setw(2) << std::setfill('0') << kop
                   << std::setfill(' ') << " руб.";
    }
};

} // namespace smarthome

#endif // ENERGY_COST_HPP
