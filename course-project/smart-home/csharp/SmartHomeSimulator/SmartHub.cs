#nullable enable
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;

namespace SmartHomeSimulator;

/// <summary>
/// Класс «ЦентральныйХаб» (Контроллер умного дома).
/// Реализует паттерны Mediator, Strategy (ISecurityPolicy + TariffCalculator),
/// Observer-подобную рассылку уведомлений, перегрузки FindDevice / RaiseAlarm и коллекции .NET.
/// </summary>
public sealed class SmartHub
{
    private ISecurityPolicy _securityPolicy;
    private readonly List<BaseDevice> _devices = new();
    private readonly List<AutomationScenario> _scenarios = new();
    private readonly List<User> _subscribers = new();
    private readonly LinkedList<string> _commandQueue = new();
    private readonly SortedDictionary<string, EnergyCost> _roomBills = new();
    private readonly List<DeviceEvent> _eventLog = new();
    private readonly List<AutomationAction> _actionHistory = new();

    public string Name { get; }
    public HubMode Mode { get; private set; } = HubMode.Normal;
    public string PolicyName => _securityPolicy.PolicyName;
    public TariffCalculator TariffCalculator { get; } = new();

    public IReadOnlyList<BaseDevice> Devices => _devices;
    public IReadOnlyList<AutomationScenario> Scenarios => _scenarios;
    public IReadOnlyDictionary<string, EnergyCost> RoomBills => _roomBills;
    public IReadOnlyList<DeviceEvent> EventLog => _eventLog;
    public IReadOnlyList<AutomationAction> ActionHistory => _actionHistory;

    public SmartHub(string name, ISecurityPolicy? policy = null)
    {
        Name = name;
        _securityPolicy = policy ?? new StandardSecurityPolicy();
    }

    public void SetMode(HubMode newMode)
    {
        if (Mode != newMode)
        {
            Console.WriteLine($"  [Хаб] Смена режима работы: {Mode.ToLabel()} -> {newMode.ToLabel()}");
            Mode = newMode;
        }
    }

    public void SetSecurityPolicy(ISecurityPolicy newPolicy)
    {
        Console.WriteLine($"  [Хаб] Политика охраны изменена: '{_securityPolicy.PolicyName}' -> '{newPolicy.PolicyName}'");
        _securityPolicy = newPolicy;
    }

    public void SubscribeUser(User user) => _subscribers.Add(user);

    public void RegisterDevice(BaseDevice device)
    {
        if (!_devices.Any(d => d.Id == device.Id))
        {
            _devices.Add(device);
        }
    }

    public void AddScenario(AutomationScenario scenario) => _scenarios.Add(scenario);

    // Перегрузка FindDevice (по имени и по ID — статический полиморфизм, ЛР 6)
    public BaseDevice? FindDevice(string name) => _devices.FirstOrDefault(d => d.Name == name);
    public BaseDevice? FindDevice(int id) => _devices.FirstOrDefault(d => d.Id == id);

    // Перегрузка RaiseAlarm (по имени и по BaseDevice — ЛР 6)
    public void RaiseAlarm(string deviceName, int severity)
    {
        string reaction = _securityPolicy.OnAlarm(deviceName, severity);
        if (severity >= 4)
        {
            _actionHistory.Add(new SirenAlarm(105, 30));
            SendNotification($"Тревога ({deviceName}): {reaction}", AlertLevel.Urgent);
        }
        else
        {
            _actionHistory.Add(new PushAlert("+7-999-510-01-00", reaction));
            SendNotification($"Оповещение ({deviceName}): {reaction}", AlertLevel.Warning);
        }
    }

    public void RaiseAlarm(BaseDevice device, int severity)
    {
        Console.WriteLine($"  [Хаб] Тревога от устройства [ID:{device.Id}] '{device.Name}'");
        RaiseAlarm(device.Name, severity);
    }

    /// <summary>Динамическая проверка интерфейса IControllable ('is IControllable', ЛР 5).</summary>
    public bool TryToggleDevice(BaseDevice device)
    {
        if (device is IControllable controllable)
        {
            if (controllable.IsActive) controllable.TurnOff();
            else controllable.TurnOn();
            return true;
        }
        Console.WriteLine($"  [Хаб] Устройство '{device.Name}' является пассивным и не поддерживает интерфейс IControllable.");
        return false;
    }

    public void SendNotification(string text, AlertLevel level)
    {
        foreach (var user in _subscribers)
        {
            user.ReceiveNotification(new Notification(text, level));
        }
        Console.WriteLine($"  [Уведомление {level.ToLabel()}] {text}");
    }

    /// <summary>Сценарий 2: обработка отказа датчика — статус Недоступен + приостановка сценариев.</summary>
    public void HandleSensorFailure(Sensor sensor)
    {
        sensor.MarkUnavailable();
        int suspendedCount = 0;
        foreach (var sc in _scenarios.Where(s => s.UsesSensor(sensor.Id) && s.IsActive))
        {
            sc.Suspend();
            suspendedCount++;
        }
        string msg = $"Отказ датчика '{sensor.Name}' (комната: {sensor.RoomName}). " +
                     $"Статус изменён на «Недоступен»; приостановлено сценариев: {suspendedCount}.";
        SendNotification(msg, AlertLevel.Warning);
        _actionHistory.Add(new PushAlert("+7-999-510-01-00", msg));
        _eventLog.Add(new DeviceEvent(sensor.RoomName, sensor.Name, 0, 4, false));
    }

    public void PollDevices()
    {
        Console.WriteLine($"  [Хаб] Опрос зарегистрированных устройств ({_devices.Count} шт.)...");
        foreach (var device in _devices)
        {
            if (!device.RespondToPoll())
            {
                if (device is Sensor sensor)
                {
                    HandleSensorFailure(sensor);
                }
                else
                {
                    SendNotification(
                        $"Устройство '{device.Name}' не отвечает на опрос (статус: {device.Status.ToLabel()}).",
                        AlertLevel.Warning);
                }
            }
        }
    }

    public void RunAutomationCycle(House house)
    {
        var inv = CultureInfo.InvariantCulture;
        Console.WriteLine($"\n--- Цикл мониторинга и автоматизации хаба '{Name}' (режим: {Mode.ToLabel()}) ---");

        PollDevices();

        foreach (var room in house.Rooms)
        {
            var ts = room.FindTemperatureSensor();
            var heater = room.FindHeater();
            if (ts is not null && heater is not null && heater.IsActive)
            {
                double delta = heater.GetHeatingDeltaPerStep();
                if (ts.EnvironmentTemperature < room.TargetTemperature)
                {
                    ts.SetEnvironmentTemperature(Math.Min(room.TargetTemperature, ts.EnvironmentTemperature + delta));
                }
            }
        }

        foreach (var device in _devices.Where(d => d.IsAvailableForWork()))
        {
            device.ExecuteCycle();
        }

        bool anyHeatLeak = false;
        foreach (var room in house.Rooms)
        {
            var ts = room.FindTemperatureSensor();
            var heater = room.FindHeater();
            if (ts is null || !ts.IsAvailableForWork()) continue;

            if (ts.DetectHeatLeak())
            {
                anyHeatLeak = true;
                SetMode(HubMode.Emergency);
                SendNotification(
                    $"Обнаружена резкая утечка тепла в помещении '{room.Name}' ({(int)ts.PreviousTemperature}°C -> {(int)ts.LastReading}°C)!",
                    AlertLevel.Urgent);
                _eventLog.Add(new DeviceEvent(room.Name, ts.Name, 5, 5, false));
                RaiseAlarm(ts, 5);

                if (heater is not null && heater.IsAvailableForWork())
                {
                    double needed = heater.CalculateAdditionalPowerFor(100.0);
                    if (house.CheckPowerLimit(needed))
                    {
                        heater.ActivateMaximum();
                        Console.WriteLine($"  [АВАРИЙНЫЙ НАГРЕВ] Обогреватель '{heater.Name}' переключён на максимальную мощность ({(int)heater.CurrentPowerWatts} Вт).");
                    }
                    else
                    {
                        SendNotification($"Не удалось включить аварийный обогрев в '{room.Name}': превышен лимит электросети (Правило 7).", AlertLevel.Urgent);
                    }
                }
            }
            else if (Mode == HubMode.Emergency && ts.LastReading >= room.TargetTemperature - 0.5)
            {
                if (heater is not null && heater.IsEmergencyMode)
                {
                    heater.Stop();
                    Console.WriteLine($"  [Стабилизация] Температура в '{room.Name}' восстановлена ({ts.LastReading.ToString("F1", inv)}°C). Обогреватель переведён в «Ожидание».");
                }
            }
        }

        if (Mode == HubMode.Emergency && !anyHeatLeak)
        {
            bool allStabilized = house.Rooms.All(r =>
            {
                var ts = r.FindTemperatureSensor();
                return ts is null || !ts.IsAvailableForWork() || ts.LastReading >= r.TargetTemperature - 0.5;
            });
            if (allStabilized)
            {
                SetMode(HubMode.Normal);
                SendNotification("Температура стабилизирована. Хаб возвращён в «Штатный» режим.", AlertLevel.Info);
            }
        }

        if (Mode == HubMode.Normal)
        {
            foreach (var sc in _scenarios)
            {
                if (!sc.IsReady())
                {
                    if (sc.IsActive)
                    {
                        Console.WriteLine($"  [Сценарий '{sc.Name}'] Пропущен: один из датчиков недоступен (Правило 3).");
                    }
                    continue;
                }
                if (sc.EvaluateCondition())
                {
                    double availablePower = Math.Max(0.0, house.MaxPowerLimitWatts - house.CalculateCurrentPower());
                    try
                    {
                        if (sc.Execute(availablePower))
                        {
                            Console.WriteLine($"  [Сценарий '{sc.Name}'] Выполнен успешно.");
                        }
                    }
                    catch (PowerLimitExceededException ex)
                    {
                        SendNotification($"Сценарий '{sc.Name}' отложен: {ex.Message}", AlertLevel.Warning);
                        _actionHistory.Add(new PowerCutoff(sc.Name, new EnergyCost(18, 50)));
                    }
                }
            }
        }

        foreach (var room in house.Rooms)
        {
            double p = room.GetCurrentPower();
            if (p > 0.0)
            {
                RecordRoomUsage(room.Name, "Актуаторы комнаты", (int)p, 0);
            }
        }

        ProcessCommandQueue();

        Console.WriteLine($"  [Итог цикла] Режим: {Mode.ToLabel()} | Текущая мощность дома: {(int)house.CalculateCurrentPower()} / {(int)house.MaxPowerLimitWatts} Вт.");
    }

    public void EnqueueCommand(string command) => _commandQueue.AddLast(command);

    public void ProcessCommandQueue()
    {
        if (_commandQueue.Count == 0) return;
        var pingNode = _commandQueue.Find("PING_TEST");
        if (pingNode is not null)
        {
            _commandQueue.AddBefore(pingNode, "CHECK_BATTERY");
            _commandQueue.Remove(pingNode);
        }
        var sorted = _commandQueue.OrderBy(c => c, StringComparer.Ordinal).ToList();
        Console.WriteLine($"  [Очередь команд LinkedList] Выполнено команд: {sorted.Count} ({string.Join(", ", sorted)})");
        _commandQueue.Clear();
    }

    public void RecordRoomUsage(string roomName, string deviceName, int watts, int alertLevel = 0)
    {
        var cost = TariffCalculator.CalculateForWattHours(watts);
        _roomBills[roomName] = _roomBills.GetValueOrDefault(roomName) + cost;
        _eventLog.Add(new DeviceEvent(roomName, deviceName, watts, alertLevel, alertLevel == 0));
    }
}
