#nullable enable
using System;

namespace SmartHomeSimulator;

/// <summary>
/// Абстрактный базовый класс «Устройство» (двухуровневая иерархия).
/// Обеспечивает Правила 1, 4, 5 и паттерн Prototype (метод Clone).
/// </summary>
public abstract class BaseDevice
{
    private static int s_deviceCounter;

    public int Id { get; }
    public string Name { get; }
    public DeviceStatus Status { get; protected set; } = DeviceStatus.Active;
    public int BatteryLevel { get; private set; } = 100;
    public string RoomName { get; private set; } = string.Empty;

    public static int NextId() => ++s_deviceCounter;
    public static int TotalCreatedCount => s_deviceCounter;

    protected BaseDevice(string name, int batteryLevel = 100)
    {
        if (string.IsNullOrWhiteSpace(name))
        {
            throw new InvalidParameterException("название устройства", "имя устройства не может быть пустым.");
        }
        Id = NextId();
        Name = name;
        SetBatteryLevel(batteryLevel);
    }

    protected BaseDevice(BaseDevice other)
    {
        Id = NextId();
        Name = other.Name + " (копия)";
        Status = other.Status;
        BatteryLevel = other.BatteryLevel;
        RoomName = string.Empty; // Копия не привязана к комнате автоматически (Правило 4)
    }

    protected string FormatHeader()
    {
        string room = string.IsNullOrEmpty(RoomName) ? "<не размещено>" : RoomName;
        return $"[ID:{Id}] {Name} | Комната: {room} | Статус: {Status.ToLabel()} | Заряд: {BatteryLevel}%";
    }

    protected void EnsureAvailableForWork()
    {
        if (!IsAvailableForWork())
        {
            throw new DeviceOfflineException(
                Name,
                $"устройство не может выполнять команды в статусе '{Status.ToLabel()}' (Правило 1).");
        }
    }

    public virtual bool RespondToPoll()
    {
        if (BatteryLevel <= 0)
        {
            Status = DeviceStatus.Unavailable;
            return false;
        }
        return Status == DeviceStatus.Active;
    }

    public void MarkUnavailable() => Status = DeviceStatus.Unavailable;
    public void MarkFaulty() => Status = DeviceStatus.Faulty;
    public void PowerOffDevice() => Status = DeviceStatus.Off;

    public void RestoreOnline()
    {
        if (BatteryLevel <= 0)
        {
            BatteryLevel = 100;
        }
        Status = DeviceStatus.Active;
    }

    /// <summary>Проверка Правила 1: работа разрешена только в статусе Активен с зарядом > 0.</summary>
    public bool IsAvailableForWork() => Status == DeviceStatus.Active && BatteryLevel > 0;

    /// <summary>Правило 5: границы заряда аккумулятора [0%; 100%].</summary>
    public void SetBatteryLevel(int level)
    {
        if (level < 0 || level > 100)
        {
            throw new InvalidParameterException(
                "уровень заряда",
                "уровень заряда должен находиться в диапазоне [0%; 100%] (Правило 5).");
        }
        BatteryLevel = level;
        if (BatteryLevel == 0)
        {
            Status = DeviceStatus.Unavailable;
        }
    }

    public void DrainBattery(int delta)
    {
        if (delta <= 0) return;
        BatteryLevel = Math.Max(0, BatteryLevel - delta);
        if (BatteryLevel == 0)
        {
            Status = DeviceStatus.Unavailable;
        }
    }

    /// <summary>Служебные методы привязки к комнате (контроль Правила 4).</summary>
    internal void AssignRoom(string roomName)
    {
        if (!string.IsNullOrEmpty(RoomName) && RoomName != roomName)
        {
            throw new PlacementConflictException(Name, RoomName);
        }
        RoomName = roomName;
    }

    internal void DetachRoom() => RoomName = string.Empty;

    public abstract void ExecuteCycle();
    public abstract int PollIntervalSeconds { get; }
    public abstract BaseDevice Clone();
    public virtual string Describe() => FormatHeader();
    public override string ToString() => Describe();
}
