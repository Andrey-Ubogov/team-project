#ifndef NOTIFICATION_HPP
#define NOTIFICATION_HPP

#include "domain_types.hpp"
#include <iostream>
#include <string>
#include <string_view>

namespace smarthome {

/// Класс Уведомление (источник: Сценарии 2 и 3 Задания 2, диаграмма классов Задания 3).
class Notification {
private:
    std::string m_text;
    AlertLevel m_level;
    bool m_isRead{ false };

public:
    Notification(std::string_view text, AlertLevel level)
        : m_text(text)
        , m_level(level) {
    }

    [[nodiscard]] std::string_view GetText() const noexcept { return m_text; }
    [[nodiscard]] AlertLevel GetLevel() const noexcept { return m_level; }
    [[nodiscard]] bool IsRead() const noexcept { return m_isRead; }

    void MarkAsRead() noexcept { m_isRead = true; }

    [[nodiscard]] bool IsUrgent() const noexcept {
        return m_level == AlertLevel::Urgent;
    }

    friend std::ostream& operator<<(std::ostream& out, const Notification& n) {
        out << "[" << ToString(n.m_level) << "] "
            << (n.m_isRead ? "(прочитано) " : "(НОВОЕ) ")
            << n.m_text;
        return out;
    }
};

} // namespace smarthome

#endif // NOTIFICATION_HPP
