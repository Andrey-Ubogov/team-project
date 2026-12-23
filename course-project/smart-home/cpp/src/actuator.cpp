#include "actuator.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace smarthome {

// ============================================================================
// Actuator
// ============================================================================

Actuator::Actuator(std::string_view name, double maxPowerWatts, int batteryLevel)
    : BaseDevice(name, batteryLevel)
    , m_maxPowerWatts(maxPowerWatts) {
    if (maxPowerWatts <= 0.0 || maxPowerWatts > 15000.0) {
        throw InvalidParameterException("максимальная мощность актуатора", "должна быть в пределах (0; 15000] Вт.");
    }
}

void Actuator::Stop() noexcept {
    m_isRunning = false;
    m_currentPowerWatts = 0.0;
}

double Actuator::CalculateAdditionalPowerFor(double levelPercent) const noexcept {
    const double clamped = std::clamp(levelPercent, 0.0, 100.0);
    const double targetPower = m_maxPowerWatts * (clamped / 100.0);
    return std::max(0.0, targetPower - m_currentPowerWatts);
}

void Actuator::TurnOn() {
    ExecuteLevelCommand(100.0);
}

void Actuator::ExecuteCommand(std::string_view command) {
    if (command == "ON" || command == "MAX") {
        ExecuteLevelCommand(100.0);
    } else if (command == "HALF" || command == "ECO") {
        ExecuteLevelCommand(50.0);
    } else if (command == "OFF" || command == "STOP") {
        Stop();
    } else {
        throw InvalidParameterException("команда актуатора", "неизвестная команда: " + std::string(command));
    }
}

// ============================================================================
// Heater
// ============================================================================

Heater::Heater(std::string_view name, double maxPowerWatts)
    : Actuator(name, maxPowerWatts, 100) {
}

bool Heater::ExecuteLevelCommand(double levelPercent) {
    EnsureAvailableForWork(); // Правило 1
    if (levelPercent < 0.0 || levelPercent > 100.0) {
        throw InvalidParameterException("мощность обогревателя", "уровень должен быть в диапазоне [0; 100]%.");
    }
    if (levelPercent == 0.0) {
        Stop();
        return true;
    }
    m_heatingLevelPercent = levelPercent;
    m_isRunning = true;
    m_currentPowerWatts = m_maxPowerWatts * (levelPercent / 100.0);
    return true;
}

bool Heater::ActivateMaximum() {
    EnsureAvailableForWork();
    m_emergencyMode = true;
    return ExecuteLevelCommand(100.0);
}

void Heater::Stop() noexcept {
    Actuator::Stop();
    m_heatingLevelPercent = 0.0;
    m_emergencyMode = false;
}

std::unique_ptr<BaseDevice> Heater::Clone() const {
    return std::make_unique<Heater>(*this);
}

std::string Heater::Describe() const {
    std::ostringstream oss;
    oss << FormatHeader()
        << " | Тип: Обогреватель"
        << " | Мощность: " << std::fixed << std::setprecision(0)
        << m_currentPowerWatts << "/" << m_maxPowerWatts << " Вт"
        << " | Режим: " << (m_emergencyMode ? "АВАРИЙНЫЙ МАКС." : (m_isRunning ? "Нагрев" : "Ожидание"));
    return oss.str();
}

// ============================================================================
// SmartLamp
// ============================================================================

SmartLamp::SmartLamp(std::string_view name, double maxPowerWatts)
    : Actuator(name, maxPowerWatts, 100) {
}

bool SmartLamp::ExecuteLevelCommand(double levelPercent) {
    EnsureAvailableForWork();
    if (levelPercent < 0.0 || levelPercent > 100.0) {
        throw InvalidParameterException("яркость лампы", "должна быть в диапазоне [0; 100]%.");
    }
    return SetBrightness(static_cast<int>(levelPercent));
}

bool SmartLamp::SetBrightness(int percent) {
    EnsureAvailableForWork();
    if (percent < 0 || percent > 100) {
        throw InvalidParameterException("яркость лампы", "должна быть в диапазоне [0; 100]%.");
    }
    if (percent == 0) {
        Stop();
        return true;
    }
    m_brightnessPercent = percent;
    m_isRunning = true;
    m_currentPowerWatts = m_maxPowerWatts * (static_cast<double>(percent) / 100.0);
    return true;
}

void SmartLamp::Stop() noexcept {
    Actuator::Stop();
    m_brightnessPercent = 0;
}

std::unique_ptr<BaseDevice> SmartLamp::Clone() const {
    return std::make_unique<SmartLamp>(*this);
}

std::string SmartLamp::Describe() const {
    std::ostringstream oss;
    oss << FormatHeader()
        << " | Тип: УмнаяЛампа"
        << " | Яркость: " << m_brightnessPercent << "%"
        << " | Мощность: " << std::fixed << std::setprecision(0)
        << m_currentPowerWatts << "/" << m_maxPowerWatts << " Вт";
    return oss.str();
}

} // namespace smarthome
