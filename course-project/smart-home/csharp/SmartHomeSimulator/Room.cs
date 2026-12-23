#nullable enable
using System;
using System.Collections.Generic;
using System.Linq;

namespace SmartHomeSimulator;

/// <summary>
/// Класс «Комната» (агрегирует размещённые внутри устройства).
/// Обеспечивает Правило 2 (целевая температура [+5°C; +35°C]) и Правило 4 (уникальность размещения).
/// </summary>
public sealed class Room
{
    public const double MinTargetTemp = 5.0;
    public const double MaxTargetTemp = 35.0;

    private readonly List<BaseDevice> _devices = new();

    public string Name { get; }
    public double TargetTemperature { get; private set; } = 22.0;
    public IReadOnlyList<BaseDevice> Devices => _devices;

    public Room(string name, double targetTemp = 22.0)
    {
        if (string.IsNullOrWhiteSpace(name))
        {
            throw new InvalidParameterException("название комнаты", "не может быть пустым.");
        }
        Name = name;
        SetTargetTemperature(targetTemp);
    }

    /// <summary>Правило 2: проверка диапазона [+5°C; +35°C].</summary>
    public void SetTargetTemperature(double tempC)
    {
        if (tempC < MinTargetTemp || tempC > MaxTargetTemp)
        {
            throw new InvalidParameterException(
                "целевая температура",
                "допустимый диапазон [+5°C; +35°C] (Правило 2).");
        }
        TargetTemperature = tempC;
    }

    /// <summary>Правило 4: одно устройство не может находиться в двух комнатах одновременно.</summary>
    public bool PlaceDevice(BaseDevice device)
    {
        if (device is null) return false;
        if (_devices.Any(d => d.Id == device.Id)) return false;

        device.AssignRoom(Name);
        _devices.Add(device);
        return true;
    }

    public BaseDevice? RemoveDevice(int deviceId)
    {
        var dev = _devices.FirstOrDefault(d => d.Id == deviceId);
        if (dev is null) return null;
        dev.DetachRoom();
        _devices.Remove(dev);
        return dev;
    }

    public double GetCurrentPower() =>
        _devices.OfType<Actuator>().Sum(a => a.CurrentPowerWatts);

    public TemperatureSensor? FindTemperatureSensor() => _devices.OfType<TemperatureSensor>().FirstOrDefault();
    public Heater? FindHeater() => _devices.OfType<Heater>().FirstOrDefault();
    public SmartLamp? FindSmartLamp() => _devices.OfType<SmartLamp>().FirstOrDefault();
    public MotionSensor? FindMotionSensor() => _devices.OfType<MotionSensor>().FirstOrDefault();
}
