#include "positionpickerbutton.h"

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <windows.h>

namespace {
QPoint nativeCursorPosition()
{
    // Fixed clicks and hook events use Windows physical coordinates, so the picker must too.
    POINT position{};
    return GetCursorPos(&position) ? QPoint(position.x, position.y) : QPoint();
}

QIcon targetIcon()
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(QStringLiteral("#245f85")), 2));
    painter.drawEllipse(QRectF(5, 5, 14, 14));
    painter.drawEllipse(QRectF(10, 10, 4, 4));
    painter.drawLine(QPointF(12, 1), QPointF(12, 7));
    painter.drawLine(QPointF(12, 17), QPointF(12, 23));
    painter.drawLine(QPointF(1, 12), QPointF(7, 12));
    painter.drawLine(QPointF(17, 12), QPointF(23, 12));
    return QIcon(pixmap);
}
}

PositionPickerButton::PositionPickerButton(QWidget *parent)
    : QPushButton(parent)
{
    setText(tr("拖动准星选取"));
    setIcon(targetIcon());
    setIconSize(QSize(22, 22));
    setToolTip(tr("按住并拖动到目标位置，松开鼠标完成选取"));
    setFocusPolicy(Qt::StrongFocus);
    m_pollTimer.setInterval(30);
    connect(&m_pollTimer, &QTimer::timeout, this, [this] {
        if (!m_picking) {
            m_pollTimer.stop();
            return;
        }

        emit positionChanged(nativeCursorPosition());
        if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0)
            finishPicking(false);
    });
}

PositionPickerButton::~PositionPickerButton()
{
    if (!m_picking)
        return;

    m_picking = false;
    m_pollTimer.stop();
    if (QWidget::mouseGrabber() == this)
        releaseMouse();
    QApplication::restoreOverrideCursor();
}

void PositionPickerButton::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QPushButton::mousePressEvent(event);
        return;
    }

    m_picking = true;
    setDown(true);
    grabMouse();
    QApplication::setOverrideCursor(Qt::CrossCursor);
    emit pickingStarted();
    emit positionChanged(nativeCursorPosition());
    m_pollTimer.start();
    event->accept();
}

void PositionPickerButton::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_picking) {
        QPushButton::mouseMoveEvent(event);
        return;
    }
    emit positionChanged(nativeCursorPosition());
    event->accept();
}

void PositionPickerButton::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_picking || event->button() != Qt::LeftButton) {
        QPushButton::mouseReleaseEvent(event);
        return;
    }
    finishPicking(false);
    event->accept();
}

void PositionPickerButton::keyPressEvent(QKeyEvent *event)
{
    if (m_picking && event->key() == Qt::Key_Escape) {
        finishPicking(true);
        event->accept();
        return;
    }
    QPushButton::keyPressEvent(event);
}

void PositionPickerButton::finishPicking(bool canceled)
{
    if (!m_picking)
        return;

    const QPoint position = nativeCursorPosition();
    m_picking = false;
    m_pollTimer.stop();
    setDown(false);
    if (QWidget::mouseGrabber() == this)
        releaseMouse();
    QApplication::restoreOverrideCursor();

    QTimer::singleShot(0, this, [this, canceled, position] {
        if (canceled)
            emit pickingCanceled();
        else
            emit positionSelected(position);
    });
}
