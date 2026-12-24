#nullable enable
using System;
using System.Collections.Generic;
using System.Linq;

namespace SmartHomeSimulator;

/// <summary>
/// Обобщённый класс группы управляемых устройств с ограничением типа (аналог концепта C++20).
/// Гарантирует на этапе компиляции, что в группу помещаются только типы с IControllable.
/// </summary>
public sealed class DeviceGroup<T> where T : BaseDevice, IControllable
{
    private readonly List<T> _devices = new();

    public string GroupName { get; }
    public int Count => _devices.Count;

    public DeviceGroup(string groupName)
    {
        GroupName = groupName;
    }

    public void Add(T device)
    {
        if (device is not null)
        {
            _devices.Add(device);
        }
    }

    public T this[int index] => _devices[index];

    public int CountActive() => _devices.Count(d => d.IsActive);

    public void BroadcastCommand(string command)
    {
        Console.WriteLine($"  [DeviceGroup '{GroupName}'] Групповая команда '{command}' ({_devices.Count} устр.):");
        foreach (var device in _devices)
        {
            try
            {
                device.ExecuteCommand(command);
            }
            catch (Exception ex)
            {
                Console.WriteLine($"    ! Пропуск устройства: {ex.Message}");
            }
        }
    }

    public List<T> ReleaseAll()
    {
        var copy = _devices.ToList();
        _devices.Clear();
        return copy;
    }

    /// <summary>Обобщённый метод с параметром U: перенос устройств из специализированной группы U в группу T.</summary>
    public void MergeFrom<U>(DeviceGroup<U> other) where U : T
    {
        foreach (var device in other.ReleaseAll())
        {
            _devices.Add(device);
        }
    }

    /// <summary>Обобщённая функция ограничения значения (аналог ClampValue с std::totally_ordered).</summary>
    public static TVal ClampValue<TVal>(TVal value, TVal minVal, TVal maxVal) where TVal : IComparable<TVal>
    {
        if (value.CompareTo(minVal) < 0) return minVal;
        if (value.CompareTo(maxVal) > 0) return maxVal;
        return value;
    }
}
