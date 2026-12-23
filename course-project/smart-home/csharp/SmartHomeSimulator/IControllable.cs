#nullable enable
namespace SmartHomeSimulator;

/// <summary>Интерфейс-контракт устройства, поддерживающего удалённое управление командами.</summary>
public interface IControllable
{
    void TurnOn();
    void TurnOff();
    bool IsActive { get; }
    void ExecuteCommand(string command);
}
