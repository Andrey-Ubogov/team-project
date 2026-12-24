#ifndef BASE_DEVICE_HPP
#define BASE_DEVICE_HPP

#include "domain_types.hpp"
#include "exceptions.hpp"
#include <iostream>
#include <memory>
#include <string>
#include <string_view>

namespace smarthome {

/// Абстрактный базовый класс «Устройство» (двухуровневая иерархия из диаграммы классов).
/// Инкапсулирует ID, название, статус, уровень заряда (Правило 5) и привязку к комнате (Правило 4).
/// Поддерживает паттерн Prototype через виртуальный метод Clone().
class BaseDevice {
private:
    inline static int s_deviceCounter{ 0 };

    int m_id;
    std::string m_name;
    DeviceStatus m_status{ DeviceStatus::Active };
    int m_batteryLevel{ 100 };
    std::string m_roomName{};

protected:
    [[nodiscard]] std::string FormatHeader() const;

    void EnsureAvailableForWork() const {
        if (!IsAvailableForWork()) {
            throw DeviceOfflineException(
                m_name,
                "устройство не может выполнять команды в статусе '" +
                std::string(ToString(m_status)) + "' (Правило 1).");
        }
    }

public:
    static int NextId() noexcept { return ++s_deviceCounter; }
    static int GetTotalCreatedCount() noexcept { return s_deviceCounter; }

    BaseDevice(std::string_view name, int batteryLevel = 100);
    BaseDevice(const BaseDevice& other);
    BaseDevice(BaseDevice&& other) noexcept = default;
    BaseDevice& operator=(const BaseDevice& other);
    BaseDevice& operator=(BaseDevice&& other) noexcept = default;

    virtual ~BaseDevice() noexcept = default;

    /// Опрос устройства центральным хабом (Сценарий 2).
    [[nodiscard]] virtual bool RespondToPoll();

    void MarkUnavailable() noexcept { m_status = DeviceStatus::Unavailable; }
    void MarkFaulty() noexcept { m_status = DeviceStatus::Faulty; }
    void PowerOffDevice() noexcept { m_status = DeviceStatus::Off; }
    void RestoreOnline();

    /// Проверка Правила 1: запрет работы в статусах Выключен, Неисправен, Недоступен.
    [[nodiscard]] bool IsAvailableForWork() const noexcept {
        return m_status == DeviceStatus::Active && m_batteryLevel > 0;
    }

    /// Шаг цикла симуляции (реализуется через Template Method в Sensor/Actuator).
    virtual void ExecuteCycle() = 0;

    /// Интервал опроса устройства (в секундах).
    [[nodiscard]] virtual int GetPollInterval() const noexcept = 0;

    /// Паттерн Prototype: глубокое полиморфное клонирование.
    [[nodiscard]] virtual std::unique_ptr<BaseDevice> Clone() const = 0;

    /// Полиморфное текстовое описание состояния устройства.
    [[nodiscard]] virtual std::string Describe() const;

    [[nodiscard]] int GetId() const noexcept { return m_id; }
    [[nodiscard]] std::string_view GetName() const noexcept { return m_name; }
    [[nodiscard]] DeviceStatus GetStatus() const noexcept { return m_status; }
    [[nodiscard]] int GetBatteryLevel() const noexcept { return m_batteryLevel; }
    [[nodiscard]] std::string_view GetRoomName() const noexcept { return m_roomName; }
    [[nodiscard]] bool IsAssignedToRoom() const noexcept { return !m_roomName.empty(); }

    /// Правило 5: границы заряда аккумулятора [0%; 100%].
    void SetBatteryLevel(int level);
    void DrainBattery(int delta) noexcept;

    /// Служебные методы привязки к комнате (контролируются классом Room для Правила 4).
    void AssignRoom(std::string_view roomName);
    void DetachRoom() noexcept { m_roomName.clear(); }
};

inline std::ostream& operator<<(std::ostream& out, const BaseDevice& device) {
    return out << device.Describe();
}

} // namespace smarthome

#endif // BASE_DEVICE_HPP
