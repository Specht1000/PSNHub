#pragma once

#include <QEvent>
#include <QObject>
#include <QPointer>

// Switches the window's "inputMode" property to "touch" on any touch or
// mouse press, so QML hides the controller focus aura. Controller input
// switches it back to "pad" in QML. The event is never consumed.
class InputModeFilter : public QObject {
public:
    explicit InputModeFilter(QObject *window) : m_window(window) {}

    static bool isPointerPress(QEvent::Type type) {
        return type == QEvent::TouchBegin || type == QEvent::MouseButtonPress;
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (m_window && isPointerPress(event->type()) && m_window->property("inputMode").toString() != "touch")
            m_window->setProperty("inputMode", "touch");
        return QObject::eventFilter(watched, event);
    }

private:
    QPointer<QObject> m_window;
};
