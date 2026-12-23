#nullable enable
using System;

namespace SmartHomeSimulator;

/// <summary>Исключение предметной области: устройство выключено, неисправно или недоступно (Правило 1).</summary>
public sealed class DeviceOfflineException : InvalidOperationException
{
    public string DeviceName { get; }

    public DeviceOfflineException(string deviceName, string message)
        : base($"Ошибка устройства '{deviceName}': {message}")
    {
        DeviceName = deviceName;
    }
}

/// <summary>Исключение предметной области: нарушение диапазона параметра (Правила 2, 5).</summary>
public sealed class InvalidParameterException : ArgumentOutOfRangeException
{
    public string ParameterLabel { get; }

    public InvalidParameterException(string paramName, string reason)
        : base(paramName, $"Ошибка валидации параметра '{paramName}': {reason}")
    {
        ParameterLabel = paramName;
    }
}

/// <summary>Исключение предметной области: превышение лимита мощности электросети дома (Правило 7).</summary>
public sealed class PowerLimitExceededException : InvalidOperationException
{
    public double RequestedWatts { get; }
    public double LimitWatts { get; }

    public PowerLimitExceededException(double requestedWatts, double limitWatts)
        : base($"Превышен лимит электросети дома! Запрошено {(int)requestedWatts} Вт при лимите {(int)limitWatts} Вт.")
    {
        RequestedWatts = requestedWatts;
        LimitWatts = limitWatts;
    }
}

/// <summary>Исключение предметной области: нарушение уникальности размещения устройства (Правило 4).</summary>
public sealed class PlacementConflictException : InvalidOperationException
{
    public string DeviceName { get; }
    public string CurrentRoom { get; }

    public PlacementConflictException(string deviceName, string currentRoom)
        : base($"Нарушение Правила 4: устройство '{deviceName}' уже размещено в комнате '{currentRoom}'.")
    {
        DeviceName = deviceName;
        CurrentRoom = currentRoom;
    }
}
