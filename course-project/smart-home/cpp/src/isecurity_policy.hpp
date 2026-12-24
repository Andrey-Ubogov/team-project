#ifndef ISECURITY_POLICY_HPP
#define ISECURITY_POLICY_HPP

#include <iostream>
#include <string>
#include <string_view>

namespace smarthome {

/// Интерфейс стратегии реагирования на тревогу (паттерн Strategy).
class ISecurityPolicy {
public:
    virtual ~ISecurityPolicy() = default;

    [[nodiscard]] virtual std::string_view GetPolicyName() const noexcept = 0;
    [[nodiscard]] virtual std::string OnAlarm(std::string_view deviceName, int severity) const = 0;
};

/// Стандартная дневная политика охраны.
class StandardSecurityPolicy : public ISecurityPolicy {
public:
    [[nodiscard]] std::string_view GetPolicyName() const noexcept override {
        return "Стандартный режим (Дневной)";
    }

    [[nodiscard]] std::string OnAlarm(std::string_view deviceName, int severity) const override {
        std::string msg = "[StandardSecurity] Предупреждение от '" + std::string(deviceName) +
                          "' (уровень " + std::to_string(severity) + "): включён свет и подан мягкий сигнал.";
        std::cout << "  " << msg << "\n";
        return msg;
    }
};

/// Усиленная политика охраны периметра.
class StrictSecurityPolicy : public ISecurityPolicy {
public:
    [[nodiscard]] std::string_view GetPolicyName() const noexcept override {
        return "Усиленный режим (Охрана периметра)";
    }

    [[nodiscard]] std::string OnAlarm(std::string_view deviceName, int severity) const override {
        std::string msg = "[StrictSecurity] ТРЕВОГА от '" + std::string(deviceName) +
                          "' (уровень " + std::to_string(severity) + "): двери заблокированы, сирена 105 дБ!";
        std::cout << "  " << msg << "\n";
        return msg;
    }
};

/// Тихий ночной режим (только беззвучные push-уведомления).
class SilentSecurityPolicy : public ISecurityPolicy {
public:
    [[nodiscard]] std::string_view GetPolicyName() const noexcept override {
        return "Ночной тихий режим (Push-уведомления)";
    }

    [[nodiscard]] std::string OnAlarm(std::string_view deviceName, int severity) const override {
        std::string msg = "[SilentSecurity] Беззвучное оповещение от '" + std::string(deviceName) +
                          "' (уровень " + std::to_string(severity) + "): отправлено push-уведомление владельцу.";
        std::cout << "  " << msg << "\n";
        return msg;
    }
};

} // namespace smarthome

#endif // ISECURITY_POLICY_HPP
