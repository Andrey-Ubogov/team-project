#nullable enable
using System.Globalization;

namespace SmartHomeSimulator;

/// <summary>Абстрактный подкласс «Датчик» (паттерн Template Method в ExecuteCycle).</summary>
public abstract class Sensor : BaseDevice
{
    public double LastReading { get; protected set; }

    protected Sensor(string name, int batteryLevel = 100)
        : base(name, batteryLevel)
    {
    }

    protected Sensor(Sensor other)
        : base(other)
    {
        LastReading = other.LastReading;
    }

    public sealed override void ExecuteCycle()
    {
        if (!IsAvailableForWork()) return;
        LastReading = ReadMeasurement();
        DrainBattery(1);
    }

    public abstract double ReadMeasurement();
    public bool ExceedsThreshold(double threshold) => LastReading > threshold;
    public bool BelowThreshold(double threshold) => LastReading < threshold;
}

/// <summary>Конкретный класс «Датчик температуры» (Сценарии 1 и 3).</summary>
public sealed class TemperatureSensor : Sensor
{
    private const double HeatLeakDelta = 5.0;

    public double PreviousTemperature { get; private set; }
    public double EnvironmentTemperature { get; private set; }
    public string SerialNumber { get; }

    public TemperatureSensor(string name,
                             double initialTemp = 22.0,
                             string serialNumber = "SN-TEMP-001",
                             int batteryLevel = 100)
        : base(name, batteryLevel)
    {
        if (initialTemp < -50.0 || initialTemp > 80.0)
        {
            throw new InvalidParameterException("температура датчика", "выходит за физические пределы [-50; +80]°C.");
        }
        PreviousTemperature = initialTemp;
        EnvironmentTemperature = initialTemp;
        LastReading = initialTemp;
        SerialNumber = serialNumber;
    }

    private TemperatureSensor(TemperatureSensor other)
        : base(other)
    {
        PreviousTemperature = other.PreviousTemperature;
        EnvironmentTemperature = other.EnvironmentTemperature;
        SerialNumber = other.SerialNumber + "-CLONE";
    }

    public override int PollIntervalSeconds => 5;

    public override double ReadMeasurement()
    {
        EnsureAvailableForWork();
        PreviousTemperature = LastReading;
        LastReading = EnvironmentTemperature;
        return LastReading;
    }

    /// <summary>Сценарий 3: фиксация резкого падения температуры (>= 5°C за шаг).</summary>
    public bool DetectHeatLeak() => (PreviousTemperature - LastReading) >= HeatLeakDelta;

    public void SetEnvironmentTemperature(double tempC)
    {
        if (tempC < -50.0 || tempC > 80.0)
        {
            throw new InvalidParameterException("температура среды", "допустим диапазон [-50; +80]°C.");
        }
        EnvironmentTemperature = tempC;
    }

    public override BaseDevice Clone() => new TemperatureSensor(this);

    public override string Describe()
    {
        var inv = CultureInfo.InvariantCulture;
        return $"{FormatHeader()} | Тип: ДатчикТемпературы ({SerialNumber}) | Показание: {LastReading.ToString("F1", inv)}°C (пред.: {PreviousTemperature.ToString("F1", inv)}°C)";
    }
}

/// <summary>Конкретный класс «Датчик движения» (Сценарий 2, реализует IControllable).</summary>
public sealed class MotionSensor : Sensor, IControllable
{
    private bool _armed = true;

    public int Sensitivity { get; private set; }
    public bool PresenceDetected { get; private set; }

    public MotionSensor(string name, int sensitivity = 5, int batteryLevel = 100)
        : base(name, batteryLevel)
    {
        SetSensitivity(sensitivity);
    }

    private MotionSensor(MotionSensor other)
        : base(other)
    {
        Sensitivity = other.Sensitivity;
        PresenceDetected = other.PresenceDetected;
        _armed = other._armed;
    }

    public override int PollIntervalSeconds => 2;
    public bool IsActive => _armed && IsAvailableForWork();

    public void SetSensitivity(int sensitivity)
    {
        if (sensitivity < 1 || sensitivity > 10)
        {
            throw new InvalidParameterException("чувствительность датчика движения", "допустим диапазон [1; 10].");
        }
        Sensitivity = sensitivity;
    }

    public void SimulateMotion(bool detected) => PresenceDetected = detected;

    public override double ReadMeasurement()
    {
        EnsureAvailableForWork();
        if (!_armed)
        {
            LastReading = 0.0;
            return 0.0;
        }
        LastReading = PresenceDetected ? 1.0 : 0.0;
        return LastReading;
    }

    public void TurnOn()
    {
        EnsureAvailableForWork();
        _armed = true;
    }

    public void TurnOff()
    {
        _armed = false;
        PresenceDetected = false;
    }

    public void ExecuteCommand(string command)
    {
        EnsureAvailableForWork();
        switch (command)
        {
            case "ARM":
            case "ON":
                TurnOn();
                break;
            case "DISARM":
            case "OFF":
                TurnOff();
                break;
            case "TEST_MOTION":
                PresenceDetected = true;
                LastReading = 1.0;
                break;
            case "CLEAR_MOTION":
                PresenceDetected = false;
                LastReading = 0.0;
                break;
            default:
                throw new InvalidParameterException("команда датчика движения", $"неизвестная команда: {command}");
        }
    }

    public override BaseDevice Clone() => new MotionSensor(this);

    public override string Describe() =>
        $"{FormatHeader()} | Тип: ДатчикДвижения | Чувствит.: {Sensitivity}/10 | Охрана: {(_armed ? "ВКЛ" : "ВЫКЛ")} | Движение: {(PresenceDetected ? "ДА" : "нет")}";
}
