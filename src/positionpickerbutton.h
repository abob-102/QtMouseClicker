#pragma once

#include <QPushButton>
#include <QTimer>

class QKeyEvent;
class QMouseEvent;

class PositionPickerButton final : public QPushButton
{
    Q_OBJECT

public:
    explicit PositionPickerButton(QWidget *parent = nullptr);
    ~PositionPickerButton() override;

signals:
    void pickingStarted();
    void positionChanged(const QPoint &position);
    void positionSelected(const QPoint &position);
    void pickingCanceled();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void finishPicking(bool canceled);

    bool m_picking = false;
    QTimer m_pollTimer;
};
