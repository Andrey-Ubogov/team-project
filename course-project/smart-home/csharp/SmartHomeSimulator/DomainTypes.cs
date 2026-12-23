#nullable enable
namespace SmartHomeSimulator;

/// <summary>Роль пользователя в доме (соответствует актёрам Use Case).</summary>
public enum UserRole
{
    Resident, // Жилец
    Owner     // Владелец
}

/// <summary>Физическое и сетевое состояние устройства (Правила 1 и 3).</summary>
public enum DeviceStatus
{
    Active,      // Активен
    Off,         // Выключен
    Faulty,      // Неисправен
    Unavailable  // Недоступен (офлайн / отказ связи)
}

/// <summary>Режим работы центрального хаба (Сценарий 3).</summary>
public enum HubMode
{
    Normal,    // Штатный
    Emergency  // Аварийный
}

/// <summary>Уровень важности уведомления.</summary>
public enum AlertLevel
{
    Info,
    Warning,
    Urgent
}

/// <summary>Тарифная зона энергопотребления.</summary>
public enum TariffZone
{
    Eco = 0,
    Standard = 1,
    Comfort = 2
}

public static class DomainLabels
{
    public static string ToLabel(this UserRole role) => role switch
    {
        UserRole.Resident => "Жилец",
        UserRole.Owner => "Владелец",
        _ => "Неизвестно"
    };

    public static string ToLabel(this DeviceStatus status) => status switch
    {
        DeviceStatus.Active => "Активен",
        DeviceStatus.Off => "Выключен",
        DeviceStatus.Faulty => "Неисправен",
        DeviceStatus.Unavailable => "Недоступен",
        _ => "Неизвестно"
    };

    public static string ToLabel(this HubMode mode) => mode switch
    {
        HubMode.Normal => "Штатный",
        HubMode.Emergency => "Аварийный",
        _ => "Неизвестно"
    };

    public static string ToLabel(this AlertLevel level) => level switch
    {
        AlertLevel.Info => "ИНФО",
        AlertLevel.Warning => "ПРЕДУПРЕЖДЕНИЕ",
        AlertLevel.Urgent => "СРОЧНО",
        _ => "ИНФО"
    };
}
