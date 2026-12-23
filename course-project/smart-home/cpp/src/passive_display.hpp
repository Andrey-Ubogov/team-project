#ifndef PASSIVE_DISPLAY_HPP
#define PASSIVE_DISPLAY_HPP

#include "base_device.hpp"
#include <sstream>
#include <string>
#include <string_view>

namespace smarthome {

/// Пассивное информационное табло (наследник BaseDevice, НЕ реализует IControllable).
/// Демонстрирует принцип разделения интерфейсов (ISP) и динамическую проверку типа (dynamic_cast).
class PassiveDisplay : public BaseDevice {
private:
    std::string m_displayText;

public:
    PassiveDisplay(std::string_view name, std::string_view initialText = "Система в норме")
        : BaseDevice(name, 100)
        , m_displayText(initialText) {
    }

    void SetDisplayText(std::string_view text) {
        m_displayText = std::string(text);
    }

    [[nodiscard]] std::string_view GetDisplayText() const noexcept {
        return m_displayText;
    }

    void ExecuteCycle() override {
        // Пассивное табло не выполняет активных команд, только поддерживает отображение.
    }

    [[nodiscard]] int GetPollInterval() const noexcept override { return 30; }

    [[nodiscard]] std::unique_ptr<BaseDevice> Clone() const override {
        return std::make_unique<PassiveDisplay>(*this);
    }

    [[nodiscard]] std::string Describe() const override {
        std::ostringstream oss;
        oss << FormatHeader()
            << " | Тип: ПассивноеТабло (без IControllable)"
            << " | Экран: \"" << m_displayText << "\"";
        return oss.str();
    }
};

} // namespace smarthome

#endif // PASSIVE_DISPLAY_HPP
