#nullable enable
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Runtime.InteropServices;

namespace SmartHomeSimulator;

/// <summary>Консольный интерфейс симулятора умного дома (интерактивное меню + режим --demo).</summary>
public sealed class SimulatorApp
{
    private House _house = null!;
    private User _owner = null!;
    private User _resident = null!;

    public SimulatorApp(bool autoInit = true)
    {
        if (autoInit)
        {
            InitializeDefaultHouse();
        }
    }

    private void InitializeDefaultHouse()
    {
        _house = new House("Умный дом (квартира ПИ-51)", 3500.0, "ЦентральныйХаб-v3");
        _owner = _house.AddUser("Тухватуллин И. Ф.", UserRole.Owner);
        _resident = _house.AddUser("Жилец-Гость", UserRole.Resident);

        var livingRoom = _house.AddRoom("Гостиная", 22.0);
        var bedroom = _house.AddRoom("Спальня", 21.0);
        var hallway = _house.AddRoom("Прихожая", 20.0);

        var tempLiving = new TemperatureSensor("Термометр-Гостиная", 18.0, "SN-T-101", 96);
        var heaterLiving = new Heater("Обогреватель-Гостиная", 2000.0);
        var lampLiving = new SmartLamp("Лампа-Гостиная", 60.0);
        var displayLiving = new PassiveDisplay("Табло-Гостиная", "Климат: ожидание");

        var tempBedroom = new TemperatureSensor("Термометр-Спальня", 21.0, "SN-T-102", 88);
        var heaterBedroom = new Heater("Обогреватель-Спальня", 1800.0);
        var lampBedroom = new SmartLamp("Лампа-Спальня", 45.0);

        var motionHall = new MotionSensor("ДатчикДвижения-Прихожая", 7, 92);
        var lampHall = new SmartLamp("Лампа-Прихожая", 40.0);

        void RegisterInRoom(Room room, BaseDevice dev)
        {
            room.PlaceDevice(dev);
            _house.Hub.RegisterDevice(dev);
        }

        RegisterInRoom(livingRoom, tempLiving);
        RegisterInRoom(livingRoom, heaterLiving);
        RegisterInRoom(livingRoom, lampLiving);
        RegisterInRoom(livingRoom, displayLiving);

        RegisterInRoom(bedroom, tempBedroom);
        RegisterInRoom(bedroom, heaterBedroom);
        RegisterInRoom(bedroom, lampBedroom);

        RegisterInRoom(hallway, motionHall);
        RegisterInRoom(hallway, lampHall);

        _house.Hub.AddScenario(new AutomationScenario(
            "Авто-обогрев Гостиной (< 20°C)",
            20.0, true, 75.0,
            new Sensor[] { tempLiving },
            new Actuator[] { heaterLiving }));

        _house.Hub.AddScenario(new AutomationScenario(
            "Свет в прихожей по движению",
            1.0, false, 80.0,
            new Sensor[] { motionHall },
            new Actuator[] { lampHall }));
    }

    private void PrintHeader()
    {
        Console.WriteLine("========================================================================");
        Console.WriteLine("          СИМУЛЯТОР УМНОГО ДОМА (КУРСОВОЙ ПРОЕКТ, C# .NET 8)            ");
        Console.WriteLine("   АлтГТУ им. И. И. Ползунова | Группа ПИ-51 | Тухватуллин И. Ф.        ");
        Console.WriteLine("========================================================================");
    }

    private void PrintMenu()
    {
        var hub = _house.Hub;
        Console.WriteLine("\n------------------------------------------------------------------------");
        Console.WriteLine($"Дом: {_house.Name} | Режим хаба: [{hub.Mode.ToLabel()}] | " +
                          $"Мощность: {(int)_house.CalculateCurrentPower()}/{(int)_house.MaxPowerLimitWatts} Вт | " +
                          $"Новых увед.: {_owner.GetUnreadCount()}");
        Console.WriteLine("------------------------------------------------------------------------");
        Console.WriteLine("  1. Состояние дома, комнат, устройств и сценариев (панель мониторинга)");
        Console.WriteLine("  2. Настроить климат в комнате (UC-1, Сценарий 1)");
        Console.WriteLine("  3. Управлять актуатором вручную (Правила 1 и 7)");
        Console.WriteLine("  4. Провести цикл мониторинга и автоматизации (UC-2)");
        Console.WriteLine("  5. Смоделировать отказ датчика / восстановить связь (Сценарий 2)");
        Console.WriteLine("  6. Смоделировать резкую утечку тепла / открытое окно (Сценарий 3)");
        Console.WriteLine("  7. Управление Владельца: комнаты, сценарии, политика охраны");
        Console.WriteLine("  8. Аналитика (LINQ / Span / abstract record), тарифы и уведомления");
        Console.WriteLine("  9. Автоматическая комплексная демонстрация (Сценарии 1-3 + Правила 1-7)");
        Console.WriteLine("  0. Выход");
        Console.WriteLine("------------------------------------------------------------------------");
    }

    private static int ReadInt(string prompt, int minVal, int maxVal)
    {
        while (true)
        {
            Console.Write(prompt);
            if (int.TryParse(Console.ReadLine(), out int val) && val >= minVal && val <= maxVal)
            {
                return val;
            }
            Console.WriteLine($"  ! Введите целое число от {minVal} до {maxVal}.");
        }
    }

    private static double ReadDouble(string prompt)
    {
        while (true)
        {
            Console.Write(prompt);
            string? raw = Console.ReadLine()?.Replace(',', '.');
            if (double.TryParse(raw, NumberStyles.Float, CultureInfo.InvariantCulture, out double val))
            {
                return val;
            }
            Console.WriteLine("  ! Введите корректное число (например, 22.5).");
        }
    }

    private void ShowHouseDashboard()
    {
        var hub = _house.Hub;
        var inv = CultureInfo.InvariantCulture;
        Console.WriteLine($"\n=== ПАНЕЛЬ МОНИТОРИНГА: {_house.Name} ===");
        Console.WriteLine($"Центральный хаб: {hub.Name} | Режим: {hub.Mode.ToLabel()} | Политика охраны: {hub.PolicyName}");
        Console.WriteLine($"Тариф: {hub.TariffCalculator.RuleName} | Мощность сети: {(int)_house.CalculateCurrentPower()} / {(int)_house.MaxPowerLimitWatts} Вт");

        Console.WriteLine("\nКомнаты и устройства:");
        foreach (var room in _house.Rooms)
        {
            Console.WriteLine($"  * Комната '{room.Name}' (целевая t = {room.TargetTemperature.ToString("F1", inv)}°C, мощность = {(int)room.GetCurrentPower()} Вт):");
            foreach (var dev in room.Devices)
            {
                Console.WriteLine($"      {dev}");
            }
        }

        Console.WriteLine($"\nСценарии автоматизации ({hub.Scenarios.Count}):");
        foreach (var sc in hub.Scenarios)
        {
            Console.WriteLine($"  - {sc.Describe()}");
        }
    }

    private void HandleConfigureClimate()
    {
        var inv = CultureInfo.InvariantCulture;
        Console.WriteLine("\nВыберите комнату для настройки климата:");
        for (int i = 0; i < _house.Rooms.Count; i++)
        {
            Console.WriteLine($"  {i + 1}. {_house.Rooms[i].Name} (целевая: {_house.Rooms[i].TargetTemperature.ToString("F1", inv)}°C)");
        }
        int idx = ReadInt("Номер комнаты: ", 1, _house.Rooms.Count) - 1;
        double target = ReadDouble("Введите желаемую температуру [+5..+35]°C: ");
        try
        {
            _house.ConfigureClimate(_resident, _house.Rooms[idx], target);
        }
        catch (Exception ex)
        {
            Console.WriteLine($"  [ОТКАЗ] {ex.Message}");
        }
    }

    private void HandleManualActuatorControl()
    {
        var actuators = _house.Hub.Devices.OfType<Actuator>().ToList();
        Console.WriteLine("\nДоступные актуаторы:");
        for (int i = 0; i < actuators.Count; i++)
        {
            Console.WriteLine($"  {i + 1}. {actuators[i]}");
        }
        int idx = ReadInt("Выберите актуатор: ", 1, actuators.Count) - 1;
        double level = ReadDouble("Задайте уровень мощности/яркости [0..100]% (0 = выкл): ");
        try
        {
            _house.ControlActuatorManually(actuators[idx], level);
            Console.WriteLine($"  [OK] Команда выполнена: {actuators[idx]}");
        }
        catch (Exception ex)
        {
            Console.WriteLine($"  [ОТКАЗ] {ex.Message}");
        }
    }

    private void HandleRunMonitoringCycle()
    {
        _house.Hub.EnqueueCommand("SYNC_TIME");
        _house.Hub.EnqueueCommand("PING_TEST");
        _house.Hub.RunAutomationCycle(_house);
    }

    private void HandleSimulateSensorFailure()
    {
        var sensors = _house.Hub.Devices.OfType<Sensor>().ToList();
        Console.WriteLine("\nДатчики дома:");
        for (int i = 0; i < sensors.Count; i++)
        {
            Console.WriteLine($"  {i + 1}. {sensors[i]}");
        }
        int idx = ReadInt("Выберите датчик: ", 1, sensors.Count) - 1;
        Console.WriteLine("  1. Разрядить батарею (0%) и запустить опрос (Сценарий 2)");
        Console.WriteLine("  2. Восстановить связь и заряд (100%)");
        int action = ReadInt("Действие: ", 1, 2);
        if (action == 1)
        {
            sensors[idx].SetBatteryLevel(0);
            _house.Hub.PollDevices();
        }
        else
        {
            sensors[idx].RestoreOnline();
            foreach (var sc in _house.Hub.Scenarios.Where(s => s.UsesSensor(sensors[idx].Id)))
            {
                sc.Resume();
            }
            Console.WriteLine($"  [OK] Датчик '{sensors[idx].Name}' восстановлен, зависимые сценарии возобновлены.");
        }
    }

    private void HandleSimulateHeatLeak()
    {
        var room = _house.FindRoom("Гостиная");
        var ts = room?.FindTemperatureSensor();
        if (room is null || ts is null) return;

        Console.WriteLine("\n[Сценарий 3] Моделирование открытого окна зимой в комнате 'Гостиная'...");
        ts.SetEnvironmentTemperature(22.0);
        ts.ReadMeasurement();
        ts.SetEnvironmentTemperature(12.0);
        _house.Hub.RunAutomationCycle(_house);

        Console.WriteLine("\nЗакрываем окно и выполняем шаги восстановления температуры...");
        for (int i = 0; i < 4; i++)
        {
            _house.Hub.RunAutomationCycle(_house);
            if (_house.Hub.Mode == HubMode.Normal) break;
        }
    }

    private void HandleOwnerManagement()
    {
        Console.WriteLine("\n=== МЕНЮ ВЛАДЕЛЬЦА (UC-3 и настройки системы) ===");
        Console.WriteLine("  1. Сменить политику охраны (паттерн Strategy)");
        Console.WriteLine("  2. Сменить тарифный план (Func<int, EnergyCost>)");
        Console.WriteLine("  3. Приостановить / возобновить сценарий");
        Console.WriteLine("  4. Проверить динамический интерфейс IControllable (is IControllable)");
        Console.WriteLine("  5. Вернуться в главное меню");
        int ch = ReadInt("Выбор: ", 1, 5);
        var hub = _house.Hub;
        if (ch == 1)
        {
            Console.WriteLine("  1. Стандартный (Дневной)\n  2. Усиленный (Охрана периметра)\n  3. Тихий (Ночной)");
            int p = ReadInt("Политика: ", 1, 3);
            ISecurityPolicy policy = p switch
            {
                1 => new StandardSecurityPolicy(),
                2 => new StrictSecurityPolicy(),
                _ => new SilentSecurityPolicy()
            };
            hub.SetSecurityPolicy(policy);
        }
        else if (ch == 2)
        {
            Console.WriteLine("  1. Стандартный (6,00 руб./кВт*ч)\n  2. Ночной льготный (3,00 руб./кВт*ч, потолок 50 руб.)");
            int t = ReadInt("Тариф: ", 1, 2);
            if (t == 1)
            {
                hub.TariffCalculator.SetRule("Стандартный (6,00 руб./кВт*ч)",
                    wh => EnergyCost.FromKopecks((long)wh * 6 / 10));
            }
            else
            {
                hub.TariffCalculator.SetRule("Ночной льготный (3,00 руб., макс. 50 руб.)", wh =>
                {
                    var discounted = EnergyCost.FromKopecks((long)wh * 3 / 10);
                    var cap = new EnergyCost(50, 0);
                    return discounted < cap ? discounted : cap;
                });
            }
            Console.WriteLine($"  [OK] Активный тариф: {hub.TariffCalculator.RuleName}");
        }
        else if (ch == 3)
        {
            for (int i = 0; i < hub.Scenarios.Count; i++)
            {
                Console.WriteLine($"  {i + 1}. {hub.Scenarios[i].Describe()}");
            }
            int idx = ReadInt("Выберите сценарий: ", 1, hub.Scenarios.Count) - 1;
            var sc = hub.Scenarios[idx];
            if (sc.IsActive)
            {
                sc.Suspend();
                Console.WriteLine("  [OK] Сценарий приостановлен.");
            }
            else if (sc.Resume())
            {
                Console.WriteLine("  [OK] Сценарий возобновлён.");
            }
            else
            {
                Console.WriteLine("  [ОТКАЗ] Невозможно возобновить: один из датчиков недоступен (Правило 3).");
            }
        }
        else if (ch == 4)
        {
            if (hub.FindDevice("Табло-Гостиная") is { } disp) hub.TryToggleDevice(disp);
            if (hub.FindDevice("Лампа-Гостиная") is { } lamp)
            {
                hub.TryToggleDevice(lamp);
                Console.WriteLine($"  Состояние лампы после переключения: {lamp}");
            }
        }
    }

    private void HandleAnalyticsAndNotifications()
    {
        var hub = _house.Hub;
        Console.WriteLine("\n=== АНАЛИТИКА ЭНЕРГОПОТРЕБЛЕНИЯ И УВЕДОМЛЕНИЯ ===");

        Console.WriteLine($"Базовые суточные тарифы (EnergyCost[]): Eco={SmartAnalytics.DailyTariff(TariffZone.Eco)}, " +
                          $"Standard={SmartAnalytics.DailyTariff(TariffZone.Standard)}, Comfort={SmartAnalytics.DailyTariff(TariffZone.Comfort)}");

        Console.WriteLine("\nНакопленные расходы по комнатам (SortedDictionary):");
        if (hub.RoomBills.Count == 0)
        {
            Console.WriteLine("  (пока нет записей — запустите климат или цикл мониторинга)");
        }
        else
        {
            var billValues = new List<EnergyCost>();
            foreach (var (room, cost) in hub.RoomBills)
            {
                Console.WriteLine($"  - {room}: {cost}");
                billValues.Add(cost);
            }
            ReadOnlySpan<EnergyCost> span = CollectionsMarshal.AsSpan(billValues);
            Console.WriteLine($"  Итого по дому (ReadOnlySpan): {SmartAnalytics.TotalEnergyCost(span)}");
        }

        var monitor = new AutomationMonitor(500);
        Console.WriteLine($"\nВсего событий телеметрии: {hub.EventLog.Count} | С нагрузкой >= {monitor.WattThreshold} Вт: {monitor.CountHighLoadEvents(hub.EventLog)}");

        var activeAlerts = hub.EventLog
            .Where(ev => ev.AlertLevel >= 3 && !ev.Acknowledged)
            .Select(ev => $"{ev.RoomName} -> {ev.DeviceName}")
            .ToList();
        Console.WriteLine($"Активные тревоги (LINQ Where | Select): {(activeAlerts.Count == 0 ? "(нет)" : string.Join(" ", activeAlerts.Select(a => $"[{a}]")))}");

        if (hub.ActionHistory.Count > 0)
        {
            Console.WriteLine("\nЖурнал действий автоматизации (abstract record + switch):");
            foreach (var act in hub.ActionHistory)
            {
                string line = act switch
                {
                    PushAlert p => $"  [Push -> {p.Recipient}] {p.Message}",
                    SirenAlarm s => $"  [Сирена] {s.VolumeDb} дБ, длительность {s.DurationSec} сек.",
                    PowerCutoff c => $"  [Ограничение нагрузки] '{c.ZoneName}', экономия {c.SavedPerDay}/сутки",
                    _ => "  [Неизвестное действие]"
                };
                Console.WriteLine(line);
            }
        }

        Console.WriteLine($"\nУведомления пользователя '{_owner.Name}':");
        foreach (var note in _owner.Notifications)
        {
            Console.WriteLine($"  {note}");
        }
        int readNow = _owner.ReadNotifications();
        Console.WriteLine($"Отмечено прочитанными сейчас: {readNow}");
    }

    public void RunInteractive()
    {
        PrintHeader();
        while (true)
        {
            PrintMenu();
            int choice = ReadInt("Выберите пункт меню [0-9]: ", 0, 9);
            switch (choice)
            {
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
                    Console.WriteLine("Завершение работы симулятора умного дома. До свидания!");
                    return;
            }
        }
    }

    public void RunFullDemo()
    {
        InitializeDefaultHouse();
        PrintHeader();
        Console.WriteLine("\n>>> РЕЖИМ АВТОМАТИЧЕСКОЙ КОМПЛЕКСНОЙ ДЕМОНСТРАЦИИ (C# .NET 8) <<<");

        var hub = _house.Hub;
        var livingRoom = _house.FindRoom("Гостиная")!;
        var bedroom = _house.FindRoom("Спальня")!;
        var hallway = _house.FindRoom("Прихожая")!;

        ShowHouseDashboard();

        Console.WriteLine("\n========================================================================");
        Console.WriteLine(" ЭТАП 1. СЦЕНАРИЙ 1 (UC-1): АВТОМАТИЧЕСКОЕ ПОДДЕРЖАНИЕ КЛИМАТА");
        Console.WriteLine("========================================================================");
        try
        {
            Console.WriteLine("Проверка Правила 2 (попытка задать недопустимые +42°C):");
            _house.ConfigureClimate(_resident, livingRoom, 42.0);
        }
        catch (InvalidParameterException ex)
        {
            Console.WriteLine($"  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] {ex.Message}");
        }
        _house.ConfigureClimate(_resident, livingRoom, 22.0);

        Console.WriteLine("\n========================================================================");
        Console.WriteLine(" ЭТАП 2. СЦЕНАРИЙ 2: ОТКАЗ ДАТЧИКА ДВИЖЕНИЯ И ЦЕЛОСТНОСТЬ СЦЕНАРИЕВ");
        Console.WriteLine("========================================================================");
        var motionHall = hallway.FindMotionSensor()!;
        try
        {
            Console.WriteLine("Проверка Правила 5 (попытка задать заряд 125%):");
            motionHall.SetBatteryLevel(125);
        }
        catch (InvalidParameterException ex)
        {
            Console.WriteLine($"  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] {ex.Message}");
        }

        Console.WriteLine($"Разряд батареи '{motionHall.Name}' до 0% -> запуск опроса хабом:");
        motionHall.SetBatteryLevel(0);
        hub.PollDevices();

        Console.WriteLine("Состояние сценариев после отказа датчика (Правило 3):");
        foreach (var sc in hub.Scenarios)
        {
            Console.WriteLine($"  - {sc.Describe()}");
        }

        motionHall.RestoreOnline();
        foreach (var sc in hub.Scenarios.Where(s => s.UsesSensor(motionHall.Id)))
        {
            sc.Resume();
        }

        Console.WriteLine("\n========================================================================");
        Console.WriteLine(" ЭТАП 3. СЦЕНАРИЙ 3: РЕЗКАЯ УТЕЧКА ТЕПЛА (+22°C -> +12°C) И АВАРИЙНЫЙ РЕЖИМ");
        Console.WriteLine("========================================================================");
        hub.SetSecurityPolicy(new StrictSecurityPolicy());
        var tempLiving = livingRoom.FindTemperatureSensor()!;
        tempLiving.SetEnvironmentTemperature(12.0);
        hub.EnqueueCommand("SYNC_TIME");
        hub.EnqueueCommand("PING_TEST");
        hub.RunAutomationCycle(_house);

        Console.WriteLine("\nОкно закрыто — выполняется догрев до +22°C и возврат в «Штатный» режим:");
        for (int step = 0; step < 4; step++)
        {
            hub.RunAutomationCycle(_house);
            if (hub.Mode == HubMode.Normal) break;
        }

        Console.WriteLine("\n========================================================================");
        Console.WriteLine(" ЭТАП 4. ПРОВЕРКА ПРАВИЛ 1, 4, 7 И ООП-МЕХАНИЗМОВ (ЛР 4–7)");
        Console.WriteLine("========================================================================");

        var lampBedroom = bedroom.FindSmartLamp()!;
        lampBedroom.MarkFaulty();
        try
        {
            Console.WriteLine("1) Правило 1 (команда неисправной лампе):");
            _house.ControlActuatorManually(lampBedroom, 80.0);
        }
        catch (DeviceOfflineException ex)
        {
            Console.WriteLine($"  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] {ex.Message}");
        }
        lampBedroom.RestoreOnline();

        try
        {
            Console.WriteLine("2) Правило 4 (попытка разместить уже установленный термометр во второй комнате):");
            bedroom.PlaceDevice(tempLiving);
        }
        catch (PlacementConflictException ex)
        {
            Console.WriteLine($"  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] {ex.Message}");
        }

        var heaterLiving = livingRoom.FindHeater()!;
        var heaterBedroom = bedroom.FindHeater()!;
        try
        {
            Console.WriteLine("3) Правило 7 (включение двух обогревателей: 2000 + 1800 = 3800 Вт > лимита 3500 Вт):");
            _house.ControlActuatorManually(heaterLiving, 100.0);
            _house.ControlActuatorManually(heaterBedroom, 100.0);
        }
        catch (PowerLimitExceededException ex)
        {
            Console.WriteLine($"  [ПЕРЕХВАТ ИСКЛЮЧЕНИЯ] {ex.Message}");
        }
        heaterLiving.Stop();

        Console.WriteLine("4) Паттерн Prototype (Clone) и проверка 'is IControllable':");
        var clonedLamp = lampBedroom.Clone();
        Console.WriteLine($"  Клон устройства: {clonedLamp}");
        if (hub.FindDevice("Табло-Гостиная") is { } disp)
        {
            hub.TryToggleDevice(disp);
        }

        Console.WriteLine("5) Обобщённый класс DeviceGroup<T> (ограничение where T : BaseDevice, IControllable) и MergeFrom<U>:");
        var lampGroup = new DeviceGroup<SmartLamp>("Освещение дома");
        lampGroup.Add(livingRoom.FindSmartLamp()!);
        lampGroup.Add(bedroom.FindSmartLamp()!);
        var allActuators = new DeviceGroup<Actuator>("Все актуаторы");
        allActuators.MergeFrom(lampGroup);
        allActuators.BroadcastCommand("ECO");
        Console.WriteLine($"  Активных устройств в группе '{allActuators.GroupName}': {allActuators.CountActive()}/{allActuators.Count}");
        allActuators.BroadcastCommand("OFF");

        Console.WriteLine("6) Статический полиморфизм (FindDevice по ID и по имени) + TariffCalculator:");
        var byId = hub.FindDevice(tempLiving.Id);
        var byName = hub.FindDevice("Лампа-Прихожая");
        Console.WriteLine($"  FindDevice(ID={tempLiving.Id}): {byId?.Name ?? "нет"} | FindDevice(\"Лампа-Прихожая\"): {byName?.Name ?? "нет"}");

        hub.TariffCalculator.SetRule("Ночной льготный (3,00 руб./кВт*ч)",
            wh => EnergyCost.FromKopecks((long)wh * 3 / 10));
        Console.WriteLine($"  Смена тарифа через Func<int, EnergyCost> -> расчёт за 2000 Вт*ч: {hub.TariffCalculator.CalculateForWattHours(2000)}");

        HandleAnalyticsAndNotifications();

        Console.WriteLine("\n========================================================================");
        Console.WriteLine(" ДЕМОНСТРАЦИЯ C# (.NET 8) УСПЕШНО ЗАВЕРШЕНА (ВСЕ 3 СЦЕНАРИЯ И 7 ПРАВИЛ OK)");
        Console.WriteLine("========================================================================");
    }
}
