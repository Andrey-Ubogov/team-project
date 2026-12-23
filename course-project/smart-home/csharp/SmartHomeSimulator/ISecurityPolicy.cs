#nullable enable
using System;

namespace SmartHomeSimulator;

/// <summary>Интерфейс стратегии реагирования на тревогу (паттерн Strategy).</summary>
public interface ISecurityPolicy
{
    string PolicyName { get; }
    string OnAlarm(string deviceName, int severity);
}

public sealed class StandardSecurityPolicy : ISecurityPolicy
{
    public string PolicyName => "Стандартный режим (Дневной)";

    public string OnAlarm(string deviceName, int severity)
    {
        string msg = $"[StandardSecurity] Предупреждение от '{deviceName}' (уровень {severity}): включён свет и подан мягкий сигнал.";
        Console.WriteLine($"  {msg}");
        return msg;
    }
}

public sealed class StrictSecurityPolicy : ISecurityPolicy
{
    public string PolicyName => "Усиленный режим (Охрана периметра)";

    public string OnAlarm(string deviceName, int severity)
    {
        string msg = $"[StrictSecurity] ТРЕВОГА от '{deviceName}' (уровень {severity}): двери заблокированы, сирена 105 дБ!";
        Console.WriteLine($"  {msg}");
        return msg;
    }
}

public sealed class SilentSecurityPolicy : ISecurityPolicy
{
    public string PolicyName => "Ночной тихий режим (Push-уведомления)";

    public string OnAlarm(string deviceName, int severity)
    {
        string msg = $"[SilentSecurity] Беззвучное оповещение от '{deviceName}' (уровень {severity}): отправлено push-уведомление владельцу.";
        Console.WriteLine($"  {msg}");
        return msg;
    }
}
