#include "scenario.hpp"
#include <algorithm>
#include <iomanip>
#include <ranges>
#include <sstream>

namespace smarthome {

AutomationScenario::AutomationScenario(std::string_view name,
                                       double threshold,
                                       bool triggerBelow,
                                       double commandLevel,
                                       std::vector<std::shared_ptr<Sensor>> sensors,
                                       std::vector<std::shared_ptr<Actuator>> actuators)
    : m_name(name)
    , m_active(true)
    , m_threshold(threshold)
    , m_triggerBelow(triggerBelow)
    , m_commandLevel(commandLevel)
    , m_sensors(std::move(sensors))
    , m_actuators(std::move(actuators)) {
    if (m_name.empty()) {
        throw InvalidParameterException("название сценария", "не может быть пустым.");
    }
    if (m_sensors.empty() || m_actuators.empty()) {
        throw InvalidParameterException(
            "состав сценария",
            "сценарий должен связывать как минимум 1 датчик и 1 актуатор (UC-3).");
    }
    if (commandLevel < 0.0 || commandLevel > 100.0) {
        throw InvalidParameterException("уровень команды сценария", "должен быть в [0; 100]%.");
    }
    // Расширение 4b (UC-3): если датчик уже недоступен — сохраняем в приостановленном виде
    if (!IsReady()) {
        m_active = false;
    }
}

bool AutomationScenario::IsReady() const noexcept {
    if (!m_active) {
        return false;
    }
    // Правило 3: ни один из входящих датчиков не может быть Недоступен или Неисправен
    return std::ranges::all_of(m_sensors, [](const auto& sensor) {
        return sensor && sensor->IsAvailableForWork();
    });
}

bool AutomationScenario::EvaluateCondition() const noexcept {
    if (!IsReady()) {
        return false;
    }
    return std::ranges::any_of(m_sensors, [this](const auto& sensor) {
        if (m_triggerBelow) {
            return sensor->BelowThreshold(m_threshold);
        }
        return sensor->GetLastReading() >= m_threshold;
    });
}

bool AutomationScenario::Execute(double availablePowerWatts) {
    if (!IsReady()) {
        return false;
    }
    double requiredAdditionalPower = 0.0;
    for (const auto& act : m_actuators) {
        if (act && act->IsAvailableForWork()) {
            requiredAdditionalPower += act->CalculateAdditionalPowerFor(m_commandLevel);
        }
    }
    if (requiredAdditionalPower > availablePowerWatts) {
        throw PowerLimitExceededException(requiredAdditionalPower, availablePowerWatts);
    }

    bool anyExecuted = false;
    for (const auto& act : m_actuators) {
        if (act && act->IsAvailableForWork()) {
            act->ExecuteLevelCommand(m_commandLevel);
            anyExecuted = true;
        }
    }
    return anyExecuted;
}

bool AutomationScenario::Resume() noexcept {
    const bool sensorsOk = std::ranges::all_of(m_sensors, [](const auto& s) {
        return s && s->IsAvailableForWork();
    });
    if (!sensorsOk) {
        return false;
    }
    m_active = true;
    return true;
}

bool AutomationScenario::UsesSensor(int deviceId) const noexcept {
    return std::ranges::any_of(m_sensors, [deviceId](const auto& s) {
        return s && s->GetId() == deviceId;
    });
}

std::string AutomationScenario::Describe() const {
    std::ostringstream oss;
    oss << "Сценарий '" << m_name << "'"
        << " | Статус: " << (m_active ? (IsReady() ? "Активен" : "Ожидание датчика") : "Приостановлен")
        << " | Условие: " << (m_triggerBelow ? "< " : ">= ")
        << std::fixed << std::setprecision(1) << m_threshold
        << " -> уровень " << std::setprecision(0) << m_commandLevel << "%"
        << " (датчиков: " << m_sensors.size() << ", актуаторов: " << m_actuators.size() << ")";
    return oss.str();
}

} // namespace smarthome
