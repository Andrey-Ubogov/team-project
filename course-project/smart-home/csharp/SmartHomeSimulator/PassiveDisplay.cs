#nullable enable
namespace SmartHomeSimulator;

/// <summary>
/// Пассивное информационное табло (наследник BaseDevice, НЕ реализует IControllable).
/// Демонстрирует принцип разделения интерфейсов (ISP) и проверку 'is IControllable'.
/// </summary>
public sealed class PassiveDisplay : BaseDevice
{
    public string DisplayText { get; set; }

    public PassiveDisplay(string name, string initialText = "Система в норме")
        : base(name, 100)
    {
        DisplayText = initialText;
    }

    private PassiveDisplay(PassiveDisplay other)
        : base(other)
    {
        DisplayText = other.DisplayText;
    }

    public override int PollIntervalSeconds => 30;
    public override void ExecuteCycle() { }
    public override BaseDevice Clone() => new PassiveDisplay(this);

    public override string Describe() =>
        $"{FormatHeader()} | Тип: ПассивноеТабло (без IControllable) | Экран: \"{DisplayText}\"";
}
