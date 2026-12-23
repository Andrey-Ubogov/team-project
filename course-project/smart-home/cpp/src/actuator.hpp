#ifndef ACTUATOR_HPP
#define ACTUATOR_HPP

#include "base_device.hpp"
#include "icontrollable.hpp"
#include <string>
#include <string_view>

namespace smarthome {

/// Абстрактный подкласс «Актуатор» (исполнительное устройство, реализует IControllable).
/// Контролирует потребляемую мощность (Вт) и проверяет Правило 1 перед выполнением команд.
class Actuator : public BaseDevice, public IControllable {
protected:
    double m_maxPowerWatts;
    double m_currentPowerWatts{ 0.0 };
    bool m_isRunning{ false };

public:
    Actuator(std::string_view name, double maxPowerWatts, int batteryLevel = 100);
    ~Actuator() noexcept override = default;

    /// Шаблонный метод (Template Method): цикл обновления актуатора.
    void ExecuteCycle() final {
        if (!IsAvailableForWork()) {
            Stop();
        }
    }

    /// Выполнить команду с уровнем воздействия [0..100]%.
    virtual bool ExecuteLevelCommand(double levelPercent) = 0;

    /// Остановка актуатора и сброс потребляемой мощности в 0 Вт.
    virtual void Stop() noexcept;

    [[nodiscard]] double GetMaxPowerWatts() const noexcept { return m_maxPowerWatts; }
    [[nodiscard]] double GetCurrentPowerWatts() const noexcept { return m_currentPowerWatts; }

    /// Расчёт дополнительной мощности (Вт), необходимой для перехода на заданный уровень.
    [[nodiscard]] double CalculateAdditionalPowerFor(double levelPercent) const noexcept;

    // Реализация IControllable
    void TurnOn() override;
    void TurnOff() override { Stop(); }
    [[nodiscard]] bool IsActive() const noexcept override { return m_isRunning && IsAvailableForWork(); }
    void ExecuteCommand(std::string_view command) override;
};

/// Конкретный актуатор «Обогреватель» (Сценарии 1 и 3).
class Heater : public Actuator {
private:
    bool m_emergencyMode{ false };
    double m_heatingLevelPercent{ 0.0 };

public:
    Heater(std::string_view name, double maxPowerWatts = 2000.0);

    bool ExecuteLevelCommand(double levelPercent) override;
    void Stop() noexcept override;

    /// Сценарий 3: переключение обогревателя на максимальную мощность (аварийный нагрев).
    bool ActivateMaximum();
    void ExitEmergencyMode() noexcept { m_emergencyMode = false; }

    [[nodiscard]] bool IsEmergencyMode() const noexcept { return m_emergencyMode; }
    [[nodiscard]] double GetHeatingLevelPercent() const noexcept { return m_heatingLevelPercent; }

    /// Температурный прирост (°C) за один шаг симуляции.
    [[nodiscard]] double GetHeatingDeltaPerStep() const noexcept {
        if (!m_isRunning) return 0.0;
        return (m_heatingLevelPercent / 100.0) * (m_emergencyMode ? 3.5 : 2.0);
    }

    [[nodiscard]] int GetPollInterval() const noexcept override { return 3; }
    [[nodiscard]] std::unique_ptr<BaseDevice> Clone() const override;
    [[nodiscard]] std::string Describe() const override;
};

/// Конкретный актуатор «Умная лампа».
class SmartLamp : public Actuator {
private:
    int m_brightnessPercent{ 0 };

public:
    SmartLamp(std::string_view name, double maxPowerWatts = 60.0);

    bool ExecuteLevelCommand(double levelPercent) override;
    bool SetBrightness(int percent);
    void Stop() noexcept override;

    [[nodiscard]] int GetBrightness() const noexcept { return m_brightnessPercent; }
    [[nodiscard]] int GetPollInterval() const noexcept override { return 10; }
    [[nodiscard]] std::unique_ptr<BaseDevice> Clone() const override;
    [[nodiscard]] std::string Describe() const override;
};

} // namespace smarthome

#endif // ACTUATOR_HPP
