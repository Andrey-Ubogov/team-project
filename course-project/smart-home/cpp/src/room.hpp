#ifndef ROOM_HPP
#define ROOM_HPP

#include "actuator.hpp"
#include "base_device.hpp"
#include "exceptions.hpp"
#include "sensor.hpp"
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace smarthome {

/// Класс «Комната» (агрегирует размещённые внутри устройства).
/// Обеспечивает Правило 2 (целевая температура [+5°C; +35°C]) и Правило 4 (уникальность размещения).
class Room {
private:
    std::string m_name;
    double m_targetTemperature{ 22.0 };
    std::vector<std::shared_ptr<BaseDevice>> m_devices{};

public:
    static constexpr double MIN_TARGET_TEMP = 5.0;
    static constexpr double MAX_TARGET_TEMP = 35.0;

    explicit Room(std::string_view name, double targetTemp = 22.0);

    [[nodiscard]] std::string_view GetName() const noexcept { return m_name; }
    [[nodiscard]] double GetTargetTemperature() const noexcept { return m_targetTemperature; }
    [[nodiscard]] const std::vector<std::shared_ptr<BaseDevice>>& GetDevices() const noexcept {
        return m_devices;
    }

    /// Правило 2: проверка диапазона [+5°C; +35°C].
    void SetTargetTemperature(double tempC);

    /// Правило 4: устройство не может одновременно находиться в двух разных комнатах.
    bool PlaceDevice(std::shared_ptr<BaseDevice> device);

    /// Извлечение устройства из комнаты по ID (позволяет перенести его в другую комнату).
    std::shared_ptr<BaseDevice> RemoveDevice(int deviceId);

    /// Суммарная текущая потребляемая мощность всех актуаторов в комнате (Вт).
    [[nodiscard]] double GetCurrentPower() const noexcept;

    [[nodiscard]] std::shared_ptr<TemperatureSensor> FindTemperatureSensor() const noexcept;
    [[nodiscard]] std::shared_ptr<Heater> FindHeater() const noexcept;
    [[nodiscard]] std::shared_ptr<SmartLamp> FindSmartLamp() const noexcept;
    [[nodiscard]] std::shared_ptr<MotionSensor> FindMotionSensor() const noexcept;
};

} // namespace smarthome

#endif // ROOM_HPP
