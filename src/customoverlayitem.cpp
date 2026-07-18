#include "customoverlayitem.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QContextMenuEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFontDialog>
#include <QFormLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPixmap>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>

namespace {
constexpr int DefaultImageWidth = 180;
constexpr int DefaultImageHeight = 120;
constexpr int ResizeHandleSize = 18;

QString verticalText(const QString &text)
{
    QString result;
    result.reserve(text.size() * 2);
    for (qsizetype index = 0; index < text.size(); ++index) {
        const QChar character = text.at(index);
        if (character == QLatin1Char('\n')) {
            result.append(QStringLiteral("\n\n"));
            continue;
        }
        if (!result.isEmpty() && !result.endsWith(QLatin1Char('\n')))
            result.append(QLatin1Char('\n'));
        result.append(character);
    }
    return result;
}
}

CustomOverlayItem::CustomOverlayItem(Kind kind, const QString &value, QWidget *parent)
    : QWidget(parent)
    , m_kind(kind)
    , m_value(value)
{
    m_textFont.setFamily(QStringLiteral("Microsoft YaHei UI"));
    m_textFont.setPointSize(11);
    m_textFont.setWeight(QFont::Medium);
    if (m_kind == Kind::Image)
        m_displaySize = QSize(DefaultImageWidth, DefaultImageHeight);

    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_StyledBackground);
    setMouseTracking(true);
    setCursor(Qt::OpenHandCursor);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(7, 5, 7, 5);
    m_content = new QLabel(this);
    m_content->setAlignment(Qt::AlignCenter);
    m_content->setAttribute(Qt::WA_TransparentForMouseEvents);
    layout->addWidget(m_content);
    updateContent();
    setEditing(false);
}

CustomOverlayItem::Kind CustomOverlayItem::kind() const
{
    return m_kind;
}

QString CustomOverlayItem::value() const
{
    return m_value;
}

QFont CustomOverlayItem::textFont() const
{
    return m_textFont;
}

QColor CustomOverlayItem::textColor() const
{
    return m_textColor;
}

bool CustomOverlayItem::isVerticalText() const
{
    return m_verticalText;
}

QSize CustomOverlayItem::displaySize() const
{
    return m_displaySize;
}

bool CustomOverlayItem::keepsImageAspectRatio() const
{
    return m_keepImageAspectRatio;
}

bool CustomOverlayItem::isBottomLayer() const
{
    return m_bottomLayer;
}

void CustomOverlayItem::setAppearance(const QFont &font, const QColor &color, bool verticalText,
                                      const QSize &displaySize, bool keepImageAspectRatio)
{
    if (font.pointSize() > 0)
        m_textFont = font;
    if (color.isValid())
        m_textColor = color;
    m_verticalText = verticalText;
    m_displaySize = displaySize;
    if (m_kind == Kind::Image && !m_displaySize.isValid())
        m_displaySize = QSize(DefaultImageWidth, DefaultImageHeight);
    m_keepImageAspectRatio = keepImageAspectRatio;
    updateContent();
}

void CustomOverlayItem::setBottomLayer(bool bottomLayer)
{
    m_bottomLayer = bottomLayer;
    applyStackingOrder();
}

void CustomOverlayItem::setEditing(bool editing)
{
    m_editing = editing;
    setAttribute(Qt::WA_TransparentForMouseEvents, !editing);
    setCursor(editing ? Qt::OpenHandCursor : Qt::ArrowCursor);
    setStyleSheet(editing
        ? QStringLiteral("CustomOverlayItem { background: rgba(255,255,255,210); border: 2px dashed #3479a7; border-radius: 3px; }")
        : QStringLiteral("CustomOverlayItem { background: transparent; border: none; }"));
    applyStackingOrder();
}

void CustomOverlayItem::mousePressEvent(QMouseEvent *event)
{
    if (m_editing && event->button() == Qt::LeftButton) {
        if (isOverResizeHandle(event->position().toPoint())) {
            m_resizing = true;
            m_resizeStartGlobal = event->globalPosition().toPoint();
            m_resizeStartSize = m_content->size();
            setCursor(Qt::SizeFDiagCursor);
            setFocus(Qt::MouseFocusReason);
            raise();
            event->accept();
            return;
        }
        m_dragging = true;
        m_dragOffset = event->position().toPoint();
        setCursor(Qt::ClosedHandCursor);
        setFocus(Qt::MouseFocusReason);
        raise();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void CustomOverlayItem::mouseMoveEvent(QMouseEvent *event)
{
    if (m_resizing) {
        const QPoint delta = event->globalPosition().toPoint() - m_resizeStartGlobal;
        m_displaySize = constrainedResizeSize(
            m_resizeStartSize + QSize(delta.x(), delta.y()));
        updateContent();
        event->accept();
        return;
    }

    if (!m_dragging || !parentWidget()) {
        if (m_editing)
            setCursor(isOverResizeHandle(event->position().toPoint())
                          ? Qt::SizeFDiagCursor : Qt::OpenHandCursor);
        QWidget::mouseMoveEvent(event);
        return;
    }

    const QPoint desired = parentWidget()->mapFromGlobal(event->globalPosition().toPoint()) - m_dragOffset;
    const int maxX = std::max(0, parentWidget()->width() - width());
    const int maxY = std::max(0, parentWidget()->height() - height());
    move(std::clamp(desired.x(), 0, maxX), std::clamp(desired.y(), 0, maxY));
    event->accept();
}

void CustomOverlayItem::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_resizing && event->button() == Qt::LeftButton) {
        m_resizing = false;
        setCursor(Qt::OpenHandCursor);
        emit itemChanged();
        event->accept();
        return;
    }
    if (m_dragging && event->button() == Qt::LeftButton) {
        m_dragging = false;
        setCursor(Qt::OpenHandCursor);
        emit itemChanged();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void CustomOverlayItem::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (m_editing && m_kind == Kind::Text && event->button() == Qt::LeftButton) {
        editText();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void CustomOverlayItem::contextMenuEvent(QContextMenuEvent *event)
{
    if (!m_editing)
        return;

    QMenu menu(this);
    if (m_kind == Kind::Text) {
        menu.addAction(tr("编辑文字..."), this, &CustomOverlayItem::editText);
        menu.addAction(tr("字体和字号..."), this, &CustomOverlayItem::chooseFont);
        QMenu *pointSizeMenu = menu.addMenu(tr("字号"));
        for (const int pointSize : {9, 11, 14, 18, 24, 30, 36, 48, 72}) {
            QAction *pointSizeAction = pointSizeMenu->addAction(QString::number(pointSize));
            pointSizeAction->setCheckable(true);
            pointSizeAction->setChecked(qRound(m_textFont.pointSizeF()) == pointSize);
            connect(pointSizeAction, &QAction::triggered, this,
                    [this, pointSize] { setTextPointSize(pointSize); });
        }
        menu.addAction(tr("文字颜色..."), this, &CustomOverlayItem::chooseTextColor);

        QMenu *directionMenu = menu.addMenu(tr("排列方向"));
        QAction *horizontalAction = directionMenu->addAction(tr("横向"));
        QAction *verticalAction = directionMenu->addAction(tr("竖向"));
        horizontalAction->setCheckable(true);
        verticalAction->setCheckable(true);
        horizontalAction->setChecked(!m_verticalText);
        verticalAction->setChecked(m_verticalText);
        connect(horizontalAction, &QAction::triggered, this, [this] { setVerticalText(false); });
        connect(verticalAction, &QAction::triggered, this, [this] { setVerticalText(true); });

        menu.addAction(tr("调整文本框大小..."), this, &CustomOverlayItem::editDisplaySize);
        menu.addAction(tr("自动适应内容"), this, &CustomOverlayItem::resetDisplaySize);
    } else {
        menu.addAction(tr("调整图片大小..."), this, &CustomOverlayItem::editDisplaySize);
        menu.addAction(tr("恢复默认大小"), this, &CustomOverlayItem::resetDisplaySize);
    }

    QMenu *layerMenu = menu.addMenu(tr("图层"));
    QAction *topLayerAction = layerMenu->addAction(tr("置于最顶层"));
    QAction *bottomLayerAction = layerMenu->addAction(tr("置于最底层"));
    topLayerAction->setCheckable(true);
    bottomLayerAction->setCheckable(true);
    topLayerAction->setChecked(!m_bottomLayer);
    bottomLayerAction->setChecked(m_bottomLayer);
    connect(topLayerAction, &QAction::triggered, this, [this] {
        setBottomLayer(false);
        emit itemChanged();
    });
    connect(bottomLayerAction, &QAction::triggered, this, [this] {
        setBottomLayer(true);
        emit itemChanged();
    });

    menu.addSeparator();
    menu.addAction(tr("删除"), this, &CustomOverlayItem::requestDelete);
    menu.exec(event->globalPos());
}

void CustomOverlayItem::keyPressEvent(QKeyEvent *event)
{
    if (m_editing && event->key() == Qt::Key_Delete) {
        requestDelete();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void CustomOverlayItem::leaveEvent(QEvent *event)
{
    if (m_editing && !m_dragging && !m_resizing)
        setCursor(Qt::OpenHandCursor);
    QWidget::leaveEvent(event);
}

void CustomOverlayItem::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);
    if (!m_editing)
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(QStringLiteral("#245f85")), 2, Qt::SolidLine, Qt::RoundCap));
    const QPoint bottomRight = rect().bottomRight() - QPoint(4, 4);
    painter.drawLine(bottomRight - QPoint(11, 0), bottomRight - QPoint(0, 11));
    painter.drawLine(bottomRight - QPoint(7, 0), bottomRight - QPoint(0, 7));
    painter.drawLine(bottomRight - QPoint(3, 0), bottomRight - QPoint(0, 3));
}

void CustomOverlayItem::updateContent()
{
    m_content->setMinimumSize(0, 0);
    m_content->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);

    if (m_kind == Kind::Text) {
        m_content->setPixmap(QPixmap());
        m_content->setText(m_verticalText ? verticalText(m_value) : m_value);
        m_content->setWordWrap(!m_verticalText);
        m_content->setFont(m_textFont);
        QString fontFamily = m_textFont.family();
        fontFamily.replace(QLatin1Char('\''), QStringLiteral("\\'"));
        QStringList decorations;
        if (m_textFont.underline())
            decorations.append(QStringLiteral("underline"));
        if (m_textFont.strikeOut())
            decorations.append(QStringLiteral("line-through"));
        const QString textDecoration = decorations.isEmpty()
            ? QStringLiteral("none") : decorations.join(QLatin1Char(' '));
        m_content->setStyleSheet(QStringLiteral(
            "QLabel { color: %1; background: rgba(255,255,255,190); padding: 3px; "
            "font-family: '%2'; font-size: %3pt; font-weight: %4; font-style: %5; "
            "text-decoration: %6; }")
                                     .arg(m_textColor.name(QColor::HexArgb), fontFamily)
                                     .arg(m_textFont.pointSizeF(), 0, 'f', 1)
                                     .arg(static_cast<int>(m_textFont.weight()))
                                     .arg(m_textFont.italic() ? QStringLiteral("italic")
                                                              : QStringLiteral("normal"),
                                          textDecoration));
        QSize targetSize;
        if (m_displaySize.isValid()) {
            m_content->setFixedSize(m_displaySize);
            targetSize = m_displaySize;
        } else {
            m_content->setMaximumWidth(m_verticalText ? QWIDGETSIZE_MAX : 320);
            targetSize = m_content->sizeHint();
            if (!m_verticalText && targetSize.width() > 320) {
                targetSize.setWidth(320);
                if (m_content->hasHeightForWidth())
                    targetSize.setHeight(m_content->heightForWidth(targetSize.width()));
            }
        }
        const QMargins margins = layout()->contentsMargins();
        resize(targetSize.width() + margins.left() + margins.right(),
               targetSize.height() + margins.top() + margins.bottom());
        layout()->invalidate();
        layout()->activate();
        updateGeometry();
        update();
        return;
    }

    const QPixmap source(m_value);
    const QSize targetSize = m_displaySize.isValid()
        ? m_displaySize : QSize(DefaultImageWidth, DefaultImageHeight);
    m_content->setFixedSize(targetSize);
    if (source.isNull()) {
        m_content->setText(tr("图片不可用\n%1").arg(QFileInfo(m_value).fileName()));
        m_content->setPixmap(QPixmap());
    } else {
        m_content->setText(QString());
        m_content->setPixmap(source.scaled(targetSize,
                                           m_keepImageAspectRatio ? Qt::KeepAspectRatio
                                                                  : Qt::IgnoreAspectRatio,
                                           Qt::SmoothTransformation));
    }
    m_content->setStyleSheet(QStringLiteral("QLabel { background: rgba(255,255,255,180); padding: 2px; }"));
    const QMargins margins = layout()->contentsMargins();
    resize(targetSize.width() + margins.left() + margins.right(),
           targetSize.height() + margins.top() + margins.bottom());
    layout()->invalidate();
    layout()->activate();
    updateGeometry();
    update();
}

void CustomOverlayItem::editText()
{
    bool accepted = false;
    const QString text = QInputDialog::getMultiLineText(this, tr("编辑文字"), tr("文字内容"),
                                                        m_value, &accepted).trimmed();
    if (!accepted || text.isEmpty())
        return;
    m_value = text;
    updateContent();
    emit itemChanged();
}

void CustomOverlayItem::chooseFont()
{
    bool accepted = false;
    const QFont font = QFontDialog::getFont(&accepted, m_textFont, this, tr("选择字体和字号"));
    if (!accepted)
        return;
    m_textFont = font;
    updateContent();
    emit itemChanged();
}

void CustomOverlayItem::chooseTextColor()
{
    const QColor color = QColorDialog::getColor(m_textColor, this, tr("选择文字颜色"));
    if (!color.isValid())
        return;
    m_textColor = color;
    updateContent();
    emit itemChanged();
}

void CustomOverlayItem::setTextPointSize(int pointSize)
{
    m_textFont.setPointSize(pointSize);
    updateContent();
    emit itemChanged();
}

void CustomOverlayItem::setVerticalText(bool vertical)
{
    if (m_verticalText == vertical)
        return;
    m_verticalText = vertical;
    updateContent();
    emit itemChanged();
}

void CustomOverlayItem::editDisplaySize()
{
    QDialog dialog(this);
    dialog.setWindowTitle(m_kind == Kind::Text ? tr("调整文本框大小") : tr("调整图片大小"));
    auto *layout = new QFormLayout(&dialog);

    auto *widthSpin = new QSpinBox(&dialog);
    auto *heightSpin = new QSpinBox(&dialog);
    for (QSpinBox *spin : {widthSpin, heightSpin}) {
        spin->setRange(24, 1600);
        spin->setSuffix(tr(" 像素"));
    }
    const QSize currentSize = m_displaySize.isValid() ? m_displaySize : m_content->size();
    widthSpin->setValue(std::max(24, currentSize.width()));
    heightSpin->setValue(std::max(24, currentSize.height()));
    layout->addRow(tr("宽度"), widthSpin);
    layout->addRow(tr("高度"), heightSpin);

    QCheckBox *optionCheck = new QCheckBox(&dialog);
    if (m_kind == Kind::Text) {
        optionCheck->setText(tr("自动适应内容"));
        optionCheck->setChecked(!m_displaySize.isValid());
        widthSpin->setEnabled(!optionCheck->isChecked());
        heightSpin->setEnabled(!optionCheck->isChecked());
        connect(optionCheck, &QCheckBox::toggled, widthSpin, &QWidget::setDisabled);
        connect(optionCheck, &QCheckBox::toggled, heightSpin, &QWidget::setDisabled);
    } else {
        optionCheck->setText(tr("保持图片原始比例（不拉伸）"));
        optionCheck->setChecked(m_keepImageAspectRatio);
    }
    layout->addRow(QString(), optionCheck);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                                         Qt::Horizontal, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return;

    if (m_kind == Kind::Text)
        m_displaySize = optionCheck->isChecked() ? QSize() : QSize(widthSpin->value(), heightSpin->value());
    else {
        m_displaySize = QSize(widthSpin->value(), heightSpin->value());
        m_keepImageAspectRatio = optionCheck->isChecked();
    }
    updateContent();
    emit itemChanged();
}

void CustomOverlayItem::resetDisplaySize()
{
    m_displaySize = m_kind == Kind::Image
        ? QSize(DefaultImageWidth, DefaultImageHeight) : QSize();
    if (m_kind == Kind::Image)
        m_keepImageAspectRatio = true;
    updateContent();
    emit itemChanged();
}

void CustomOverlayItem::requestDelete()
{
    emit deleteRequested(this);
}

void CustomOverlayItem::applyStackingOrder()
{
    if (m_editing || !m_bottomLayer)
        raise();
    else
        lower();
}

bool CustomOverlayItem::isOverResizeHandle(const QPoint &position) const
{
    return position.x() >= width() - ResizeHandleSize
        && position.y() >= height() - ResizeHandleSize;
}

QSize CustomOverlayItem::constrainedResizeSize(const QSize &requested) const
{
    QSize size(std::clamp(requested.width(), 24, 1600),
               std::clamp(requested.height(), 24, 1600));
    if (m_kind != Kind::Image || !m_keepImageAspectRatio)
        return size;

    const QPixmap source(m_value);
    if (source.isNull() || source.height() <= 0)
        return size;
    const qreal ratio = static_cast<qreal>(source.width()) / source.height();
    const int widthFromHeight = qRound(size.height() * ratio);
    const int heightFromWidth = qRound(size.width() / ratio);
    if (qAbs(widthFromHeight - size.width()) < qAbs(heightFromWidth - size.height()))
        size.setWidth(std::clamp(widthFromHeight, 24, 1600));
    else
        size.setHeight(std::clamp(heightFromWidth, 24, 1600));
    return size;
}
