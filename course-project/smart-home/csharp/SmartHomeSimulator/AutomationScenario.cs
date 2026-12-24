#nullable enable
using System.Collections.Generic;
using System.Globalization;
using System.Linq;

namespace SmartHomeSimulator;

/// <summary>
/// Класс «Сценарий» (правило автоматизации «ЕСЛИ-ТО»).
/// Обеспечивает Правило 3: целостность сценария (не запускается при недоступном датчике).
/// </summary>
public sealed class AutomationScenario
{
    private readonly List<Sensor> _sensors;
    private readonly List<Actuator> _actuators;

    public string Name { get; }
    public bool IsActive { get; private set; } = true;
    public double Threshold { get; }
    public bool TriggerBelow { get; }
    public double CommandLevel { get; }

    public AutomationScenario(string name,
                              double threshold,
                              bool triggerBelow,
                              double commandLevel,
                              IEnumerable<Sensor> sensors,
                              IEnumerable<Actuator> actuators)
    {
        if (string.IsNullOrWhiteSpace(name))
        {
            throw new InvalidParameterException("название сценария", "не может быть пустым.");
        }
        _sensors = sensors.ToList();
        _actuators = actuators.ToList();
        if (_sensors.Count == 0 || _actuators.Count == 0)
        {
            throw new InvalidParameterException(
                "состав сценария",
                "сценарий должен связывать как минимум 1 датчик и 1 актуатор (UC-3).");
        }
        if (commandLevel < 0.0 || commandLevel > 100.0)
        {
            throw new InvalidParameterException("уровень команды сценария", "должен быть в [0; 100]%.");
        }
        Name = name;
        Threshold = threshold;
        TriggerBelow = triggerBelow;
        CommandLevel = commandLevel;

        if (!IsReady())
        {
            IsActive = false;
        }
    }

    /// <summary>Правило 3: сценарий готов только если активен и ВСЕ датчики доступны.</summary>
    public bool IsReady() => IsActive && _sensors.All(s => s.IsAvailableForWork());

    public bool EvaluateCondition()
    {
        if (!IsReady()) return false;
        return _sensors.Any(s => TriggerBelow ? s.BelowThreshold(Threshold) : s.LastReading >= Threshold);
    }

    public bool Execute(double availablePowerWatts)
    {
        if (!IsReady()) return false;

        double requiredAdditional = _actuators
            .Where(a => a.IsAvailableForWork())
            .Sum(a => a.CalculateAdditionalPowerFor(CommandLevel));

        if (requiredAdditional > availablePowerWatts)
        {
            throw new PowerLimitExceededException(requiredAdditional, availablePowerWatts);
        }

        bool anyExecuted = false;
        foreach (var act in _actuators.Where(a => a.IsAvailableForWork()))
        {
            act.ExecuteLevelCommand(CommandLevel);
            anyExecuted = true;
        }
        return anyExecuted;
    }

    public void Suspend() => IsActive = false;

    public bool Resume()
    {
        if (!_sensors.All(s => s.IsAvailableForWork()))
        {
            return false;
        }
        IsActive = true;
        return true;
    }

    public bool UsesSensor(int deviceId) => _sensors.Any(s => s.Id == deviceId);

    public string Describe()
    {
        string status = IsActive ? (IsReady() ? "Активен" : "Ожидание датчика") : "Приостановлен";
        string cond = TriggerBelow ? "< " : ">= ";
        var inv = CultureInfo.InvariantCulture;
        return $"Сценарий '{Name}' | Статус: {status} | Условие: {cond}{Threshold.ToString("F1", inv)} -> уровень {(int)CommandLevel}% (датчиков: {_sensors.Count}, актуаторов: {_actuators.Count})";
    }
}
