#nullable enable
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;

namespace SmartHomeSimulator;

/// <summary>
/// Класс «Дом» (композиционно владеет комнатами 1..* и ровно одним SmartHub — Правило 6).
/// Контролирует общий лимит электросети (Правило 7).
/// </summary>
public sealed class House
{
    private readonly List<Room> _rooms = new();
    private readonly List<User> _users = new();

    public string Name { get; }
    public double MaxPowerLimitWatts { get; }
    public SmartHub Hub { get; }
    public IReadOnlyList<Room> Rooms => _rooms;
    public IReadOnlyList<User> Users => _users;

    public House(string name, double maxPowerLimitWatts, string hubName = "ЦентральныйХаб-v3")
    {
        if (string.IsNullOrWhiteSpace(name))
        {
            throw new InvalidParameterException("название дома", "не может быть пустым.");
        }
        if (maxPowerLimitWatts < 500.0)
        {
            throw new InvalidParameterException("лимит мощности дома", "должен быть не менее 500 Вт.");
        }
        Name = name;
        MaxPowerLimitWatts = maxPowerLimitWatts;
        Hub = new SmartHub(hubName);
    }

    public Room AddRoom(string roomName, double initialTargetTemp = 22.0)
    {
        if (FindRoom(roomName) is not null)
        {
            throw new InvalidParameterException("комната", "комната с таким именем уже существует.");
        }
        var room = new Room(roomName, initialTargetTemp);
        _rooms.Add(room);
        return room;
    }

    public User AddUser(string userName, UserRole role)
    {
        var user = new User(userName, role);
        _users.Add(user);
        Hub.SubscribeUser(user);
        return user;
    }

    public Room? FindRoom(string name) => _rooms.FirstOrDefault(r => r.Name == name);

    /// <summary>Правило 7: суммарная текущая мощность всех актуаторов дома.</summary>
    public double CalculateCurrentPower() => _rooms.Sum(r => r.GetCurrentPower());

    /// <summary>Включаемый вариант использования «Проверить лимит энергопотребления».</summary>
    public bool CheckPowerLimit(double additionalWatts) =>
        (CalculateCurrentPower() + additionalWatts) <= MaxPowerLimitWatts;

    /// <summary>UC-1 / Сценарий 1: настройка климата с проверкой Правил 1, 2 и 7.</summary>
    public bool ConfigureClimate(User user, Room room, double targetTemp)
    {
        var inv = CultureInfo.InvariantCulture;
        Console.WriteLine($"\n[UC-1] Пользователь '{user.Name}' ({user.Role.ToLabel()}) устанавливает климат в комнате '{room.Name}' на {targetTemp.ToString("F1", inv)}°C.");

        room.SetTargetTemperature(targetTemp); // Правило 2

        var tempSensor = room.FindTemperatureSensor();
        var heater = room.FindHeater();
        if (tempSensor is null || heater is null)
        {
            Hub.SendNotification($"В комнате '{room.Name}' отсутствует датчик температуры или обогреватель.", AlertLevel.Warning);
            return false;
        }

        if (!tempSensor.IsAvailableForWork() || !heater.IsAvailableForWork())
        {
            Hub.SendNotification($"Невозможно запустить обогрев в '{room.Name}': оборудование выключено/неисправно (Правило 1).", AlertLevel.Warning);
            return false;
        }

        double currentTemp = tempSensor.ReadMeasurement();
        Console.WriteLine($"  Текущая температура: {currentTemp.ToString("F1", inv)}°C, целевая: {targetTemp.ToString("F1", inv)}°C.");

        if (currentTemp >= targetTemp)
        {
            heater.Stop();
            Console.WriteLine("  Нагрев не требуется. Обогреватель переведён в режим «Ожидание».");
            return true;
        }

        double neededWatts = heater.CalculateAdditionalPowerFor(100.0);
        if (!CheckPowerLimit(neededWatts))
        {
            throw new PowerLimitExceededException(CalculateCurrentPower() + neededWatts, MaxPowerLimitWatts);
        }

        heater.ExecuteLevelCommand(100.0);
        Console.WriteLine($"  Обогреватель '{heater.Name}' включён ({(int)heater.CurrentPowerWatts} Вт). Нагрев помещения:");

        int step = 0;
        while (currentTemp < targetTemp && step < 15)
        {
            step++;
            double nextTemp = Math.Min(targetTemp, currentTemp + heater.GetHeatingDeltaPerStep());
            tempSensor.SetEnvironmentTemperature(nextTemp);
            currentTemp = tempSensor.ReadMeasurement();
            Hub.RecordRoomUsage(room.Name, heater.Name, (int)heater.CurrentPowerWatts, 0);
            Console.WriteLine($"    Шаг {step}: температура = {currentTemp.ToString("F1", inv)}°C");
        }

        heater.Stop();
        Console.WriteLine($"  Целевая температура {targetTemp.ToString("F1", inv)}°C достигнута! Обогреватель переведён в состояние «Ожидание».");
        return true;
    }

    public bool ControlActuatorManually(Actuator actuator, double levelPercent)
    {
        if (!actuator.IsAvailableForWork())
        {
            throw new DeviceOfflineException(
                actuator.Name,
                $"актуатор не может выполнить команду в статусе '{actuator.Status.ToLabel()}' (Правило 1).");
        }
        double additional = actuator.CalculateAdditionalPowerFor(levelPercent);
        if (!CheckPowerLimit(additional))
        {
            throw new PowerLimitExceededException(CalculateCurrentPower() + additional, MaxPowerLimitWatts);
        }
        actuator.ExecuteLevelCommand(levelPercent);
        if (actuator.CurrentPowerWatts > 0.0)
        {
            Hub.RecordRoomUsage(actuator.RoomName, actuator.Name, (int)actuator.CurrentPowerWatts, 0);
        }
        return true;
    }
}
