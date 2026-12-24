#ifndef SMART_ANALYTICS_HPP
#define SMART_ANALYTICS_HPP

#include "domain_types.hpp"
#include "energy_cost.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <numeric>
#include <ranges>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace smarthome {

/// Фиксированная таблица суточных базовых тарифов (std::array, ЛР 7).
inline const std::array<EnergyCost, 3> ZONE_TARIFFS{
    EnergyCost{ 3, 50 }, // Eco
    EnergyCost{ 6, 0  }, // Standard
    EnergyCost{ 9, 20 }  // Comfort
};

[[nodiscard]] inline EnergyCost DailyTariff(TariffZone zone) noexcept {
    return ZONE_TARIFFS[static_cast<std::size_t>(zone)];
}

/// Запись события телеметрии и энергопотребления.
struct DeviceEvent {
    std::string roomName{};
    std::string deviceName{};
    int powerWatts{ 0 };
    int alertLevel{ 0 };
    bool acknowledged{ false };
};

/// Подсчёт суммарной стоимости через std::span (без копирования контейнера, ЛР 7).
[[nodiscard]] inline EnergyCost TotalEnergyCost(std::span<const EnergyCost> costs) noexcept {
    EnergyCost total{};
    for (const EnergyCost& item : costs) {
        total += item;
    }
    return total;
}

/// Действия автоматизации как алгебраический тип std::variant (ЛР 7).
struct PushAlert {
    std::string recipient{};
    std::string message{};
};

struct SirenAlarm {
    int volumeDb{ 95 };
    int durationSec{ 20 };
};

struct PowerCutoff {
    std::string zoneName{};
    EnergyCost savedPerDay{};
};

using AutomationAction = std::variant<PushAlert, SirenAlarm, PowerCutoff>;

/// Шаблонный агрегатор лямбд для std::visit.
template <class... Ts>
struct Overloaded : Ts... {
    using Ts::operator()...;
};
template <class... Ts>
Overloaded(Ts...) -> Overloaded<Ts...>;

/// Монитор нагрузки, демонстрирующий захват [this] в лямбде.
class AutomationMonitor {
private:
    int m_wattThreshold{ 500 };

public:
    explicit AutomationMonitor(int wattThreshold) noexcept
        : m_wattThreshold(wattThreshold) {
    }

    [[nodiscard]] int GetWattThreshold() const noexcept { return m_wattThreshold; }

    [[nodiscard]] std::size_t CountHighLoadEvents(const std::vector<DeviceEvent>& events) const {
        return static_cast<std::size_t>(std::ranges::count_if(events, [this](const DeviceEvent& ev) {
            return ev.powerWatts >= m_wattThreshold;
        }));
    }
};

/// Калькулятор тарифов с динамической сменой стратегии расчёта через std::function (ЛР 7).
class TariffCalculator {
private:
    std::string m_ruleName{ "Стандартный (6,00 руб./кВт*ч)" };
    std::function<EnergyCost(int)> m_rule;

public:
    TariffCalculator()
        : m_rule([](int wattHours) {
            // 6 руб/кВт*ч = 0.6 копейки за Вт*ч -> упрощённо (wattHours * 6) / 10 коп.
            return EnergyCost::FromKopecks(static_cast<long long>(wattHours) * 6 / 10);
        }) {
    }

    void SetRule(std::string ruleName, std::function<EnergyCost(int)> newRule) {
        m_ruleName = std::move(ruleName);
        m_rule = std::move(newRule);
    }

    [[nodiscard]] std::string_view GetRuleName() const noexcept { return m_ruleName; }

    [[nodiscard]] EnergyCost CalculateForWattHours(int wattHours) const {
        if (!m_rule || wattHours <= 0) {
            return EnergyCost{};
        }
        return m_rule(wattHours);
    }
};

} // namespace smarthome

#endif // SMART_ANALYTICS_HPP
