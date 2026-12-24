#nullable enable
namespace SmartHomeSimulator;

/// <summary>Класс Уведомление (источник: Сценарии 2 и 3 Задания 2, диаграмма классов Задания 3).</summary>
public sealed class Notification
{
    public string Text { get; }
    public AlertLevel Level { get; }
    public bool IsRead { get; private set; }

    public Notification(string text, AlertLevel level)
    {
        Text = text;
        Level = level;
    }

    public void MarkAsRead() => IsRead = true;
    public bool IsUrgent() => Level == AlertLevel.Urgent;

    public override string ToString()
    {
        string state = IsRead ? "(прочитано) " : "(НОВОЕ) ";
        return $"[{Level.ToLabel()}] {state}{Text}";
    }
}
