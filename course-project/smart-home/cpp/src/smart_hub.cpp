#include "smart_hub.hpp"
#include "house.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <ranges>

namespace smarthome {

SmartHub::SmartHub(std::string_view name, std::unique_ptr<ISecurityPolicy> policy)
    : m_name(name)
    , m_securityPolicy(policy ? std::move(policy) : std::make_unique<StandardSecurityPolicy>()) {
}

void SmartHub::SetMode(HubMode newMode) {
    if (m_mode != newMode) {
        std::cout << "  [Хаб] Смена режима работы: " << ToString(m_mode)
                  << " -> " << ToString(newMode) << "\n";
        m_mode = newMode;
    }
}

void SmartHub::SetSecurityPolicy(std::unique_ptr<ISecurityPolicy> newPolicy) {
    if (!newPolicy) return;
    std::cout << "  [Хаб] Политика охраны изменена: '" << m_securityPolicy->GetPolicyName()
              << "' -> '" << newPolicy->GetPolicyName() << "'\n";
    m_securityPolicy = std::move(newPolicy);
}

void SmartHub::SubscribeUser(std::shared_ptr<User> user) {
    if (user) {
        m_subscribers.push_back(std::move(user));
    }
}

void SmartHub::RegisterDevice(std::shared_ptr<BaseDevice> device) {
    if (!device) return;
    const bool already = std::ranges::any_of(m_devices, [&](const auto& d) {
        return d->GetId() == device->GetId();
    });
    if (!already) {
        m_devices.push_back(std::move(device));
    }
}

void SmartHub::AddScenario(std::shared_ptr<AutomationScenario> scenario) {
    if (scenario) {
        m_scenarios.push_back(std::move(scenario));
    }
}

bool SmartHub::RemoveScenario(std::string_view scenarioName) {
    auto it = std::ranges::find_if(m_scenarios, [scenarioName](const auto& sc) {
        return sc->GetName() == scenarioName;
    });
    if (it == m_scenarios.end()) {
        return false;
    }
    m_scenarios.erase(it);
    return true;
}

std::shared_ptr<BaseDevice> SmartHub::FindDevice(std::string_view name) const {
    auto it = std::ranges::find_if(m_devices, [name](const auto& d) {
        return d->GetName() == name;
    });
    return it != m_devices.end() ? *it : nullptr;
}

std::shared_ptr<BaseDevice> SmartHub::FindDevice(int id) const {
    auto it = std::ranges::find_if(m_devices, [id](const auto& d) {
        return d->GetId() == id;
    });
    return it != m_devices.end() ? *it : nullptr;
}

void SmartHub::RaiseAlarm(std::string_view deviceName, int severity) {
    std::string reaction = m_securityPolicy->OnAlarm(deviceName, severity);
    if (severity >= 4) {
        m_actionHistory.push_back(SirenAlarm{ 105, 30 });
        SendNotification("Тревога (" + std::string(deviceName) + "): " + reaction, AlertLevel::Urgent);
    } else {
        m_actionHistory.push_back(PushAlert{ "+7-999-510-01-00", reaction });
        SendNotification("Оповещение (" + std::string(deviceName) + "): " + reaction, AlertLevel::Warning);
    }
}

void SmartHub::RaiseAlarm(const BaseDevice& device, int severity) {
    std::cout << "  [Хаб] Тревога от устройства [ID:" << device.GetId() << "] '" << device.GetName() << "'\n";
    RaiseAlarm(device.GetName(), severity);
}

bool SmartHub::TryToggleDevice(BaseDevice& device) {
    if (auto* controllable = dynamic_cast<IControllable*>(&device)) {
        if (controllable->IsActive()) {
            controllable->TurnOff();
        } else {
            controllable->TurnOn();
        }
        return true;
    }
    std::cout << "  [Хаб] Устройство '" << device.GetName()
              << "' является пассивным и не поддерживает интерфейс IControllable.\n";
    return false;
}

void SmartHub::SendNotification(std::string_view text, AlertLevel level) {
    Notification note{ text, level };
    m_allNotifications.push_back(note);
    for (auto& user : m_subscribers) {
        user->ReceiveNotification(note);
    }
    std::cout << "  [Уведомление " << ToString(level) << "] " << text << "\n";
}

void SmartHub::HandleSensorFailure(Sensor& sensor) {
    sensor.MarkUnavailable();
    int suspendedCount = 0;
    for (auto& sc : m_scenarios) {
        if (sc->UsesSensor(sensor.GetId()) && sc->IsActive()) {
            sc->Suspend();
            ++suspendedCount;
        }
    }
    std::string msg = "Отказ датчика '" + std::string(sensor.GetName()) +
                      "' (комната: " + std::string(sensor.GetRoomName()) +
                      "). Статус изменён на «Недоступен»; приостановлено сценариев: " +
                      std::to_string(suspendedCount) + ".";
    SendNotification(msg, AlertLevel::Warning);
    m_actionHistory.push_back(PushAlert{ "+7-999-510-01-00", msg });
    m_eventLog.push_back(DeviceEvent{
        std::string(sensor.GetRoomName()), std::string(sensor.GetName()), 0, 4, false
    });
}

void SmartHub::PollDevices() {
    std::cout << "  [Хаб] Опрос зарегистрированных устройств (" << m_devices.size() << " шт.)...\n";
    for (auto& device : m_devices) {
        if (!device->RespondToPoll()) {
            if (auto* sensor = dynamic_cast<Sensor*>(device.get())) {
                HandleSensorFailure(*sensor);
            } else {
                SendNotification(
                    "Устройство '" + std::string(device->GetName()) + "' не отвечает на опрос (статус: " +
                    std::string(ToString(device->GetStatus())) + ").",
                    AlertLevel::Warning);
            }
        }
    }
}

void SmartHub::RunAutomationCycle(House& house) {
    std::cout << "\n--- Цикл мониторинга и автоматизации хаба '" << m_name
              << "' (режим: " << ToString(m_mode) << ") ---\n";

    // Шаг 2: опрос устройств (расширение 2a при отказе датчика)
    PollDevices();

    // Шаг 3: чтение показаний доступных датчиков и анализ аномалий (Сценарий 3)
    bool anyHeatLeak = false;
    for (auto& room : house.GetRooms()) {
        auto tempSensor = room->FindTemperatureSensor();
        auto heater = room->FindHeater();

        // Физическое влияние работающего обогревателя на температуру комнаты
        if (tempSensor && heater && heater->IsActive()) {
            double delta = heater->GetHeatingDeltaPerStep();
            double current = tempSensor->GetEnvironmentTemperature();
            double target = room->GetTargetTemperature();
            if (current < target) {
                double nextTemp = std::min(target, current + delta);
                tempSensor->SetEnvironmentTemperature(nextTemp);
            }
        }
    }

    for (auto& device : m_devices) {
        if (device->IsAvailableForWork()) {
            device->ExecuteCycle();
        }
    }

    // Анализ утечек тепла по всем комнатам (Сценарий 3)
    for (auto& room : house.GetRooms()) {
        auto tempSensor = room->FindTemperatureSensor();
        auto heater = room->FindHeater();
        if (!tempSensor || !tempSensor->IsAvailableForWork()) {
            continue;
        }
        if (tempSensor->DetectHeatLeak()) {
            anyHeatLeak = true;
            SetMode(HubMode::Emergency);
            SendNotification(
                "Обнаружена резкая утечка тепла в помещении '" + std::string(room->GetName()) +
                "' (" + std::to_string(static_cast<int>(tempSensor->GetPreviousTemperature())) +
                "°C -> " + std::to_string(static_cast<int>(tempSensor->GetLastReading())) + "°C)!",
                AlertLevel::Urgent);
            m_eventLog.push_back(DeviceEvent{
                std::string(room->GetName()), std::string(tempSensor->GetName()), 5, 5, false
            });
            RaiseAlarm(*tempSensor, 5);

            if (heater && heater->IsAvailableForWork()) {
                double needed = heater->CalculateAdditionalPowerFor(100.0);
                if (house.CheckPowerLimit(needed)) {
                    heater->ActivateMaximum();
                    std::cout << "  [АВАРИЙНЫЙ НАГРЕВ] Обогреватель '" << heater->GetName()
                              << "' переключён на максимальную мощность ("
                              << static_cast<int>(heater->GetCurrentPowerWatts()) << " Вт).\n";
                } else {
                    SendNotification(
                        "Не удалось включить аварийный обогрев в '" + std::string(room->GetName()) +
                        "': превышен лимит электросети (Правило 7).",
                        AlertLevel::Urgent);
                }
            }
        } else if (m_mode == HubMode::Emergency &&
                   tempSensor->GetLastReading() >= room->GetTargetTemperature() - 0.5) {
            if (heater && heater->IsEmergencyMode()) {
                heater->Stop();
                std::cout << "  [Стабилизация] Температура в '" << room->GetName()
                          << "' восстановлена (" << std::fixed << std::setprecision(1)
                          << tempSensor->GetLastReading() << "°C). Обогреватель переведён в «Ожидание».\n";
            }
        }
    }

    // Возврат в штатный режим, если аварийных обогревателей больше нет и утечки прекратились
    if (m_mode == HubMode::Emergency && !anyHeatLeak) {
        bool allStabilized = true;
        for (const auto& room : house.GetRooms()) {
            auto ts = room->FindTemperatureSensor();
            if (ts && ts->IsAvailableForWork() && ts->GetLastReading() < room->GetTargetTemperature() - 0.5) {
                allStabilized = false;
                break;
            }
        }
        if (allStabilized) {
            SetMode(HubMode::Normal);
            SendNotification("Температура стабилизирована. Хаб возвращён в «Штатный» режим.", AlertLevel::Info);
        }
    }

    // Шаги 4–6: проверка целостности и выполнение сценариев автоматизации (Правила 3 и 7)
    // В аварийном режиме приоритет имеет аварийный обогрев — штатные сценарии не снижают его мощность.
    if (m_mode == HubMode::Normal) {
        for (auto& sc : m_scenarios) {
            if (!sc->IsReady()) {
                if (sc->IsActive()) {
                    std::cout << "  [Сценарий '" << sc->GetName()
                              << "'] Пропущен: один из датчиков недоступен (Правило 3).\n";
                }
                continue;
            }
            if (sc->EvaluateCondition()) {
                double availablePower = std::max(0.0, house.GetMaxPowerLimitWatts() - house.CalculateCurrentPower());
                try {
                    if (sc->Execute(availablePower)) {
                        std::cout << "  [Сценарий '" << sc->GetName() << "'] Выполнен успешно.\n";
                    }
                } catch (const PowerLimitExceededException& ex) {
                    SendNotification(
                        "Сценарий '" + std::string(sc->GetName()) + "' отложен: " + ex.what(),
                        AlertLevel::Warning);
                    m_actionHistory.push_back(PowerCutoff{ std::string(sc->GetName()), EnergyCost{ 18, 50 } });
                }
            }
        }
    }

    // Обновление энергорасходов по комнатам и телеметрии
    for (const auto& room : house.GetRooms()) {
        double p = room->GetCurrentPower();
        if (p > 0.0) {
            RecordRoomUsage(std::string(room->GetName()), "Актуаторы комнаты", static_cast<int>(p), 0);
        }
    }

    // Обработка накопленных сервисных команд из std::list
    ProcessCommandQueue();

    std::cout << "  [Итог цикла] Режим: " << ToString(m_mode)
              << " | Текущая мощность дома: " << std::fixed << std::setprecision(0)
              << house.CalculateCurrentPower() << " / " << house.GetMaxPowerLimitWatts() << " Вт.\n";
}

void SmartHub::EnqueueCommand(std::string command) {
    m_commandQueue.push_back(std::move(command));
}

void SmartHub::ProcessCommandQueue() {
    if (m_commandQueue.empty()) return;
    // Удаляем устаревшие PING_TEST, если накопились, и обрабатываем очередь
    auto pos = std::ranges::find(m_commandQueue, std::string{ "PING_TEST" });
    if (pos != m_commandQueue.end()) {
        m_commandQueue.insert(pos, "CHECK_BATTERY");
        m_commandQueue.erase(pos);
    }
    m_commandQueue.sort();
    std::cout << "  [Очередь команд std::list] Выполнено команд: " << m_commandQueue.size() << " (";
    bool first = true;
    for (const auto& cmd : m_commandQueue) {
        if (!first) std::cout << ", ";
        std::cout << cmd;
        first = false;
    }
    std::cout << ")\n";
    m_commandQueue.clear();
}

void SmartHub::RecordRoomUsage(const std::string& roomName,
                               const std::string& deviceName,
                               int watts,
                               int alertLevel) {
    EnergyCost stepCost = m_tariffCalculator.CalculateForWattHours(watts);
    m_roomBills[roomName] += stepCost;
    m_eventLog.push_back(DeviceEvent{ roomName, deviceName, watts, alertLevel, alertLevel == 0 });
}

void SmartHub::AcknowledgeAllEvents() {
    for (auto& ev : m_eventLog) {
        ev.acknowledged = true;
    }
}

} // namespace smarthome
