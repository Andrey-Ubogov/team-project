#ifndef SCENARIO_HPP
#define SCENARIO_HPP

#include "actuator.hpp"
#include "exceptions.hpp"
#include "sensor.hpp"
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace smarthome {

/// Класс «Сценарий» (правило автоматизации вида «ЕСЛИ показание датчика -> ТО команда актуатору»).
/// Реализует Правило 3: целостность сценария (запрет запуска, если хотя бы один датчик Недоступен).
class AutomationScenario {
private:
    std::string m_name;
    bool m_active{ true };
    double m_threshold{ 0.0 };
    bool m_triggerBelow{ true }; // true: срабатывает при < порога (обогрев); false: при >= порога (движение)
    double m_commandLevel{ 100.0 };
    std::vector<std::shared_ptr<Sensor>> m_sensors{};
    std::vector<std::shared_ptr<Actuator>> m_actuators{};

public:
    AutomationScenario(std::string_view name,
                       double threshold,
                       bool triggerBelow,
                       double commandLevel,
                       std::vector<std::shared_ptr<Sensor>> sensors,
                       std::vector<std::shared_ptr<Actuator>> actuators);

    [[nodiscard]] std::string_view GetName() const noexcept { return m_name; }
    [[nodiscard]] bool IsActive() const noexcept { return m_active; }
    [[nodiscard]] double GetThreshold() const noexcept { return m_threshold; }
    [[nodiscard]] bool IsTriggerBelow() const noexcept { return m_triggerBelow; }
    [[nodiscard]] double GetCommandLevel() const noexcept { return m_commandLevel; }

    /// Правило 3: сценарий готов к запуску только если активен и ВСЕ датчики доступны.
    [[nodiscard]] bool IsReady() const noexcept;

    /// Проверка логического условия срабатывания на основе последних показаний датчиков.
    [[nodiscard]] bool EvaluateCondition() const noexcept;

    /// Выполнение команд актуаторам с учётом доступного запаса мощности электросети (Правило 7).
    bool Execute(double availablePowerWatts);

    void Suspend() noexcept { m_active = false; }
    bool Resume() noexcept;

    [[nodiscard]] bool UsesSensor(int deviceId) const noexcept;
    [[nodiscard]] std::string Describe() const;
};

} // namespace smarthome

#endif // SCENARIO_HPP
