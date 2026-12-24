#ifndef SMART_HUB_HPP
#define SMART_HUB_HPP

#include "actuator.hpp"
#include "base_device.hpp"
#include "domain_types.hpp"
#include "icontrollable.hpp"
#include "isecurity_policy.hpp"
#include "notification.hpp"
#include "scenario.hpp"
#include "sensor.hpp"
#include "smart_analytics.hpp"
#include "user.hpp"
#include <list>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace smarthome {

class House;

/// Класс «ЦентральныйХаб» (Контроллер умного дома).
/// Выступает медиатором (паттерн Mediator), использует паттерн Strategy (ISecurityPolicy + TariffCalculator),
/// Observer-подобную рассылку уведомлений пользователям, перегрузку методов (FindDevice, RaiseAlarm)
/// и контейнеры STL (vector, list, map).
class SmartHub {
private:
    std::string m_name;
    HubMode m_mode{ HubMode::Normal };
    std::unique_ptr<ISecurityPolicy> m_securityPolicy;
    TariffCalculator m_tariffCalculator{};

    std::vector<std::shared_ptr<BaseDevice>> m_devices{};
    std::vector<std::shared_ptr<AutomationScenario>> m_scenarios{};
    std::vector<std::shared_ptr<User>> m_subscribers{};

    std::list<std::string> m_commandQueue{};
    std::map<std::string, EnergyCost> m_roomBills{};
    std::vector<DeviceEvent> m_eventLog{};
    std::vector<AutomationAction> m_actionHistory{};
    std::vector<Notification> m_allNotifications{};

public:
    explicit SmartHub(std::string_view name,
                      std::unique_ptr<ISecurityPolicy> policy = std::make_unique<StandardSecurityPolicy>());

    [[nodiscard]] std::string_view GetName() const noexcept { return m_name; }
    [[nodiscard]] HubMode GetMode() const noexcept { return m_mode; }
    [[nodiscard]] std::string_view GetPolicyName() const noexcept { return m_securityPolicy->GetPolicyName(); }
    [[nodiscard]] const TariffCalculator& GetTariffCalculator() const noexcept { return m_tariffCalculator; }
    TariffCalculator& GetTariffCalculator() noexcept { return m_tariffCalculator; }

    void SetMode(HubMode newMode);
    void SetSecurityPolicy(std::unique_ptr<ISecurityPolicy> newPolicy);

    void SubscribeUser(std::shared_ptr<User> user);
    void RegisterDevice(std::shared_ptr<BaseDevice> device);
    void AddScenario(std::shared_ptr<AutomationScenario> scenario);
    bool RemoveScenario(std::string_view scenarioName);

    [[nodiscard]] const std::vector<std::shared_ptr<BaseDevice>>& GetDevices() const noexcept { return m_devices; }
    [[nodiscard]] const std::vector<std::shared_ptr<AutomationScenario>>& GetScenarios() const noexcept { return m_scenarios; }
    [[nodiscard]] const std::map<std::string, EnergyCost>& GetRoomBills() const noexcept { return m_roomBills; }
    [[nodiscard]] const std::vector<DeviceEvent>& GetEventLog() const noexcept { return m_eventLog; }
    [[nodiscard]] const std::vector<AutomationAction>& GetActionHistory() const noexcept { return m_actionHistory; }
    [[nodiscard]] const std::list<std::string>& GetCommandQueue() const noexcept { return m_commandQueue; }

    // Перегрузка FindDevice по имени и по ID (статический полиморфизм, ЛР 6)
    [[nodiscard]] std::shared_ptr<BaseDevice> FindDevice(std::string_view name) const;
    [[nodiscard]] std::shared_ptr<BaseDevice> FindDevice(int id) const;

    // Перегрузка RaiseAlarm по имени и по объекту BaseDevice (ЛР 6)
    void RaiseAlarm(std::string_view deviceName, int severity);
    void RaiseAlarm(const BaseDevice& device, int severity);

    /// Динамическая проверка интерфейса IControllable (dynamic_cast, ЛР 5).
    bool TryToggleDevice(BaseDevice& device);

    /// Отправка уведомления всем подписанным жильцам и сохранение в общий журнал.
    void SendNotification(std::string_view text, AlertLevel level);

    /// Сценарий 2: обработка отказа датчика — перевод в Недоступен + приостановка зависимых сценариев.
    void HandleSensorFailure(Sensor& sensor);

    /// Опрос всех устройств (UC-2 шаг 2 и расширение 2a).
    void PollDevices();

    /// Основной цикл мониторинга и автоматизации (UC-2 шаги 3–7, расширение 3a, Правила 1, 3, 7).
    void RunAutomationCycle(House& house);

    /// Работа с очередью команд (std::list).
    void EnqueueCommand(std::string command);
    void ProcessCommandQueue();

    /// Фиксация энергозатрат комнаты и события телеметрии.
    void RecordRoomUsage(const std::string& roomName, const std::string& deviceName, int watts, int alertLevel = 0);
    void AcknowledgeAllEvents();
};

} // namespace smarthome

#endif // SMART_HUB_HPP
