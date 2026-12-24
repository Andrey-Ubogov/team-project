#nullable enable
using System;
using System.Collections.Generic;
using System.Linq;

namespace SmartHomeSimulator;

/// <summary>Запись события телеметрии и энергопотребления.</summary>
public sealed record DeviceEvent(
    string RoomName,
    string DeviceName,
    int PowerWatts,
    int AlertLevel,
    bool Acknowledged);

/// <summary>Алгебраический тип действий автоматизации (аналог std::variant в C++20).</summary>
public abstract record AutomationAction;
public sealed record PushAlert(string Recipient, string Message) : AutomationAction;
public sealed record SirenAlarm(int VolumeDb, int DurationSec) : AutomationAction;
public sealed record PowerCutoff(string ZoneName, EnergyCost SavedPerDay) : AutomationAction;

/// <summary>Утилиты аналитики: массив тарифов, ReadOnlySpan и обобщённый вывод.</summary>
public static class SmartAnalytics
{
    public static readonly EnergyCost[] ZoneTariffs =
    {
        new EnergyCost(3, 50), // Eco
        new EnergyCost(6, 0),  // Standard
        new EnergyCost(9, 20)  // Comfort
    };

    public static EnergyCost DailyTariff(TariffZone zone) => ZoneTariffs[(int)zone];

    /// <summary>Подсчёт суммарной стоимости через ReadOnlySpan без копирования (ЛР 7).</summary>
    public static EnergyCost TotalEnergyCost(ReadOnlySpan<EnergyCost> costs)
    {
        EnergyCost total = default;
        foreach (var item in costs)
        {
            total += item;
        }
        return total;
    }
}

/// <summary>Монитор нагрузки, использующий захват поля класса в лямбде LINQ.</summary>
public sealed class AutomationMonitor
{
    public int WattThreshold { get; }

    public AutomationMonitor(int wattThreshold)
    {
        WattThreshold = wattThreshold;
    }

    public int CountHighLoadEvents(IEnumerable<DeviceEvent> events) =>
        events.Count(ev => ev.PowerWatts >= WattThreshold);
}

/// <summary>Калькулятор тарифов с динамической стратегией расчёта через Func&lt;int, EnergyCost&gt;.</summary>
public sealed class TariffCalculator
{
    public string RuleName { get; private set; } = "Стандартный (6,00 руб./кВт*ч)";
    public Func<int, EnergyCost> Rule { get; private set; } =
        wattHours => EnergyCost.FromKopecks((long)wattHours * 6 / 10);

    public void SetRule(string ruleName, Func<int, EnergyCost> newRule)
    {
        RuleName = ruleName;
        Rule = newRule;
    }

    public EnergyCost CalculateForWattHours(int wattHours) =>
        wattHours <= 0 ? default : Rule(wattHours);
}
