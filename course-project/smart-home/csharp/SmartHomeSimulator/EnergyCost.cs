#nullable enable
using System;

namespace SmartHomeSimulator;

/// <summary>
/// Значимый тип (readonly struct): стоимость потреблённой электроэнергии в копейках.
/// Демонстрирует перегрузку операторов (+, *, ==, !=, &lt;, &lt;=, &gt;, &gt;=) и IComparable.
/// </summary>
public readonly struct EnergyCost : IEquatable<EnergyCost>, IComparable<EnergyCost>
{
    public long TotalKopecks { get; }

    public EnergyCost(long rubles, int kopecks = 0)
    {
        if (rubles < 0 || kopecks < 0 || kopecks >= 100)
        {
            throw new InvalidParameterException(
                "стоимость электроэнергии",
                "рубли должны быть >= 0, а копейки в диапазоне [0; 99].");
        }
        TotalKopecks = rubles * 100 + kopecks;
    }

    public static EnergyCost FromKopecks(long totalKopecks)
    {
        if (totalKopecks < 0)
        {
            throw new InvalidParameterException("копейки", "сумма не может быть отрицательной.");
        }
        return new EnergyCost(totalKopecks / 100, (int)(totalKopecks % 100));
    }

    public static EnergyCost operator +(EnergyCost left, EnergyCost right) =>
        FromKopecks(left.TotalKopecks + right.TotalKopecks);

    public static EnergyCost operator *(EnergyCost cost, int multiplier)
    {
        if (multiplier < 0)
        {
            throw new InvalidParameterException("множитель стоимости", "не может быть отрицательным.");
        }
        return FromKopecks(cost.TotalKopecks * multiplier);
    }

    public static EnergyCost operator *(int multiplier, EnergyCost cost) => cost * multiplier;

    public bool Equals(EnergyCost other) => TotalKopecks == other.TotalKopecks;
    public override bool Equals(object? obj) => obj is EnergyCost other && Equals(other);
    public override int GetHashCode() => TotalKopecks.GetHashCode();
    public int CompareTo(EnergyCost other) => TotalKopecks.CompareTo(other.TotalKopecks);

    public static bool operator ==(EnergyCost left, EnergyCost right) => left.Equals(right);
    public static bool operator !=(EnergyCost left, EnergyCost right) => !left.Equals(right);
    public static bool operator <(EnergyCost left, EnergyCost right) => left.CompareTo(right) < 0;
    public static bool operator <=(EnergyCost left, EnergyCost right) => left.CompareTo(right) <= 0;
    public static bool operator >(EnergyCost left, EnergyCost right) => left.CompareTo(right) > 0;
    public static bool operator >=(EnergyCost left, EnergyCost right) => left.CompareTo(right) >= 0;

    public override string ToString()
    {
        long rub = TotalKopecks / 100;
        long kop = Math.Abs(TotalKopecks % 100);
        return $"{rub},{kop:D2} руб.";
    }
}
