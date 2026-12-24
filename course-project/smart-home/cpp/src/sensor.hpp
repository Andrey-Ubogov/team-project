#ifndef SENSOR_HPP
#define SENSOR_HPP

#include "base_device.hpp"
#include "icontrollable.hpp"
#include <cmath>
#include <string>
#include <string_view>

namespace smarthome {

/// Абстрактный подкласс «Датчик» (второй уровень иерархии).
/// Реализует паттерн Template Method в ExecuteCycle().
class Sensor : public BaseDevice {
protected:
    double m_lastReading{ 0.0 };

public:
    Sensor(std::string_view name, int batteryLevel = 100)
        : BaseDevice(name, batteryLevel) {
    }

    ~Sensor() noexcept override = default;

    /// Шаблонный метод (Template Method): единый алгоритм цикла опроса для всех датчиков.
    void ExecuteCycle() final {
        if (!IsAvailableForWork()) {
            return;
        }
        m_lastReading = ReadMeasurement();
        DrainBattery(1);
    }

    /// Переопределяется конкретными датчиками для чтения параметра среды.
    [[nodiscard]] virtual double ReadMeasurement() = 0;

    [[nodiscard]] double GetLastReading() const noexcept { return m_lastReading; }

    [[nodiscard]] bool ExceedsThreshold(double threshold) const noexcept {
        return m_lastReading > threshold;
    }

    [[nodiscard]] bool BelowThreshold(double threshold) const noexcept {
        return m_lastReading < threshold;
    }
};

/// Конкретный класс «Датчик температуры» (Сценарии 1 и 3).
class TemperatureSensor : public Sensor {
private:
    double m_previousTemperature{ 22.0 };
    double m_currentEnvironmentTemp{ 22.0 };
    std::string m_serialNumber;
    static constexpr double HEAT_LEAK_DELTA = 5.0; // падение >= 5°C за шаг = утечка тепла

public:
    TemperatureSensor(std::string_view name,
                      double initialTemp = 22.0,
                      std::string_view serialNumber = "SN-TEMP-001",
                      int batteryLevel = 100);

    [[nodiscard]] double ReadMeasurement() override;
    [[nodiscard]] int GetPollInterval() const noexcept override { return 5; }
    [[nodiscard]] std::unique_ptr<BaseDevice> Clone() const override;
    [[nodiscard]] std::string Describe() const override;

    /// Сценарий 3: фиксация резкого падения температуры (например, открытое окно зимой).
    [[nodiscard]] bool DetectHeatLeak() const noexcept {
        return (m_previousTemperature - m_lastReading) >= HEAT_LEAK_DELTA;
    }

    [[nodiscard]] double GetPreviousTemperature() const noexcept { return m_previousTemperature; }
    [[nodiscard]] double GetEnvironmentTemperature() const noexcept { return m_currentEnvironmentTemp; }
    [[nodiscard]] std::string_view GetSerialNumber() const noexcept { return m_serialNumber; }

    void SetEnvironmentTemperature(double tempC);
    void ApplyHeatingDelta(double deltaC) noexcept;
};

/// Конкретный класс «Датчик движения» (Сценарий 2, множественное наследование с IControllable).
class MotionSensor : public Sensor, public IControllable {
private:
    int m_sensitivity{ 5 };
    bool m_presenceDetected{ false };
    bool m_armed{ true };

public:
    MotionSensor(std::string_view name, int sensitivity = 5, int batteryLevel = 100);

    [[nodiscard]] double ReadMeasurement() override;
    [[nodiscard]] int GetPollInterval() const noexcept override { return 2; }
    [[nodiscard]] std::unique_ptr<BaseDevice> Clone() const override;
    [[nodiscard]] std::string Describe() const override;

    [[nodiscard]] bool IsPresenceDetected() const noexcept { return m_presenceDetected; }
    [[nodiscard]] int GetSensitivity() const noexcept { return m_sensitivity; }
    void SetSensitivity(int sensitivity);
    void SimulateMotion(bool detected) noexcept { m_presenceDetected = detected; }

    // Реализация IControllable
    void TurnOn() override;
    void TurnOff() override;
    [[nodiscard]] bool IsActive() const noexcept override { return m_armed && IsAvailableForWork(); }
    void ExecuteCommand(std::string_view command) override;
};

} // namespace smarthome

#endif // SENSOR_HPP
