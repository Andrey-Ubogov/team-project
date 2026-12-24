#nullable enable
using System;

namespace SmartHomeSimulator;

/// <summary>Абстрактный подкласс «Актуатор» (исполнительное устройство, реализует IControllable).</summary>
public abstract class Actuator : BaseDevice, IControllable
{
    protected bool IsRunning;

    public double MaxPowerWatts { get; }
    public double CurrentPowerWatts { get; protected set; }
    public bool IsActive => IsRunning && IsAvailableForWork();

    protected Actuator(string name, double maxPowerWatts, int batteryLevel = 100)
        : base(name, batteryLevel)
    {
        if (maxPowerWatts <= 0.0 || maxPowerWatts > 15000.0)
        {
            throw new InvalidParameterException("максимальная мощность актуатора", "должна быть в пределах (0; 15000] Вт.");
        }
        MaxPowerWatts = maxPowerWatts;
    }

    protected Actuator(Actuator other)
        : base(other)
    {
        MaxPowerWatts = other.MaxPowerWatts;
        CurrentPowerWatts = 0.0;
        IsRunning = false;
    }

    public sealed override void ExecuteCycle()
    {
        if (!IsAvailableForWork())
        {
            Stop();
        }
    }

    public abstract bool ExecuteLevelCommand(double levelPercent);

    public virtual void Stop()
    {
        IsRunning = false;
        CurrentPowerWatts = 0.0;
    }

    public double CalculateAdditionalPowerFor(double levelPercent)
    {
        double clamped = Math.Clamp(levelPercent, 0.0, 100.0);
        double targetPower = MaxPowerWatts * (clamped / 100.0);
        return Math.Max(0.0, targetPower - CurrentPowerWatts);
    }

    public void TurnOn() => ExecuteLevelCommand(100.0);
    public void TurnOff() => Stop();

    public void ExecuteCommand(string command)
    {
        switch (command)
        {
            case "ON":
            case "MAX":
                ExecuteLevelCommand(100.0);
                break;
            case "HALF":
            case "ECO":
                ExecuteLevelCommand(50.0);
                break;
            case "OFF":
            case "STOP":
                Stop();
                break;
            default:
                throw new InvalidParameterException("команда актуатора", $"неизвестная команда: {command}");
        }
    }
}

/// <summary>Конкретный актуатор «Обогреватель» (Сценарии 1 и 3).</summary>
public sealed class Heater : Actuator
{
    public bool IsEmergencyMode { get; private set; }
    public double HeatingLevelPercent { get; private set; }

    public Heater(string name, double maxPowerWatts = 2000.0)
        : base(name, maxPowerWatts, 100)
    {
    }

    private Heater(Heater other)
        : base(other)
    {
    }

    public override int PollIntervalSeconds => 3;

    public override bool ExecuteLevelCommand(double levelPercent)
    {
        EnsureAvailableForWork(); // Правило 1
        if (levelPercent < 0.0 || levelPercent > 100.0)
        {
            throw new InvalidParameterException("мощность обогревателя", "уровень должен быть в диапазоне [0; 100]%.");
        }
        if (levelPercent == 0.0)
        {
            Stop();
            return true;
        }
        HeatingLevelPercent = levelPercent;
        IsRunning = true;
        CurrentPowerWatts = MaxPowerWatts * (levelPercent / 100.0);
        return true;
    }

    /// <summary>Сценарий 3: переключение обогревателя на максимальную мощность.</summary>
    public bool ActivateMaximum()
    {
        EnsureAvailableForWork();
        IsEmergencyMode = true;
        return ExecuteLevelCommand(100.0);
    }

    public override void Stop()
    {
        base.Stop();
        HeatingLevelPercent = 0.0;
        IsEmergencyMode = false;
    }

    public double GetHeatingDeltaPerStep()
    {
        if (!IsRunning) return 0.0;
        return (HeatingLevelPercent / 100.0) * (IsEmergencyMode ? 3.5 : 2.0);
    }

    public override BaseDevice Clone() => new Heater(this);

    public override string Describe()
    {
        string mode = IsEmergencyMode ? "АВАРИЙНЫЙ МАКС." : (IsRunning ? "Нагрев" : "Ожидание");
        return $"{FormatHeader()} | Тип: Обогреватель | Мощность: {(int)CurrentPowerWatts}/{(int)MaxPowerWatts} Вт | Режим: {mode}";
    }
}

/// <summary>Конкретный актуатор «Умная лампа».</summary>
public sealed class SmartLamp : Actuator
{
    public int BrightnessPercent { get; private set; }

    public SmartLamp(string name, double maxPowerWatts = 60.0)
        : base(name, maxPowerWatts, 100)
    {
    }

    private SmartLamp(SmartLamp other)
        : base(other)
    {
    }

    public override int PollIntervalSeconds => 10;

    public override bool ExecuteLevelCommand(double levelPercent)
    {
        EnsureAvailableForWork();
        if (levelPercent < 0.0 || levelPercent > 100.0)
        {
            throw new InvalidParameterException("яркость лампы", "должна быть в диапазоне [0; 100]%.");
        }
        return SetBrightness((int)levelPercent);
    }

    public bool SetBrightness(int percent)
    {
        EnsureAvailableForWork();
        if (percent < 0 || percent > 100)
        {
            throw new InvalidParameterException("яркость лампы", "должна быть в диапазоне [0; 100]%.");
        }
        if (percent == 0)
        {
            Stop();
            return true;
        }
        BrightnessPercent = percent;
        IsRunning = true;
        CurrentPowerWatts = MaxPowerWatts * (percent / 100.0);
        return true;
    }

    public override void Stop()
    {
        base.Stop();
        BrightnessPercent = 0;
    }

    public override BaseDevice Clone() => new SmartLamp(this);

    public override string Describe() =>
        $"{FormatHeader()} | Тип: УмнаяЛампа | Яркость: {BrightnessPercent}% | Мощность: {(int)CurrentPowerWatts}/{(int)MaxPowerWatts} Вт";
}
