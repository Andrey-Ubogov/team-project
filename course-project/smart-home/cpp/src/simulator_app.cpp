#include "simulator_app.hpp"
#include "device_group.hpp"
#include "passive_display.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <ranges>
#include <span>
#include <string>
#include <vector>

namespace smarthome {

SimulatorApp::SimulatorApp(bool autoInit) {
    if (autoInit) {
        InitializeDefaultHouse();
    }
}

void SimulatorApp::InitializeDefaultHouse() {
    // Дом с лимитом электросети 3500 Вт (Правила 6 и 7)
    m_house = std::make_unique<House>("Умный дом (квартира ПИ-51)", 3500.0, "ЦентральныйХаб-v3");
    m_owner = m_house->AddUser("Тухватуллин И. Ф.", UserRole::Owner);
    m_resident = m_house->AddUser("Жилец-Гость", UserRole::Resident);

    auto livingRoom = m_house->AddRoom("Гостиная", 22.0);
    auto bedroom = m_house->AddRoom("Спальня", 21.0);
    auto hallway = m_house->AddRoom("Прихожая", 20.0);

    auto tempLiving = std::make_shared<TemperatureSensor>("Термометр-Гостиная", 18.0, "SN-T-101", 96);
    auto heaterLiving = std::make_shared<Heater>("Обогреватель-Гостиная", 2000.0);
    auto lampLiving = std::make_shared<SmartLamp>("Лампа-Гостиная", 60.0);
    auto displayLiving = std::make_shared<PassiveDisplay>("Табло-Гостиная", "Климат: ожидание");

    auto tempBedroom = std::make_shared<TemperatureSensor>("Термометр-Спальня", 21.0, "SN-T-102", 88);
    auto heaterBedroom = std::make_shared<Heater>("Обогреватель-Спальня", 1800.0);
    auto lampBedroom = std::make_shared<SmartLamp>("Лампа-Спальня", 45.0);

    auto motionHall = std::make_shared<MotionSensor>("ДатчикДвижения-Прихожая", 7, 92);
    auto lampHall = std::make_shared<SmartLamp>("Лампа-Прихожая", 40.0);

    // Размещение устройств в комнатах (Правило 4) и регистрация в хабе
    auto registerInRoom = [&](const std::shared_ptr<Room>& room, const std::shared_ptr<BaseDevice>& dev) {
        room->PlaceDevice(dev);
        m_house->GetHub().RegisterDevice(dev);
    };

    registerInRoom(livingRoom, tempLiving);
    registerInRoom(livingRoom, heaterLiving);
    registerInRoom(livingRoom, lampLiving);
    registerInRoom(livingRoom, displayLiving);

    registerInRoom(bedroom, tempBedroom);
    registerInRoom(bedroom, heaterBedroom);
    registerInRoom(bedroom, lampBedroom);

    registerInRoom(hallway, motionHall);
    registerInRoom(hallway, lampHall);

    // Сценарии автоматизации (связывают датчики и актуаторы)
    auto climateScenario = std::make_shared<AutomationScenario>(
        "Авто-обогрев Гостиной (< 20°C)",
        20.0, true, 75.0,
        std::vector<std::shared_ptr<Sensor>>{ tempLiving },
        std::vector<std::shared_ptr<Actuator>>{ heaterLiving });

    auto hallwayLightScenario = std::make_shared<AutomationScenario>(
        "Свет в прихожей по движению",
        1.0, false, 80.0,
        std::vector<std::shared_ptr<Sensor>>{ motionHall },
        std::vector<std::shared_ptr<Actuator>>{ lampHall });

    m_house->GetHub().AddScenario(climateScenario);
    m_house->GetHub().AddScenario(hallwayLightScenario);
}

void SimulatorApp::PrintHeader() const {
    std::cout << "========================================================================\n";
    std::cout << "          СИМУЛЯТОР УМНОГО ДОМА (КУРСОВОЙ ПРОЕКТ, C++20)                \n";
    std::cout << "   АлтГТУ им. И. И. Ползунова | Группа ПИ-51 | Тухватуллин И. Ф.        \n";
    std::cout << "========================================================================\n";
}

void SimulatorApp::PrintMenu() const {
    auto& hub = m_house->GetHub();
    std::cout << "\n------------------------------------------------------------------------\n";
    std::cout << "Дом: " << m_house->GetName()
              << " | Режим хаба: [" << ToString(hub.GetMode()) << "]"
              << " | Мощность: " << std::fixed << std::setprecision(0)
              << m_house->CalculateCurrentPower() << "/" << m_house->GetMaxPowerLimitWatts() << " Вт"
              << " | Новых увед.: " << m_owner->GetUnreadCount() << "\n";
    std::cout << "------------------------------------------------------------------------\n";
    std::cout << "  1. Состояние дома, комнат, устройств и сценариев (панель мониторинга)\n";
    std::cout << "  2. Настроить климат в комнате (UC-1, Сценарий 1)\n";
    std::cout << "  3. Управлять актуатором вручную (Правила 1 и 7)\n";
    std::cout << "  4. Провести цикл мониторинга и автоматизации (UC-2)\n";
    std::cout << "  5. Смоделировать отказ датчика / восстановить связь (Сценарий 2)\n";
    std::cout << "  6. Смоделировать резкую утечку тепла / открытое окно (Сценарий 3)\n";
    std::cout << "  7. Управление Владельца: комнаты, перенос, сценарии, политика охраны\n";
    std::cout << "  8. Аналитика (STL/ranges/span/variant), тарифы и уведомления\n";
    std::cout << "  9. Автоматическая комплексная демонстрация (Сценарии 1-3 + Правила 1-7)\n";
    std::cout << "  0. Выход\n";
    std::cout << "------------------------------------------------------------------------\n";
}

int SimulatorApp::ReadInt(const std::string& prompt, int minVal, int maxVal) {
    while (true) {
        std::cout << prompt;
        int val{};
        if (std::cin >> val && val >= minVal && val <= maxVal) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  ! Введите целое число от " << minVal << " до " << maxVal << ".\n";
    }
}

double SimulatorApp::ReadDouble(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        double val{};
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  ! Введите корректное число (например, 22.5).\n";
    }
}

void SimulatorApp::ShowHouseDashboard() const {
    const auto& hub = m_house->GetHub();
    std::cout << "\n=== ПАНЕЛЬ МОНИТОРИНГА: " << m_house->GetName() << " ===\n";
    std::cout << "Центральный хаб: " << hub.GetName()
              << " | Режим: " << ToString(hub.GetMode())
              << " | Политика охраны: " << hub.GetPolicyName() << "\n";
    std::cout << "Тариф: " << hub.GetTariffCalculator().GetRuleName()
              << " | Мощность сети: " << std::fixed << std::setprecision(0)
              << m_house->CalculateCurrentPower() << " / " << m_house->GetMaxPowerLimitWatts() << " Вт\n";

    std::cout << "\nКомнаты и устройства:\n";
    for (const auto& room : m_house->GetRooms()) {
        std::cout << "  * Комната '" << room->GetName() << "' (целевая t = "
                  << std::fixed << std::setprecision(1) << room->GetTargetTemperature()
                  << "°C, мощность = " << std::setprecision(0) << room->GetCurrentPower() << " Вт):\n";
        for (const auto& dev : room->GetDevices()) {
            std::cout << "      " << *dev << "\n";
        }
    }

    std::cout << "\nСценарии автоматизации (" << hub.GetScenarios().size() << "):\n";
    for (const auto& sc : hub.GetScenarios()) {
        std::cout << "  - " << sc->Describe() << "\n";
    }
}

void SimulatorApp::HandleConfigureClimate() {
    const auto& rooms = m_house->GetRooms();
    std::cout << "\nВыберите комнату для настройки климата:\n";
    for (std::size_t i = 0; i < rooms.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << rooms[i]->GetName()
                  << " (целевая: " << std::fixed << std::setprecision(1)
                  << rooms[i]->GetTargetTemperature() << "°C)\n";
    }
    int idx = ReadInt("Номер комнаты: ", 1, static_cast<int>(rooms.size())) - 1;
    double target = ReadDouble("Введите желаемую температуру [+5..+35]°C: ");
    try {
        m_house->ConfigureClimate(*m_resident, *rooms[static_cast<std::size_t>(idx)], target);
    } catch (const std::exception& ex) {
        std::cout << "  [ОТКАЗ] " << ex.what() << "\n";
    }
}

void SimulatorApp::HandleManualActuatorControl() {
    std::vector<std::shared_ptr<Actuator>> actuators;
    for (const auto& dev : m_house->GetHub().GetDevices()) {
        if (auto act = std::dynamic_pointer_cast<Actuator>(dev)) {
            actuators.push_back(act);
        }
    }
    std::cout << "\nДоступные актуаторы:\n";
    for (std::size_t i = 0; i < actuators.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << *actuators[i] << "\n";
    }
    int idx = ReadInt("Выберите актуатор: ", 1, static_cast<int>(actuators.size())) - 1;
    double level = ReadDouble("Задайте уровень мощности/яркости [0..100]% (0 = выкл): ");
    try {
        m_house->ControlActuatorManually(*actuators[static_cast<std::size_t>(idx)], level);
        std::cout << "  [OK] Команда выполнена: " << *actuators[static_cast<std::size_t>(idx)] << "\n";
    } catch (const std::exception& ex) {
        std::cout << "  [ОТКАЗ] " << ex.what() << "\n";
    }
}

void SimulatorApp::HandleRunMonitoringCycle() {
    m_house->GetHub().EnqueueCommand("SYNC_TIME");
    m_house->GetHub().EnqueueCommand("PING_TEST");
    m_house->GetHub().RunAutomationCycle(*m_house);
}

void SimulatorApp::HandleSimulateSensorFailure() {
    std::vector<std::shared_ptr<Sensor>> sensors;
    for (const auto& dev : m_house->GetHub().GetDevices()) {
        if (auto s = std::dynamic_pointer_cast<Sensor>(dev)) {
            sensors.push_back(s);
        }
    }
    std::cout << "\nДатчики дома:\n";
    for (std::size_t i = 0; i < sensors.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << *sensors[i] << "\n";
    }
    int idx = ReadInt("Выберите датчик: ", 1, static_cast<int>(sensors.size())) - 1;
    auto& sensor = sensors[static_cast<std::size_t>(idx)];
    std::cout << "  1. Разрядить батарею (0%) и запустить опрос (Сценарий 2)\n";
    std::cout << "  2. Восстановить связь и заряд (100%)\n";
    int action = ReadInt("Действие: ", 1, 2);
    if (action == 1) {
        sensor->SetBatteryLevel(0);
        m_house->GetHub().PollDevices();
    } else {
        sensor->RestoreOnline();
        for (auto& sc : m_house->GetHub().GetScenarios()) {
            if (sc->UsesSensor(sensor->GetId())) {
                sc->Resume();
            }
        }
        std::cout << "  [OK] Датчик '" << sensor->GetName() << "' восстановлен, зависимые сценарии возобновлены.\n";
    }
}

void SimulatorApp::HandleSimulateHeatLeak() {
    auto room = m_house->FindRoom("Гостиная");
    if (!room) return;
    auto ts = room->FindTemperatureSensor();
    if (!ts) return;

    std::cout << "\n[Сценарий 3] Моделирование открытого окна зимой в комнате 'Гостиная'...\n";
    ts->SetEnvironmentTemperature(22.0);
    [[maybe_unused]] double baseline = ts->ReadMeasurement();
    ts->SetEnvironmentTemperature(12.0); // Резкое падение +22°C -> +12°C
    m_house->GetHub().RunAutomationCycle(*m_house);

    std::cout << "\nЗакрываем окно и выполняем шаги восстановления температуры...\n";
    for (int i = 0; i < 4; ++i) {
        m_house->GetHub().RunAutomationCycle(*m_house);
        if (m_house->GetHub().GetMode() == HubMode::Normal) {
            break;
        }
    }
}

void SimulatorApp::HandleOwnerManagement() {
    std::cout << "\n=== МЕНЮ ВЛАДЕЛЬЦА (UC-3 и настройки системы) ===\n";
    std::cout << "  1. Сменить политику охраны (паттерн Strategy)\n";
    std::cout << "  2. Сменить тарифный план (std::function)\n";
    std::cout << "  3. Приостановить / возобновить сценарий\n";
    std::cout << "  4. Проверить динамический интерфейс IControllable (dynamic_cast)\n";
    std::cout << "  5. Вернуться в главное меню\n";
    int ch = ReadInt("Выбор: ", 1, 5);
    auto& hub = m_house->GetHub();
    if (ch == 1) {
        std::cout << "  1. Стандартный (Дневной)\n  2. Усиленный (Охрана периметра)\n  3. Тихий (Ночной)\n";
        int p = ReadInt("Политика: ", 1, 3);
        if (p == 1) hub.SetSecurityPolicy(std::make_unique<StandardSecurityPolicy>());
        else if (p == 2) hub.SetSecurityPolicy(std::make_unique<StrictSecurityPolicy>());
        else hub.SetSecurityPolicy(std::make_unique<SilentSecurityPolicy>());
    } else if (ch == 2) {
        std::cout << "  1. Стандартный (6,00 руб./кВт*ч)\n  2. Ночной льготный (3,00 руб./кВт*ч, потолок 50 руб.)\n";
        int t = ReadInt("Тариф: ", 1, 2);
        if (t == 1) {
            hub.GetTariffCalculator().SetRule("Стандартный (6,00 руб./кВт*ч)", [](int wh) {
                return EnergyCost::FromKopecks(static_cast<long long>(wh) * 6 / 10);
            });
        } else {
            hub.GetTariffCalculator().SetRule("Ночной льготный (3,00 руб., макс. 50 руб.)", [](int wh) {
                return std::min(EnergyCost::FromKopecks(static_cast<long long>(wh) * 3 / 10), EnergyCost{ 50, 0 });
            });
        }
        std::cout << "  [OK] Активный тариф: " << hub.GetTariffCalculator().GetRuleName() << "\n";
    } else if (ch == 3) {
        const auto& scs = hub.GetScenarios();
        for (std::size_t i = 0; i < scs.size(); ++i) {
            std::cout << "  " << (i + 1) << ". " << scs[i]->Describe() << "\n";
        }
        int idx = ReadInt("Выберите сценарий: ", 1, static_cast<int>(scs.size())) - 1;
        auto& sc = scs[static_cast<std::size_t>(idx)];
        if (sc->IsActive()) {
            sc->Suspend();
            std::cout << "  [OK] Сценарий приостановлен.\n";
        } else if (sc->Resume()) {
            std::cout << "  [OK] Сценарий возобновлён.\n";
        } else {
            std::cout << "  [ОТКАЗ] Невозможно возобновить: один из датчиков недоступен (Правило 3).\n";
        }
    } else if (ch == 4) {
        if (auto disp = hub.FindDevice("Табло-Гостиная")) {
            hub.TryToggleDevice(*disp);
        }
        if (auto lamp = hub.FindDevice("Лампа-Гостиная")) {
            hub.TryToggleDevice(*lamp);
            std::cout << "  Состояние лампы после переключения: " << *lamp << "\n";
        }
    }
}

void SimulatorApp::HandleAnalyticsAndNotifications() {
    auto& hub = m_house->GetHub();
    std::cout << "\n=== АНАЛИТИКА ЭНЕРГОПОТРЕБЛЕНИЯ И УВЕДОМЛЕНИЯ ===\n";

    // 1. std::array базовых тарифов
    std::cout << "Базовые суточные тарифы (std::array): Eco=" << DailyTariff(TariffZone::Eco)
              << ", Standard=" << DailyTariff(TariffZone::Standard)
              << ", Comfort=" << DailyTariff(TariffZone::Comfort) << "\n";

    // 2. std::map расходов по комнатам + std::span итог
    std::vector<EnergyCost> billValues;
    std::cout << "\nНакопленные расходы по комнатам (std::map):\n";
    if (hub.GetRoomBills().empty()) {
        std::cout << "  (пока нет записей — запустите климат или цикл мониторинга)\n";
    } else {
        for (const auto& [room, cost] : hub.GetRoomBills()) {
            std::cout << "  - " << room << ": " << cost << "\n";
            billValues.push_back(cost);
        }
        std::cout << "  Итого по дому (std::span): " << TotalEnergyCost(billValues) << "\n";
    }

    // 3. std::ranges + std::views::filter | std::views::transform
    const auto& events = hub.GetEventLog();
    AutomationMonitor monitor(500);
    std::cout << "\nВсего событий телеметрии: " << events.size()
              << " | С нагрузкой >= " << monitor.GetWattThreshold() << " Вт (захват [this]): "
              << monitor.CountHighLoadEvents(events) << "\n";

    auto activeAlerts = events
        | std::views::filter([](const DeviceEvent& ev) { return ev.alertLevel >= 3 && !ev.acknowledged; })
        | std::views::transform([](const DeviceEvent& ev) { return ev.roomName + " -> " + ev.deviceName; });
    std::cout << "Активные тревоги (views::filter | views::transform): ";
    int shown = 0;
    for (const auto& label : activeAlerts) {
        std::cout << "[" << label << "] ";
        ++shown;
    }
    if (shown == 0) std::cout << "(нет)";
    std::cout << "\n";

    // 4. std::variant + std::visit
    if (!hub.GetActionHistory().empty()) {
        std::cout << "\nЖурнал действий автоматизации (std::variant + std::visit):\n";
        for (const auto& act : hub.GetActionHistory()) {
            std::visit(Overloaded{
                [](const PushAlert& p) {
                    std::cout << "  [Push -> " << p.recipient << "] " << p.message << "\n";
                },
                [](const SirenAlarm& s) {
                    std::cout << "  [Сирена] " << s.volumeDb << " дБ, длительность " << s.durationSec << " сек.\n";
                },
                [](const PowerCutoff& c) {
                    std::cout << "  [Ограничение нагрузки] '" << c.zoneName
                              << "', экономия " << c.savedPerDay << "/сутки\n";
                }
            }, act);
        }
    }

    // 5. Уведомления владельца
    std::cout << "\nУведомления пользователя '" << m_owner->GetName() << "':\n";
    for (const auto& note : m_owner->GetNotifications()) {
        std::cout << "  " << note << "\n";
    }
    int readNow = m_owner->ReadNotifications();
    std::cout << "Отмечено прочитанными сейчас: " << readNow << "\n";
}

void SimulatorApp::RunInteractive() {
    PrintHeader();
    while (true) {
        PrintMenu();
        int choice = ReadInt("Выберите пункт меню [0-9]: ", 0, 9);
        switch (choice) {
            case 1: ShowHouseDashboard(); break;
            case 2: HandleConfigureClimate(); break;
            case 3: HandleManualActuatorControl(); break;
            case 4: HandleRunMonitoringCycle(); break;
            case 5: HandleSimulateSensorFailure(); break;
            case 6: HandleSimulateHeatLeak(); break;
            case 7: HandleOwnerManagement(); break;
            case 8: HandleAnalyticsAndNotifications(); break;
            case 9: RunFullDemo(); break;
            case 0:
                std::cout << "Завершение работы симулятора умного дома. До свидания!\n";
                return;
        }
    }
}

void SimulatorApp::RunFullDemo() {
    if (!m_house) {
        InitializeDefaultHouse();
    } else {
        // Сбрасываем модель при повторном запуске из меню
        InitializeDefaultHouse();
    }
    PrintHeader();
    std::cout << "\n>>> РЕЖИМ АВТОМАТИЧЕСКОЙ КОМПЛЕКСНОЙ ДЕМОНСТРАЦИИ (C++20) <<<\n";

    auto& hub = m_house->GetHub();
    auto livingRoom = m_house->FindRoom("Гостиная");
    auto bedroom = m_house->FindRoom("Спальня");
    auto hallway = m_house->FindRoom("Прихожая");

    // 0. Начальная панель состояния
    ShowHouseDashboard();

    // =========================================================================
    // СЦЕНАРИЙ 1 (UC-1): Автоматическое поддержание климата + Правило 2
    // =========================================================================
    std::cout << "\n========================================================================\n";
    std::cout << " ЭТАП 1. СЦЕНАРИЙ 1 (UC-1): АВТОМАТИЧЕСКОЕ ПОДДЕРЖАНИЕ КЛИМАТА\n";
    std::cout << "========================================================================\n";
    try {
        std::cout << "Проверка Правила 2 (попытка задать недопустимые +42°C):\n";
        m_house->ConfigureClimate(*m_resident, *livingRoom, 42.0);
    } catch (const InvalidParameterException& ex) {
        std::cout << "  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] " << ex.what() << "\n";
    }
    // Штатное выполнение Сценария 1: +18°C -> +22°C
    m_house->ConfigureClimate(*m_resident, *livingRoom, 22.0);

    // =========================================================================
    // СЦЕНАРИЙ 2 (UC-2 расш. 2a): Отказ датчика / потеря связи + Правила 3 и 5
    // =========================================================================
    std::cout << "\n========================================================================\n";
    std::cout << " ЭТАП 2. СЦЕНАРИЙ 2: ОТКАЗ ДАТЧИКА ДВИЖЕНИЯ И ЦЕЛОСТНОСТЬ СЦЕНАРИЕВ\n";
    std::cout << "========================================================================\n";
    auto motionHall = hallway->FindMotionSensor();
    try {
        std::cout << "Проверка Правила 5 (попытка задать заряд 125%):\n";
        motionHall->SetBatteryLevel(125);
    } catch (const InvalidParameterException& ex) {
        std::cout << "  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] " << ex.what() << "\n";
    }

    std::cout << "Разряд батареи '" << motionHall->GetName() << "' до 0% -> запуск опроса хабом:\n";
    motionHall->SetBatteryLevel(0);
    hub.PollDevices();

    std::cout << "Состояние сценариев после отказа датчика (Правило 3):\n";
    for (const auto& sc : hub.GetScenarios()) {
        std::cout << "  - " << sc->Describe() << "\n";
    }

    // Восстановление датчика для дальнейших тестов
    motionHall->RestoreOnline();
    for (auto& sc : hub.GetScenarios()) {
        if (sc->UsesSensor(motionHall->GetId())) sc->Resume();
    }

    // =========================================================================
    // СЦЕНАРИЙ 3 (UC-2 расш. 3a): Резкая утечка тепла + Аварийный режим + Strategy
    // =========================================================================
    std::cout << "\n========================================================================\n";
    std::cout << " ЭТАП 3. СЦЕНАРИЙ 3: РЕЗКАЯ УТЕЧКА ТЕПЛА (+22°C -> +12°C) И АВАРИЙНЫЙ РЕЖИМ\n";
    std::cout << "========================================================================\n";
    hub.SetSecurityPolicy(std::make_unique<StrictSecurityPolicy>());
    auto tempLiving = livingRoom->FindTemperatureSensor();
    tempLiving->SetEnvironmentTemperature(12.0); // Открыто окно зимой
    hub.EnqueueCommand("SYNC_TIME");
    hub.EnqueueCommand("PING_TEST");
    hub.RunAutomationCycle(*m_house);

    std::cout << "\nОкно закрыто — выполняется догрев до +22°C и возврат в «Штатный» режим:\n";
    for (int step = 0; step < 4; ++step) {
        hub.RunAutomationCycle(*m_house);
        if (hub.GetMode() == HubMode::Normal) break;
    }

    // =========================================================================
    // ЭТАП 4. ПРОВЕРКА ОСТАЛЬНЫХ ПРАВИЛ (1, 4, 7) И ООП-МЕХАНИЗМОВ (ЛР 4–7)
    // =========================================================================
    std::cout << "\n========================================================================\n";
    std::cout << " ЭТАП 4. ПРОВЕРКА ПРАВИЛ 1, 4, 7 И ООП-МЕХАНИЗМОВ (ЛР 4–7)\n";
    std::cout << "========================================================================\n";

    // Правило 1: запрет работы неисправного оборудования
    auto lampBedroom = bedroom->FindSmartLamp();
    lampBedroom->MarkFaulty();
    try {
        std::cout << "1) Правило 1 (команда неисправной лампе):\n";
        m_house->ControlActuatorManually(*lampBedroom, 80.0);
    } catch (const DeviceOfflineException& ex) {
        std::cout << "  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] " << ex.what() << "\n";
    }
    lampBedroom->RestoreOnline();

    // Правило 4: уникальность размещения устройства в комнатах
    try {
        std::cout << "2) Правило 4 (попытка разместить уже установленный термометр во второй комнате):\n";
        bedroom->PlaceDevice(tempLiving);
    } catch (const PlacementConflictException& ex) {
        std::cout << "  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] " << ex.what() << "\n";
    }

    // Правило 7: лимит электросети дома (2000 Вт + 1800 Вт = 3800 Вт > 3500 Вт)
    auto heaterLiving = livingRoom->FindHeater();
    auto heaterBedroom = bedroom->FindHeater();
    try {
        std::cout << "3) Правило 7 (включение двух обогревателей: 2000 + 1800 = 3800 Вт > лимита 3500 Вт):\n";
        m_house->ControlActuatorManually(*heaterLiving, 100.0);
        m_house->ControlActuatorManually(*heaterBedroom, 100.0);
    } catch (const PowerLimitExceededException& ex) {
        std::cout << "  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] " << ex.what() << "\n";
    }
    heaterLiving->Stop();

    // Паттерн Prototype (Clone) + dynamic_cast (IControllable vs PassiveDisplay)
    std::cout << "4) Паттерн Prototype (Clone) и dynamic_cast<IControllable*>:\n";
    auto clonedLamp = lampBedroom->Clone();
    std::cout << "  Клон устройства: " << *clonedLamp << "\n";
    if (auto disp = hub.FindDevice("Табло-Гостиная")) {
        hub.TryToggleDevice(*disp); // PassiveDisplay не реализует IControllable
    }

    // Шаблонный класс DeviceGroup<T> с концептом std::derived_from<T, IControllable> и MergeFrom<U>
    std::cout << "5) Шаблон DeviceGroup<T> (концепт C++20) и групповая команда:\n";
    DeviceGroup<SmartLamp> lampGroup("Освещение дома");
    lampGroup.Add(livingRoom->FindSmartLamp());
    lampGroup.Add(bedroom->FindSmartLamp());
    DeviceGroup<Actuator> allActuators("Все актуаторы");
    allActuators.MergeFrom(lampGroup);
    allActuators.BroadcastCommand("ECO");
    std::cout << "  Активных устройств в группе '" << allActuators.GetGroupName()
              << "': " << allActuators.CountActive() << "/" << allActuators.Size() << "\n";
    allActuators.BroadcastCommand("OFF");

    // Перегрузка FindDevice (по ID и по имени) + смена стратегии тарифа через std::function
    std::cout << "6) Статический полиморфизм (FindDevice по ID и по имени) + TariffCalculator:\n";
    auto byId = hub.FindDevice(tempLiving->GetId());
    auto byName = hub.FindDevice("Лампа-Прихожая");
    std::cout << "  FindDevice(ID=" << tempLiving->GetId() << "): " << (byId ? byId->GetName() : "нет")
              << " | FindDevice(\"Лампа-Прихожая\"): " << (byName ? byName->GetName() : "нет") << "\n";

    hub.GetTariffCalculator().SetRule("Ночной льготный (3,00 руб./кВт*ч)", [](int wh) {
        return EnergyCost::FromKopecks(static_cast<long long>(wh) * 3 / 10);
    });
    std::cout << "  Смена тарифа через std::function -> расчёт за 2000 Вт*ч: "
              << hub.GetTariffCalculator().CalculateForWattHours(2000) << "\n";

    // =========================================================================
    // ЭТАП 5. ИТОГОВАЯ АНАЛИТИКА И УВЕДОМЛЕНИЯ (STL, ranges, span, variant)
    // =========================================================================
    HandleAnalyticsAndNotifications();

    std::cout << "\n========================================================================\n";
    std::cout << " ДЕМОНСТРАЦИЯ C++20 УСПЕШНО ЗАВЕРШЕНА (ВСЕ 3 СЦЕНАРИЯ И 7 ПРАВИЛ OK)\n";
    std::cout << "========================================================================\n";
}

} // namespace smarthome
