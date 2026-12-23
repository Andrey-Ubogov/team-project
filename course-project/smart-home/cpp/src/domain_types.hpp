#ifndef DOMAIN_TYPES_HPP
#define DOMAIN_TYPES_HPP

#include <string_view>

namespace smarthome {

/// Роль пользователя в доме (соответствует актёрам на диаграмме вариантов использования).
enum class UserRole {
    Resident, // Жилец
    Owner     // Владелец
};

/// Физическое и сетевое состояние устройства (Правила 1 и 3 предметной области).
enum class DeviceStatus {
    Active,      // Активен
    Off,         // Выключен
    Faulty,      // Неисправен
    Unavailable  // Недоступен (офлайн / отказ связи)
};

/// Режим работы центрального хаба (Сценарий 3).
enum class HubMode {
    Normal,    // Штатный
    Emergency  // Аварийный
};

/// Уровень важности уведомления.
enum class AlertLevel {
    Info,
    Warning,
    Urgent
};

/// Тарифная зона энергопотребления.
enum class TariffZone {
    Eco = 0,
    Standard = 1,
    Comfort = 2
};

[[nodiscard]] constexpr std::string_view ToString(UserRole role) noexcept {
    switch (role) {
        case UserRole::Resident: return "Жилец";
        case UserRole::Owner:    return "Владелец";
    }
    return "Неизвестно";
}

[[nodiscard]] constexpr std::string_view ToString(DeviceStatus status) noexcept {
    switch (status) {
        case DeviceStatus::Active:      return "Активен";
        case DeviceStatus::Off:         return "Выключен";
        case DeviceStatus::Faulty:      return "Неисправен";
        case DeviceStatus::Unavailable: return "Недоступен";
    }
    return "Неизвестно";
}

[[nodiscard]] constexpr std::string_view ToString(HubMode mode) noexcept {
    switch (mode) {
        case HubMode::Normal:    return "Штатный";
        case HubMode::Emergency: return "Аварийный";
    }
    return "Неизвестно";
}

[[nodiscard]] constexpr std::string_view ToString(AlertLevel level) noexcept {
    switch (level) {
        case AlertLevel::Info:    return "ИНФО";
        case AlertLevel::Warning: return "ПРЕДУПРЕЖДЕНИЕ";
        case AlertLevel::Urgent:  return "СРОЧНО";
    }
    return "ИНФО";
}

} // namespace smarthome

#endif // DOMAIN_TYPES_HPP
