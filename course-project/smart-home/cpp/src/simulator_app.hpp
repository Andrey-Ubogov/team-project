#ifndef SIMULATOR_APP_HPP
#define SIMULATOR_APP_HPP

#include "house.hpp"
#include <memory>

namespace smarthome {

/// Консольный интерфейс симулятора умного дома (интерактивное меню + автоматический демо-прогон).
class SimulatorApp {
private:
    std::unique_ptr<House> m_house;
    std::shared_ptr<User> m_owner;
    std::shared_ptr<User> m_resident;

    void InitializeDefaultHouse();
    void PrintHeader() const;
    void PrintMenu() const;

    void ShowHouseDashboard() const;
    void HandleConfigureClimate();
    void HandleManualActuatorControl();
    void HandleRunMonitoringCycle();
    void HandleSimulateSensorFailure();
    void HandleSimulateHeatLeak();
    void HandleOwnerManagement();
    void HandleAnalyticsAndNotifications();

    static int ReadInt(const std::string& prompt, int minVal, int maxVal);
    static double ReadDouble(const std::string& prompt);

public:
    explicit SimulatorApp(bool autoInit = true);

    /// Интерактивный режим работы с меню.
    void RunInteractive();

    /// Автоматическая полная демонстрация Сценариев 1–3, всех 7 правил и ООП-механизмов ЛР 1–7.
    void RunFullDemo();
};

} // namespace smarthome

#endif // SIMULATOR_APP_HPP
