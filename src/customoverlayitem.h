#pragma once

#include <QColor>
#include <QFont>
#include <QSize>
#include <QWidget>

class QLabel;
class QContextMenuEvent;
class QLeaveEvent;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;

class CustomOverlayItem final : public QWidget
{
    Q_OBJECT

public:
    enum class Kind
    {
        Text,
        Image
    };

    CustomOverlayItem(Kind kind, const QString &value, QWidget *parent = nullptr);

    [[nodiscard]] Kind kind() const;
    [[nodiscard]] QString value() const;
    [[nodiscard]] QFont textFont() const;
    [[nodiscard]] QColor textColor() const;
    [[nodiscard]] bool isVerticalText() const;
    [[nodiscard]] QSize displaySize() const;
    [[nodiscard]] bool keepsImageAspectRatio() const;
    [[nodiscard]] bool isBottomLayer() const;
    void setAppearance(const QFont &font, const QColor &color, bool verticalText,
                       const QSize &displaySize, bool keepImageAspectRatio);
    void setBottomLayer(bool bottomLayer);
    void setEditing(bool editing);

signals:
    void itemChanged();
    void deleteRequested(CustomOverlayItem *item);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void updateContent();
    void editText();
    void chooseFont();
    void chooseTextColor();
    void setTextPointSize(int pointSize);
    void setVerticalText(bool vertical);
    void editDisplaySize();
    void resetDisplaySize();
    void requestDelete();
    void applyStackingOrder();
    [[nodiscard]] bool isOverResizeHandle(const QPoint &position) const;
    [[nodiscard]] QSize constrainedResizeSize(const QSize &requested) const;

    Kind m_kind;
    QString m_value;
    QFont m_textFont;
    QColor m_textColor = QColor(QStringLiteral("#17212b"));
    QSize m_displaySize;
    QLabel *m_content = nullptr;
    bool m_verticalText = false;
    bool m_keepImageAspectRatio = true;
    bool m_bottomLayer = false;
    bool m_editing = false;
    bool m_dragging = false;
    bool m_resizing = false;
    QPoint m_dragOffset;
    QPoint m_resizeStartGlobal;
    QSize m_resizeStartSize;
};
