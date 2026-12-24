#include "sensor.hpp"
#include <iomanip>
#include <sstream>

namespace smarthome {

// ============================================================================
// TemperatureSensor
// ============================================================================

TemperatureSensor::TemperatureSensor(std::string_view name,
                                     double initialTemp,
                                     std::string_view serialNumber,
                                     int batteryLevel)
    : Sensor(name, batteryLevel)
    , m_previousTemperature(initialTemp)
    , m_currentEnvironmentTemp(initialTemp)
    , m_serialNumber(serialNumber) {
    if (initialTemp < -50.0 || initialTemp > 80.0) {
        throw InvalidParameterException("температура датчика", "выходит за физические пределы [-50; +80]°C.");
    }
    m_lastReading = initialTemp;
}

double TemperatureSensor::ReadMeasurement() {
    EnsureAvailableForWork();
    m_previousTemperature = m_lastReading;
    m_lastReading = m_currentEnvironmentTemp;
    return m_lastReading;
}

void TemperatureSensor::SetEnvironmentTemperature(double tempC) {
    if (tempC < -50.0 || tempC > 80.0) {
        throw InvalidParameterException("температура среды", "допустим диапазон [-50; +80]°C.");
    }
    m_currentEnvironmentTemp = tempC;
}

void TemperatureSensor::ApplyHeatingDelta(double deltaC) noexcept {
    m_currentEnvironmentTemp += deltaC;
}

std::unique_ptr<BaseDevice> TemperatureSensor::Clone() const {
    return std::make_unique<TemperatureSensor>(*this);
}

std::string TemperatureSensor::Describe() const {
    std::ostringstream oss;
    oss << FormatHeader()
        << " | Тип: ДатчикТемпературы (" << m_serialNumber << ")"
        << " | Показание: " << std::fixed << std::setprecision(1) << m_lastReading << "°C"
        << " (пред.: " << m_previousTemperature << "°C)";
    return oss.str();
}

// ============================================================================
// MotionSensor
// ============================================================================

MotionSensor::MotionSensor(std::string_view name, int sensitivity, int batteryLevel)
    : Sensor(name, batteryLevel) {
    SetSensitivity(sensitivity);
}

void MotionSensor::SetSensitivity(int sensitivity) {
    if (sensitivity < 1 || sensitivity > 10) {
        throw InvalidParameterException("чувствительность датчика движения", "допустим диапазон [1; 10].");
    }
    m_sensitivity = sensitivity;
}

double MotionSensor::ReadMeasurement() {
    EnsureAvailableForWork();
    if (!m_armed) {
        m_lastReading = 0.0;
        return 0.0;
    }
    m_lastReading = m_presenceDetected ? 1.0 : 0.0;
    return m_lastReading;
}

void MotionSensor::TurnOn() {
    EnsureAvailableForWork();
    m_armed = true;
}

void MotionSensor::TurnOff() {
    m_armed = false;
    m_presenceDetected = false;
}

void MotionSensor::ExecuteCommand(std::string_view command) {
    EnsureAvailableForWork();
    if (command == "ARM" || command == "ON") {
        TurnOn();
    } else if (command == "DISARM" || command == "OFF") {
        TurnOff();
    } else if (command == "TEST_MOTION") {
        m_presenceDetected = true;
        m_lastReading = 1.0;
    } else if (command == "CLEAR_MOTION") {
        m_presenceDetected = false;
        m_lastReading = 0.0;
    } else {
        throw InvalidParameterException("команда датчика движения", "неизвестная команда: " + std::string(command));
    }
}

std::unique_ptr<BaseDevice> MotionSensor::Clone() const {
    return std::make_unique<MotionSensor>(*this);
}

std::string MotionSensor::Describe() const {
    std::ostringstream oss;
    oss << FormatHeader()
        << " | Тип: ДатчикДвижения"
        << " | Чувствит.: " << m_sensitivity << "/10"
        << " | Охрана: " << (m_armed ? "ВКЛ" : "ВЫКЛ")
        << " | Движение: " << (m_presenceDetected ? "ДА" : "нет");
    return oss.str();
}

} // namespace smarthome
