#include "mainwindow.h"
#include "positionpickerbutton.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QInputDialog>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStatusBar>
#include <QStyle>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include <windows.h>

#include <algorithm>

namespace {
constexpr int HotkeyToggleClick = 1;
constexpr int HotkeyToggleRecord = 2;
constexpr int HotkeyTogglePlayback = 3;

QLabel *sectionTitle(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("sectionTitle"));
    return label;
}

QLabel *hotkeyBadge(QWidget *parent)
{
    auto *label = new QLabel(parent);
    label->setObjectName(QStringLiteral("hotkeyBadge"));
    label->setAlignment(Qt::AlignCenter);
    label->setMinimumWidth(72);
    return label;
}

QIcon imageOverlayIcon()
{
    QPixmap pixmap(22, 22);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(QStringLiteral("#245f85")), 1.8));
    painter.drawRoundedRect(QRectF(2, 3, 18, 16), 2, 2);
    painter.drawEllipse(QRectF(14, 6, 3, 3));
    painter.drawPolyline(QPolygonF({QPointF(4, 16), QPointF(9, 10), QPointF(13, 14),
                                    QPointF(16, 11), QPointF(19, 16)}));
    return QIcon(pixmap);
}

QIcon layoutEditIcon()
{
    QPixmap pixmap(22, 22);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(QStringLiteral("#245f85")), 2.2, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(5, 17), QPointF(16, 6));
    painter.drawLine(QPointF(14, 4), QPointF(18, 8));
    painter.drawLine(QPointF(4, 18), QPointF(8, 17));
    return QIcon(pixmap);
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    connectSignals();
    loadClickPositions();
    loadOverlays();
    loadHotkeys();
    if (!registerGlobalHotkeys()) {
        m_clickHotkey = QKeySequence(Qt::Key_F6);
        m_recordHotkey = QKeySequence(Qt::Key_F7);
        m_playbackHotkey = QKeySequence(Qt::Key_F8);
        m_clickHotkeyEdit->setKeySequence(m_clickHotkey);
        m_recordHotkeyEdit->setKeySequence(m_recordHotkey);
        m_playbackHotkeyEdit->setKeySequence(m_playbackHotkey);
        if (!registerGlobalHotkeys())
            setStatus(tr("全局快捷键注册失败，仍可使用界面按钮"));
    }
    updateHotkeyLabels();
    updateControls();
}

MainWindow::~MainWindow()
{
    unregisterGlobalHotkeys();
}

void MainWindow::buildUi()
{
    setWindowTitle(tr("鼠标连点器"));
    setMinimumSize(720, 620);
    resize(760, 680);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(22, 18, 22, 14);
    root->setSpacing(14);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(tr("鼠标连点器"), central);
    title->setObjectName(QStringLiteral("pageTitle"));
    m_addTextButton = new QToolButton(central);
    m_addTextButton->setText(QStringLiteral("T+"));
    m_addTextButton->setToolTip(tr("在当前页面添加文字"));
    m_addTextButton->setAccessibleName(tr("添加文字"));
    m_addImageButton = new QToolButton(central);
    m_addImageButton->setIcon(imageOverlayIcon());
    m_addImageButton->setToolTip(tr("在当前页面添加图片"));
    m_addImageButton->setAccessibleName(tr("添加图片"));
    m_editOverlayButton = new QToolButton(central);
    m_editOverlayButton->setIcon(layoutEditIcon());
    m_editOverlayButton->setToolTip(tr("编辑文字和图片的位置"));
    m_editOverlayButton->setAccessibleName(tr("编辑布局"));
    m_editOverlayButton->setCheckable(true);
    for (QToolButton *button : {m_addTextButton, m_addImageButton, m_editOverlayButton}) {
        button->setFixedSize(36, 36);
        button->setIconSize(QSize(20, 20));
    }
    header->addWidget(title);
    header->addStretch();
    header->addWidget(m_addTextButton);
    header->addWidget(m_addImageButton);
    header->addWidget(m_editOverlayButton);
    root->addLayout(header);

    m_tabs = new QTabWidget(central);
    m_tabs->setDocumentMode(true);
    root->addWidget(m_tabs, 1);

    auto *clickPage = new QWidget(m_tabs);
    clickPage->setObjectName(QStringLiteral("tabPage"));
    auto *clickRoot = new QVBoxLayout(clickPage);
    clickRoot->setContentsMargins(24, 22, 24, 20);
    clickRoot->setSpacing(16);
    clickRoot->addWidget(sectionTitle(tr("点击参数"), clickPage));

    auto *clickForm = new QFormLayout;
    clickForm->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    clickForm->setFormAlignment(Qt::AlignTop);
    clickForm->setHorizontalSpacing(28);
    clickForm->setVerticalSpacing(14);
    clickForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_buttonCombo = new QComboBox(clickPage);
    m_buttonCombo->addItems({tr("鼠标左键"), tr("鼠标右键"), tr("鼠标中键")});
    m_intervalSpin = new QSpinBox(clickPage);
    m_intervalSpin->setRange(1, 60000);
    m_intervalSpin->setValue(100);
    m_intervalSpin->setSuffix(tr(" 毫秒"));
    m_clickCountSpin = new QSpinBox(clickPage);
    m_clickCountSpin->setRange(1, 1000000);
    m_clickCountSpin->setValue(100);
    m_clickModeCombo = new QComboBox(clickPage);
    m_clickModeCombo->addItems({tr("无限次"), tr("自定义次数")});
    auto *clickCountRow = new QHBoxLayout;
    clickCountRow->setContentsMargins(0, 0, 0, 0);
    clickCountRow->setSpacing(8);
    clickCountRow->addWidget(m_clickModeCombo, 1);
    clickCountRow->addWidget(m_clickCountSpin, 1);
    clickForm->addRow(tr("点击按键"), m_buttonCombo);
    clickForm->addRow(tr("点击间隔"), m_intervalSpin);
    clickForm->addRow(tr("点击次数"), clickCountRow);

    auto *positionPanel = new QWidget(clickPage);
    auto *positionRoot = new QVBoxLayout(positionPanel);
    positionRoot->setContentsMargins(0, 0, 0, 0);
    positionRoot->setSpacing(10);
    m_fixedPositionCheck = new QCheckBox(tr("使用固定坐标"), positionPanel);
    positionRoot->addWidget(m_fixedPositionCheck);

    auto *positionListRow = new QHBoxLayout;
    positionListRow->setContentsMargins(0, 0, 0, 0);
    positionListRow->setSpacing(8);
    m_positionList = new QListWidget(positionPanel);
    m_positionList->setMinimumHeight(78);
    m_positionList->setMaximumHeight(96);
    m_positionList->setAlternatingRowColors(true);
    m_positionList->setSelectionMode(QAbstractItemView::SingleSelection);
    auto *positionListActions = new QVBoxLayout;
    positionListActions->setContentsMargins(0, 0, 0, 0);
    positionListActions->setSpacing(4);
    m_movePositionUpButton = new QPushButton(positionPanel);
    m_movePositionUpButton->setIcon(style()->standardIcon(QStyle::SP_ArrowUp));
    m_movePositionUpButton->setToolTip(tr("上移点位"));
    m_movePositionDownButton = new QPushButton(positionPanel);
    m_movePositionDownButton->setIcon(style()->standardIcon(QStyle::SP_ArrowDown));
    m_movePositionDownButton->setToolTip(tr("下移点位"));
    m_removePositionButton = new QPushButton(positionPanel);
    m_removePositionButton->setIcon(style()->standardIcon(QStyle::SP_DialogDiscardButton));
    m_removePositionButton->setToolTip(tr("删除点位"));
    for (QPushButton *button : {m_movePositionUpButton, m_movePositionDownButton, m_removePositionButton})
        button->setFixedSize(36, 28);
    positionListActions->addWidget(m_movePositionUpButton);
    positionListActions->addWidget(m_movePositionDownButton);
    positionListActions->addWidget(m_removePositionButton);
    positionListActions->addStretch();
    positionListRow->addWidget(m_positionList, 1);
    positionListRow->addLayout(positionListActions);
    positionRoot->addLayout(positionListRow);

    auto *positionRow = new QHBoxLayout;
    positionRow->setContentsMargins(0, 0, 0, 0);
    positionRow->setSpacing(8);
    m_xSpin = new QSpinBox(positionPanel);
    m_ySpin = new QSpinBox(positionPanel);
    for (QSpinBox *spin : {m_xSpin, m_ySpin}) {
        spin->setRange(-32768, 32767);
        spin->setMinimumWidth(100);
    }
    m_positionPicker = new PositionPickerButton(positionPanel);
    positionRow->addWidget(new QLabel(QStringLiteral("X"), positionPanel));
    positionRow->addWidget(m_xSpin);
    positionRow->addSpacing(8);
    positionRow->addWidget(new QLabel(QStringLiteral("Y"), positionPanel));
    positionRow->addWidget(m_ySpin);
    positionRow->addStretch();
    m_positionPicker->setText(tr("拖动准星添加"));
    positionRow->addWidget(m_positionPicker);
    positionRoot->addLayout(positionRow);
    clickForm->addRow(tr("点击位置"), positionPanel);
    clickRoot->addLayout(clickForm);
    clickRoot->addStretch();

    auto *clickActionBar = new QFrame(clickPage);
    clickActionBar->setObjectName(QStringLiteral("actionBar"));
    auto *clickActions = new QHBoxLayout(clickActionBar);
    clickActions->setContentsMargins(14, 10, 12, 10);
    m_clickProgressLabel = new QLabel(tr("尚未开始"), clickActionBar);
    m_clickHotkeyLabel = hotkeyBadge(clickActionBar);
    m_clickButton = new QPushButton(tr("开始连点"), clickActionBar);
    m_clickButton->setObjectName(QStringLiteral("primaryButton"));
    m_clickButton->setMinimumWidth(150);
    clickActions->addWidget(m_clickProgressLabel);
    clickActions->addStretch();
    clickActions->addWidget(m_clickHotkeyLabel);
    clickActions->addWidget(m_clickButton);
    clickRoot->addWidget(clickActionBar);
    m_tabs->addTab(clickPage, tr("连续点击"));

    auto *recordPage = new QWidget(m_tabs);
    recordPage->setObjectName(QStringLiteral("tabPage"));
    auto *recordRoot = new QVBoxLayout(recordPage);
    recordRoot->setContentsMargins(24, 22, 24, 20);
    recordRoot->setSpacing(16);
    recordRoot->addWidget(sectionTitle(tr("录制内容"), recordPage));
    m_recordingCountLabel = new QLabel(tr("已录制 0 个事件"), recordPage);
    m_recordingCountLabel->setObjectName(QStringLiteral("metricLabel"));
    recordRoot->addWidget(m_recordingCountLabel);
    recordRoot->addSpacing(8);
    recordRoot->addWidget(sectionTitle(tr("回放参数"), recordPage));

    auto *recordForm = new QFormLayout;
    recordForm->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    recordForm->setHorizontalSpacing(28);
    recordForm->setVerticalSpacing(14);
    recordForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    m_speedSpin = new QDoubleSpinBox(recordPage);
    m_speedSpin->setRange(0.1, 10.0);
    m_speedSpin->setSingleStep(0.1);
    m_speedSpin->setValue(1.0);
    m_speedSpin->setSuffix(QStringLiteral("x"));
    m_repeatSpin = new QSpinBox(recordPage);
    m_repeatSpin->setRange(1, 9999);
    m_repeatSpin->setValue(1);
    m_repeatSpin->setSuffix(tr(" 次"));
    m_repeatModeCombo = new QComboBox(recordPage);
    m_repeatModeCombo->addItems({tr("自定义次数"), tr("无限次")});
    auto *repeatRow = new QHBoxLayout;
    repeatRow->setContentsMargins(0, 0, 0, 0);
    repeatRow->setSpacing(8);
    repeatRow->addWidget(m_repeatModeCombo, 1);
    repeatRow->addWidget(m_repeatSpin, 1);
    recordForm->addRow(tr("回放速度"), m_speedSpin);
    recordForm->addRow(tr("重复次数"), repeatRow);
    recordRoot->addLayout(recordForm);
    recordRoot->addStretch();

    auto *recordActionBar = new QFrame(recordPage);
    recordActionBar->setObjectName(QStringLiteral("actionBar"));
    auto *recordActions = new QGridLayout(recordActionBar);
    recordActions->setContentsMargins(12, 10, 12, 10);
    recordActions->setHorizontalSpacing(8);
    m_recordButton = new QPushButton(tr("开始录制"), recordActionBar);
    m_playButton = new QPushButton(tr("开始回放"), recordActionBar);
    m_clearButton = new QPushButton(recordActionBar);
    m_clearButton->setIcon(style()->standardIcon(QStyle::SP_DialogResetButton));
    m_clearButton->setToolTip(tr("清空录制"));
    m_clearButton->setFixedWidth(42);
    m_recordHotkeyLabel = hotkeyBadge(recordActionBar);
    m_playbackHotkeyLabel = hotkeyBadge(recordActionBar);
    recordActions->addWidget(m_recordHotkeyLabel, 0, 0);
    recordActions->addWidget(m_recordButton, 0, 1);
    recordActions->addWidget(m_playbackHotkeyLabel, 0, 2);
    recordActions->addWidget(m_playButton, 0, 3);
    recordActions->addWidget(m_clearButton, 0, 4);
    recordActions->setColumnStretch(1, 1);
    recordActions->setColumnStretch(3, 1);
    recordRoot->addWidget(recordActionBar);
    m_tabs->addTab(recordPage, tr("录制回放"));

    auto *hotkeyPage = new QWidget(m_tabs);
    hotkeyPage->setObjectName(QStringLiteral("tabPage"));
    auto *hotkeyRoot = new QVBoxLayout(hotkeyPage);
    hotkeyRoot->setContentsMargins(24, 22, 24, 20);
    hotkeyRoot->setSpacing(18);
    hotkeyRoot->addWidget(sectionTitle(tr("全局快捷键"), hotkeyPage));

    auto *hotkeyForm = new QFormLayout;
    hotkeyForm->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    hotkeyForm->setHorizontalSpacing(28);
    hotkeyForm->setVerticalSpacing(16);
    hotkeyForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    m_clickHotkeyEdit = new QKeySequenceEdit(hotkeyPage);
    m_recordHotkeyEdit = new QKeySequenceEdit(hotkeyPage);
    m_playbackHotkeyEdit = new QKeySequenceEdit(hotkeyPage);
    for (QKeySequenceEdit *edit : {m_clickHotkeyEdit, m_recordHotkeyEdit, m_playbackHotkeyEdit}) {
        edit->setMaximumSequenceLength(1);
        edit->setClearButtonEnabled(true);
    }
    hotkeyForm->addRow(tr("开始 / 停止连点"), m_clickHotkeyEdit);
    hotkeyForm->addRow(tr("开始 / 停止录制"), m_recordHotkeyEdit);
    hotkeyForm->addRow(tr("开始 / 停止回放"), m_playbackHotkeyEdit);
    hotkeyRoot->addLayout(hotkeyForm);
    hotkeyRoot->addStretch();

    auto *hotkeyActions = new QHBoxLayout;
    auto *resetButton = new QPushButton(tr("恢复默认"), hotkeyPage);
    resetButton->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    m_applyHotkeysButton = new QPushButton(tr("应用快捷键"), hotkeyPage);
    m_applyHotkeysButton->setObjectName(QStringLiteral("primaryButton"));
    m_applyHotkeysButton->setMinimumWidth(150);
    hotkeyActions->addWidget(resetButton);
    hotkeyActions->addStretch();
    hotkeyActions->addWidget(m_applyHotkeysButton);
    hotkeyRoot->addLayout(hotkeyActions);
    m_tabs->addTab(hotkeyPage, tr("快捷键"));

    connect(resetButton, &QPushButton::clicked, this, &MainWindow::resetHotkeys);

    setCentralWidget(central);
    m_statusLabel = new QLabel(tr("就绪"), this);
    statusBar()->addWidget(m_statusLabel, 1);

    setStyleSheet(QStringLiteral(
        "QWidget { color: #1b2631; }"
        "QMainWindow { background: #f1f4f6; }"
        "QLabel { color: #25313c; background: transparent; font-weight: 400; }"
        "QLabel#pageTitle { color: #111820; font-size: 18pt; font-weight: 700; }"
        "QLabel#sectionTitle { color: #18212b; font-size: 12pt; font-weight: 600; }"
        "QLabel#metricLabel { color: #245f85; font-size: 15pt; font-weight: 600; }"
        "QLabel#hotkeyBadge { color: #314353; background: #dfe8ef; border-radius: 4px; "
        "padding: 5px 8px; font-size: 9.5pt; font-weight: 600; }"
        "QTabWidget::pane { background: #ffffff; border: 1px solid #c7d0d9; border-radius: 5px; top: -1px; }"
        "QTabBar::tab { color: #4b5a67; background: #e5eaee; border: 1px solid #c7d0d9; "
        "padding: 9px 22px; min-width: 92px; }"
        "QTabBar::tab:selected { color: #17364d; background: #ffffff; border-bottom-color: #ffffff; font-weight: 600; }"
        "QTabBar::tab:hover:!selected { background: #dbe3e9; }"
        "QCheckBox { color: #1b2631; spacing: 8px; }"
        "QListWidget { color: #17212b; background: #ffffff; alternate-background-color: #f3f6f8; "
        "border: 1px solid #aeb8c2; border-radius: 4px; padding: 2px; }"
        "QListWidget::item { min-height: 28px; padding: 2px 7px; }"
        "QListWidget::item:selected { color: #ffffff; background: #3479a7; }"
        "QToolButton { color: #21313f; background: #ffffff; border: 1px solid #aeb8c2; "
        "border-radius: 4px; font-weight: 700; }"
        "QToolButton:hover { background: #e8f1f8; border-color: #637789; }"
        "QToolButton:checked { color: #ffffff; background: #245f85; border-color: #245f85; }"
        "QPushButton { color: #17212b; min-height: 32px; padding: 2px 13px; border: 1px solid #aeb8c2; "
        "border-radius: 4px; background: #ffffff; }"
        "QPushButton:hover { background: #e8f1f8; border-color: #637789; }"
        "QPushButton:pressed { background: #d7e3ec; }"
        "QPushButton#primaryButton { color: #ffffff; background: #245f85; border-color: #245f85; font-weight: 600; }"
        "QPushButton#primaryButton:hover { background: #1b4e70; border-color: #1b4e70; }"
        "QPushButton:disabled { color: #687480; background: #e8ebee; border-color: #c4cbd2; }"
        "QPushButton#primaryButton:disabled { color: #e5e9ec; background: #8295a3; border-color: #8295a3; }"
        "QSpinBox, QDoubleSpinBox, QComboBox, QKeySequenceEdit { color: #17212b; min-height: 32px; "
        "padding: 2px 8px; border: 1px solid #aeb8c2; border-radius: 4px; background: #ffffff; "
        "selection-color: #ffffff; selection-background-color: #286a96; }"
        "QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QKeySequenceEdit:focus { border: 2px solid #3479a7; }"
        "QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled, QKeySequenceEdit:disabled { "
        "color: #687480; background: #e8ebee; }"
        "QFrame#actionBar { background: #edf2f5; border-top: 1px solid #d1d9df; }"
        "QStatusBar { color: #25313c; background: #ffffff; border-top: 1px solid #c8d0d9; }"
        "QToolTip { color: #ffffff; background: #26333f; border: 1px solid #111820; padding: 4px; }"));
}

void MainWindow::connectSignals()
{
    connect(m_clickButton, &QPushButton::clicked, this, &MainWindow::toggleClicking);
    connect(m_recordButton, &QPushButton::clicked, this, &MainWindow::toggleRecording);
    connect(m_playButton, &QPushButton::clicked, this, &MainWindow::togglePlayback);
    connect(m_clearButton, &QPushButton::clicked, &m_controller, &MouseController::clearRecording);
    connect(m_fixedPositionCheck, &QCheckBox::toggled, this, [this] {
        QTimer::singleShot(0, this, &MainWindow::updateControls);
    });
    connect(m_positionList, &QListWidget::currentRowChanged, this, &MainWindow::updatePositionEditor);
    connect(m_xSpin, &QSpinBox::valueChanged, this, &MainWindow::updateSelectedPosition);
    connect(m_ySpin, &QSpinBox::valueChanged, this, &MainWindow::updateSelectedPosition);
    connect(m_removePositionButton, &QPushButton::clicked, this, &MainWindow::removeSelectedPosition);
    connect(m_movePositionUpButton, &QPushButton::clicked, this, [this] { moveSelectedPosition(-1); });
    connect(m_movePositionDownButton, &QPushButton::clicked, this, [this] { moveSelectedPosition(1); });
    connect(m_clickModeCombo, &QComboBox::currentIndexChanged, this, &MainWindow::updateControls);
    connect(m_repeatModeCombo, &QComboBox::currentIndexChanged, this, &MainWindow::updateControls);
    connect(m_applyHotkeysButton, &QPushButton::clicked, this, &MainWindow::applyHotkeys);
    connect(m_addTextButton, &QToolButton::clicked, this, &MainWindow::addTextOverlay);
    connect(m_addImageButton, &QToolButton::clicked, this, &MainWindow::addImageOverlay);
    connect(m_editOverlayButton, &QToolButton::toggled, this, &MainWindow::setOverlayEditing);

    connect(m_positionPicker, &PositionPickerButton::pickingStarted, this, [this] {
        QTimer::singleShot(0, this, [this] {
            m_fixedPositionCheck->setChecked(true);
        });
        setWindowOpacity(0.35);
        setStatus(tr("正在选取点击位置"));
    });
    connect(m_positionPicker, &PositionPickerButton::positionChanged, this, [this](const QPoint &position) {
        setStatus(tr("坐标：%1, %2").arg(position.x()).arg(position.y()));
    });
    connect(m_positionPicker, &PositionPickerButton::positionSelected, this, [this](const QPoint &position) {
        setWindowOpacity(1.0);
        addClickPosition(position);
        setStatus(tr("已添加点位：%1, %2").arg(position.x()).arg(position.y()));
    });
    connect(m_positionPicker, &PositionPickerButton::pickingCanceled, this, [this] {
        setWindowOpacity(1.0);
        setStatus(tr("已取消位置选择"));
    });

    connect(&m_controller, &MouseController::clickingChanged, this, [this](bool active) {
        m_clickButton->setText(active ? tr("停止连点") : tr("开始连点"));
        setStatus(active ? tr("正在连点") : tr("连点已停止"));
        updateControls();
    });
    connect(&m_controller, &MouseController::clickProgress, this, [this](int value, int limit) {
        m_clickProgressLabel->setText(limit > 0 ? tr("已执行 %1 / %2 次").arg(value).arg(limit)
                                               : tr("已执行 %1 次").arg(value));
    });
    connect(&m_controller, &MouseController::recordingChanged, this, [this](bool active) {
        m_recordButton->setText(active ? tr("停止录制") : tr("开始录制"));
        setStatus(active ? tr("正在录制鼠标操作") : tr("录制已停止"));
        updateControls();
    });
    connect(&m_controller, &MouseController::recordingCountChanged, this, [this](int count) {
        m_recordingCountLabel->setText(tr("已录制 %1 个事件").arg(count));
        updateControls();
    });
    connect(&m_controller, &MouseController::playbackChanged, this, [this](bool active) {
        m_playButton->setText(active ? tr("停止回放") : tr("开始回放"));
        setStatus(active ? tr("正在回放录制") : tr("回放已停止"));
        updateControls();
    });
    connect(&m_controller, &MouseController::playbackProgress, this, [this](int current, int total) {
        setStatus(total > 0 ? tr("正在回放：第 %1 / %2 轮").arg(current).arg(total)
                            : tr("正在无限回放：第 %1 轮").arg(current));
    });
    connect(&m_controller, &MouseController::errorOccurred, this, [this](const QString &message) {
        QMessageBox::warning(this, tr("操作失败"), message);
        setStatus(message);
        updateControls();
    });
}

void MainWindow::loadClickPositions()
{
    QSettings settings;
    const QVariantList savedPositions = settings.value(QStringLiteral("click/positions")).toList();
    for (const QVariant &savedPosition : savedPositions) {
        const QPoint position = savedPosition.toPoint();
        auto *item = new QListWidgetItem(m_positionList);
        item->setData(Qt::UserRole, position);
    }
    const bool hasPositions = m_positionList->count() > 0;
    m_fixedPositionCheck->setChecked(hasPositions);
    if (hasPositions) {
        m_positionList->setCurrentRow(0);
    }
    saveClickPositions();
    updatePositionEditor();
}

void MainWindow::saveClickPositions() const
{
    QVariantList positions;
    positions.reserve(m_positionList->count());
    for (int row = 0; row < m_positionList->count(); ++row) {
        QListWidgetItem *item = m_positionList->item(row);
        const QPoint position = item->data(Qt::UserRole).toPoint();
        item->setText(tr("%1.  X: %2    Y: %3").arg(row + 1).arg(position.x()).arg(position.y()));
        positions.append(position);
    }
    QSettings settings;
    settings.setValue(QStringLiteral("click/positions"), positions);
}

void MainWindow::addClickPosition(const QPoint &position)
{
    auto *item = new QListWidgetItem(m_positionList);
    item->setData(Qt::UserRole, position);
    m_positionList->setCurrentItem(item);
    m_fixedPositionCheck->setChecked(true);
    saveClickPositions();
    updatePositionEditor();
    updateControls();
}

void MainWindow::removeSelectedPosition()
{
    const int row = m_positionList->currentRow();
    if (row < 0)
        return;
    delete m_positionList->takeItem(row);
    if (m_positionList->count() > 0) {
        m_positionList->setCurrentRow(std::min(row, m_positionList->count() - 1));
    } else {
        m_fixedPositionCheck->setChecked(false);
    }
    saveClickPositions();
    updatePositionEditor();
    updateControls();
}

void MainWindow::moveSelectedPosition(int offset)
{
    const int sourceRow = m_positionList->currentRow();
    const int targetRow = sourceRow + offset;
    if (sourceRow < 0 || targetRow < 0 || targetRow >= m_positionList->count())
        return;
    QListWidgetItem *item = m_positionList->takeItem(sourceRow);
    m_positionList->insertItem(targetRow, item);
    m_positionList->setCurrentRow(targetRow);
    saveClickPositions();
    updateControls();
}

void MainWindow::updatePositionEditor()
{
    const QListWidgetItem *item = m_positionList->currentItem();
    const QSignalBlocker blockX(m_xSpin);
    const QSignalBlocker blockY(m_ySpin);
    if (item) {
        const QPoint position = item->data(Qt::UserRole).toPoint();
        m_xSpin->setValue(position.x());
        m_ySpin->setValue(position.y());
    } else {
        m_xSpin->setValue(0);
        m_ySpin->setValue(0);
    }
    updateControls();
}

void MainWindow::updateSelectedPosition()
{
    QListWidgetItem *item = m_positionList->currentItem();
    if (!item)
        return;
    item->setData(Qt::UserRole, QPoint(m_xSpin->value(), m_ySpin->value()));
    saveClickPositions();
}

QVector<QPoint> MainWindow::clickPositions() const
{
    QVector<QPoint> positions;
    positions.reserve(m_positionList->count());
    for (int row = 0; row < m_positionList->count(); ++row)
        positions.append(m_positionList->item(row)->data(Qt::UserRole).toPoint());
    return positions;
}

void MainWindow::loadOverlays()
{
    QSettings settings;
    const int count = settings.beginReadArray(QStringLiteral("overlays/items"));
    for (int index = 0; index < count; ++index) {
        settings.setArrayIndex(index);
        const int tabIndex = settings.value(QStringLiteral("tab"), 0).toInt();
        const QString kindName = settings.value(QStringLiteral("kind")).toString();
        const QString value = settings.value(QStringLiteral("value")).toString();
        const QPoint position = settings.value(QStringLiteral("position")).toPoint();
        if (tabIndex < 0 || tabIndex >= m_tabs->count() || value.isEmpty())
            continue;
        const auto kind = kindName == QStringLiteral("image")
            ? CustomOverlayItem::Kind::Image : CustomOverlayItem::Kind::Text;
        CustomOverlayItem *item = createOverlayItem(kind, value, tabIndex, position);
        QFont font = item->textFont();
        const QString savedFont = settings.value(QStringLiteral("font")).toString();
        if (!savedFont.isEmpty())
            font.fromString(savedFont);
        const QColor color(settings.value(QStringLiteral("color"), QStringLiteral("#17212b")).toString());
        const bool vertical = settings.value(QStringLiteral("vertical"), false).toBool();
        const QSize displaySize = settings.value(QStringLiteral("size")).toSize();
        const bool keepAspectRatio = settings.value(QStringLiteral("keepAspectRatio"), true).toBool();
        item->setAppearance(font, color, vertical, displaySize, keepAspectRatio);
        item->setBottomLayer(settings.value(QStringLiteral("bottomLayer"), false).toBool());
    }
    settings.endArray();
}

void MainWindow::saveOverlays() const
{
    QSettings settings;
    settings.beginWriteArray(QStringLiteral("overlays/items"), m_overlayItems.size());
    for (int index = 0; index < m_overlayItems.size(); ++index) {
        CustomOverlayItem *item = m_overlayItems.at(index);
        settings.setArrayIndex(index);
        settings.setValue(QStringLiteral("tab"), m_tabs->indexOf(item->parentWidget()));
        settings.setValue(QStringLiteral("kind"),
                          item->kind() == CustomOverlayItem::Kind::Image
                              ? QStringLiteral("image") : QStringLiteral("text"));
        settings.setValue(QStringLiteral("value"), item->value());
        settings.setValue(QStringLiteral("position"), item->pos());
        settings.setValue(QStringLiteral("font"), item->textFont().toString());
        settings.setValue(QStringLiteral("color"), item->textColor().name(QColor::HexArgb));
        settings.setValue(QStringLiteral("vertical"), item->isVerticalText());
        settings.setValue(QStringLiteral("size"), item->displaySize());
        settings.setValue(QStringLiteral("keepAspectRatio"), item->keepsImageAspectRatio());
        settings.setValue(QStringLiteral("bottomLayer"), item->isBottomLayer());
    }
    settings.endArray();
}

void MainWindow::addTextOverlay()
{
    bool accepted = false;
    const QString text = QInputDialog::getMultiLineText(this, tr("添加文字"), tr("文字内容"),
                                                        QString(), &accepted).trimmed();
    if (!accepted || text.isEmpty())
        return;

    QWidget *page = m_tabs->currentWidget();
    CustomOverlayItem *item = createOverlayItem(CustomOverlayItem::Kind::Text, text,
                                                 m_tabs->currentIndex(), QPoint());
    item->move(std::max(0, (page->width() - item->width()) / 2),
               std::max(0, (page->height() - item->height()) / 2));
    m_editOverlayButton->setChecked(true);
    saveOverlays();
    setStatus(tr("已添加文字，拖动可调整位置"));
}

void MainWindow::addImageOverlay()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择图片"), QString(), tr("图片文件 (*.png *.jpg *.jpeg *.bmp *.gif *.webp)"));
    if (path.isEmpty())
        return;

    QWidget *page = m_tabs->currentWidget();
    CustomOverlayItem *item = createOverlayItem(CustomOverlayItem::Kind::Image, path,
                                                 m_tabs->currentIndex(), QPoint());
    item->move(std::max(0, (page->width() - item->width()) / 2),
               std::max(0, (page->height() - item->height()) / 2));
    m_editOverlayButton->setChecked(true);
    saveOverlays();
    setStatus(tr("已添加图片，拖动可调整位置"));
}

CustomOverlayItem *MainWindow::createOverlayItem(CustomOverlayItem::Kind kind, const QString &value,
                                                  int tabIndex, const QPoint &position)
{
    QWidget *page = m_tabs->widget(tabIndex);
    auto *item = new CustomOverlayItem(kind, value, page);
    item->move(position);
    item->setEditing(m_editOverlayButton && m_editOverlayButton->isChecked());
    item->show();
    item->raise();
    m_overlayItems.append(item);
    connect(item, &CustomOverlayItem::itemChanged, this, &MainWindow::saveOverlays);
    connect(item, &CustomOverlayItem::deleteRequested, this, [this](CustomOverlayItem *removedItem) {
        m_overlayItems.removeOne(removedItem);
        removedItem->deleteLater();
        saveOverlays();
        setStatus(tr("已删除界面内容"));
    });
    return item;
}

void MainWindow::setOverlayEditing(bool editing)
{
    for (CustomOverlayItem *item : m_overlayItems) {
        item->setEditing(editing);
    }
    setStatus(editing ? tr("布局编辑已开启：拖动内容，右键可调整格式") : tr("布局编辑已关闭"));
}

void MainWindow::loadHotkeys()
{
    QSettings settings;
    m_clickHotkey = QKeySequence::fromString(
        settings.value(QStringLiteral("hotkeys/click"), QStringLiteral("F6")).toString(),
        QKeySequence::PortableText);
    m_recordHotkey = QKeySequence::fromString(
        settings.value(QStringLiteral("hotkeys/record"), QStringLiteral("F7")).toString(),
        QKeySequence::PortableText);
    m_playbackHotkey = QKeySequence::fromString(
        settings.value(QStringLiteral("hotkeys/playback"), QStringLiteral("F8")).toString(),
        QKeySequence::PortableText);
    m_clickHotkeyEdit->setKeySequence(m_clickHotkey);
    m_recordHotkeyEdit->setKeySequence(m_recordHotkey);
    m_playbackHotkeyEdit->setKeySequence(m_playbackHotkey);
}

bool MainWindow::registerGlobalHotkeys()
{
    unregisterGlobalHotkeys();
    const HWND handle = reinterpret_cast<HWND>(winId());
    const auto registerOne = [handle](int id, const QKeySequence &sequence) {
        UINT modifiers = 0;
        UINT key = 0;
        return hotkeyToNative(sequence, modifiers, key)
            && RegisterHotKey(handle, id, modifiers, key) != FALSE;
    };

    if (!registerOne(HotkeyToggleClick, m_clickHotkey)
        || !registerOne(HotkeyToggleRecord, m_recordHotkey)
        || !registerOne(HotkeyTogglePlayback, m_playbackHotkey)) {
        unregisterGlobalHotkeys();
        return false;
    }
    return true;
}

void MainWindow::unregisterGlobalHotkeys()
{
    const HWND handle = reinterpret_cast<HWND>(winId());
    UnregisterHotKey(handle, HotkeyToggleClick);
    UnregisterHotKey(handle, HotkeyToggleRecord);
    UnregisterHotKey(handle, HotkeyTogglePlayback);
}

void MainWindow::applyHotkeys()
{
    const QKeySequence click = m_clickHotkeyEdit->keySequence();
    const QKeySequence record = m_recordHotkeyEdit->keySequence();
    const QKeySequence playback = m_playbackHotkeyEdit->keySequence();
    const QKeySequence candidates[] = {click, record, playback};

    for (const QKeySequence &sequence : candidates) {
        UINT modifiers = 0;
        UINT key = 0;
        if (!hotkeyToNative(sequence, modifiers, key)) {
            QMessageBox::warning(this, tr("快捷键无效"), tr("请为每项设置一个受支持的单组快捷键。"));
            return;
        }
        const bool functionKey = key >= VK_F1 && key <= VK_F24;
        if ((modifiers & ~MOD_NOREPEAT) == 0 && !functionKey) {
            QMessageBox::warning(this, tr("快捷键无效"), tr("字母、数字和普通按键需要搭配 Ctrl、Alt、Shift 或 Win。"));
            return;
        }
    }
    if (click == record || click == playback || record == playback) {
        QMessageBox::warning(this, tr("快捷键冲突"), tr("三个功能不能使用相同的快捷键。"));
        return;
    }

    const QKeySequence oldClick = m_clickHotkey;
    const QKeySequence oldRecord = m_recordHotkey;
    const QKeySequence oldPlayback = m_playbackHotkey;
    m_clickHotkey = click;
    m_recordHotkey = record;
    m_playbackHotkey = playback;

    if (!registerGlobalHotkeys()) {
        m_clickHotkey = oldClick;
        m_recordHotkey = oldRecord;
        m_playbackHotkey = oldPlayback;
        registerGlobalHotkeys();
        m_clickHotkeyEdit->setKeySequence(oldClick);
        m_recordHotkeyEdit->setKeySequence(oldRecord);
        m_playbackHotkeyEdit->setKeySequence(oldPlayback);
        QMessageBox::warning(this, tr("注册失败"), tr("快捷键可能已被其他程序占用，原设置已恢复。"));
        return;
    }

    QSettings settings;
    settings.setValue(QStringLiteral("hotkeys/click"), click.toString(QKeySequence::PortableText));
    settings.setValue(QStringLiteral("hotkeys/record"), record.toString(QKeySequence::PortableText));
    settings.setValue(QStringLiteral("hotkeys/playback"), playback.toString(QKeySequence::PortableText));
    updateHotkeyLabels();
    setStatus(tr("快捷键已应用"));
}

void MainWindow::resetHotkeys()
{
    m_clickHotkeyEdit->setKeySequence(QKeySequence(Qt::Key_F6));
    m_recordHotkeyEdit->setKeySequence(QKeySequence(Qt::Key_F7));
    m_playbackHotkeyEdit->setKeySequence(QKeySequence(Qt::Key_F8));
    applyHotkeys();
}

void MainWindow::updateHotkeyLabels()
{
    m_clickHotkeyLabel->setText(m_clickHotkey.toString(QKeySequence::NativeText));
    m_recordHotkeyLabel->setText(m_recordHotkey.toString(QKeySequence::NativeText));
    m_playbackHotkeyLabel->setText(m_playbackHotkey.toString(QKeySequence::NativeText));
    m_clickButton->setToolTip(tr("全局快捷键：%1").arg(m_clickHotkeyLabel->text()));
    m_recordButton->setToolTip(tr("全局快捷键：%1").arg(m_recordHotkeyLabel->text()));
    m_playButton->setToolTip(tr("全局快捷键：%1").arg(m_playbackHotkeyLabel->text()));
}

bool MainWindow::hotkeyToNative(const QKeySequence &sequence, UINT &modifiers, UINT &key)
{
    if (sequence.isEmpty() || sequence.count() != 1)
        return false;

    const QKeyCombination combination = sequence[0];
    const Qt::KeyboardModifiers qtModifiers = combination.keyboardModifiers();
    const int qtKey = combination.key();
    modifiers = MOD_NOREPEAT;
    if (qtModifiers.testFlag(Qt::ControlModifier)) modifiers |= MOD_CONTROL;
    if (qtModifiers.testFlag(Qt::AltModifier)) modifiers |= MOD_ALT;
    if (qtModifiers.testFlag(Qt::ShiftModifier)) modifiers |= MOD_SHIFT;
    if (qtModifiers.testFlag(Qt::MetaModifier)) modifiers |= MOD_WIN;

    if (qtKey >= Qt::Key_F1 && qtKey <= Qt::Key_F24) {
        key = VK_F1 + static_cast<UINT>(qtKey - Qt::Key_F1);
        return true;
    }
    if ((qtKey >= Qt::Key_0 && qtKey <= Qt::Key_9)
        || (qtKey >= Qt::Key_A && qtKey <= Qt::Key_Z)) {
        key = static_cast<UINT>(qtKey);
        return true;
    }

    switch (qtKey) {
    case Qt::Key_Escape: key = VK_ESCAPE; return true;
    case Qt::Key_Tab: key = VK_TAB; return true;
    case Qt::Key_Backspace: key = VK_BACK; return true;
    case Qt::Key_Return: key = VK_RETURN; return true;
    case Qt::Key_Enter: key = VK_RETURN; return true;
    case Qt::Key_Insert: key = VK_INSERT; return true;
    case Qt::Key_Delete: key = VK_DELETE; return true;
    case Qt::Key_Home: key = VK_HOME; return true;
    case Qt::Key_End: key = VK_END; return true;
    case Qt::Key_Left: key = VK_LEFT; return true;
    case Qt::Key_Up: key = VK_UP; return true;
    case Qt::Key_Right: key = VK_RIGHT; return true;
    case Qt::Key_Down: key = VK_DOWN; return true;
    case Qt::Key_PageUp: key = VK_PRIOR; return true;
    case Qt::Key_PageDown: key = VK_NEXT; return true;
    case Qt::Key_Space: key = VK_SPACE; return true;
    case Qt::Key_Pause: key = VK_PAUSE; return true;
    case Qt::Key_Print: key = VK_SNAPSHOT; return true;
    case Qt::Key_CapsLock: key = VK_CAPITAL; return true;
    case Qt::Key_NumLock: key = VK_NUMLOCK; return true;
    case Qt::Key_ScrollLock: key = VK_SCROLL; return true;
    default: break;
    }

    if (qtKey >= 0x20 && qtKey <= 0x7e) {
        const SHORT translated = VkKeyScanW(static_cast<wchar_t>(qtKey));
        if (translated != -1) {
            key = LOBYTE(translated);
            const BYTE requiredModifiers = HIBYTE(translated);
            if ((requiredModifiers & 1) != 0) modifiers |= MOD_SHIFT;
            if ((requiredModifiers & 2) != 0) modifiers |= MOD_CONTROL;
            if ((requiredModifiers & 4) != 0) modifiers |= MOD_ALT;
            return true;
        }
    }
    return false;
}

bool MainWindow::nativeEvent(const QByteArray &, void *message, qintptr *result)
{
    if (!message)
        return false;

    const auto *nativeMessage = static_cast<const MSG *>(message);
    if (nativeMessage->message != WM_HOTKEY)
        return false;

    switch (static_cast<int>(nativeMessage->wParam)) {
    case HotkeyToggleClick: toggleClicking(); break;
    case HotkeyToggleRecord: toggleRecording(); break;
    case HotkeyTogglePlayback: togglePlayback(); break;
    default: return false;
    }
    if (result)
        *result = 0;
    return true;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveClickPositions();
    saveOverlays();
    m_controller.stopClicking();
    m_controller.stopRecording();
    m_controller.stopPlayback();
    QMainWindow::closeEvent(event);
}

void MainWindow::updateClickConfiguration()
{
    ClickButton button = ClickButton::Left;
    if (m_buttonCombo->currentIndex() == 1)
        button = ClickButton::Right;
    else if (m_buttonCombo->currentIndex() == 2)
        button = ClickButton::Middle;

    const int clickLimit = m_clickModeCombo->currentIndex() == 0 ? 0 : m_clickCountSpin->value();
    m_controller.configureClicker(button, m_intervalSpin->value(), clickLimit,
                                  m_fixedPositionCheck->isChecked(), clickPositions());
}

void MainWindow::toggleClicking()
{
    if (m_controller.isClicking()) {
        m_controller.stopClicking();
        return;
    }
    if (m_fixedPositionCheck->isChecked() && m_positionList->count() == 0) {
        QMessageBox::warning(this, tr("缺少点位"), tr("请拖动准星至少添加一个点击位置。"));
        return;
    }
    updateClickConfiguration();
    m_controller.startClicking();
}

void MainWindow::toggleRecording()
{
    if (m_controller.isRecording())
        m_controller.stopRecording();
    else
        m_controller.startRecording();
}

void MainWindow::togglePlayback()
{
    if (m_controller.isPlaying())
        m_controller.stopPlayback();
    else
        m_controller.startPlayback(m_speedSpin->value(),
                                   m_repeatModeCombo->currentIndex() == 1 ? 0 : m_repeatSpin->value());
}

void MainWindow::updateControls()
{
    if (!m_buttonCombo || !m_intervalSpin || !m_clickModeCombo || !m_clickCountSpin
        || !m_fixedPositionCheck || !m_positionList || !m_xSpin || !m_ySpin
        || !m_positionPicker || !m_removePositionButton || !m_movePositionUpButton
        || !m_movePositionDownButton || !m_clickButton || !m_recordButton || !m_playButton
        || !m_clearButton || !m_speedSpin || !m_repeatModeCombo || !m_repeatSpin
        || !m_clickHotkeyEdit || !m_recordHotkeyEdit || !m_playbackHotkeyEdit
        || !m_applyHotkeysButton || !m_addTextButton || !m_addImageButton
        || !m_editOverlayButton) {
        return;
    }

    const bool clicking = m_controller.isClicking();
    const bool recording = m_controller.isRecording();
    const bool playing = m_controller.isPlaying();
    const bool idle = !clicking && !recording && !playing;
    const bool hasPositions = m_positionList->count() > 0;
    if (!hasPositions && m_fixedPositionCheck->isChecked()) {
        const QSignalBlocker blocker(m_fixedPositionCheck);
        m_fixedPositionCheck->setChecked(false);
    }
    const bool positionEnabled = idle && m_fixedPositionCheck->isChecked();
    const int selectedPosition = m_positionList->currentRow();
    const bool hasSelectedPosition = selectedPosition >= 0;

    if (!idle && m_editOverlayButton->isChecked())
        m_editOverlayButton->setChecked(false);

    m_buttonCombo->setEnabled(idle);
    m_intervalSpin->setEnabled(idle);
    m_clickModeCombo->setEnabled(idle);
    m_clickCountSpin->setEnabled(idle && m_clickModeCombo->currentIndex() == 1);
    m_fixedPositionCheck->setEnabled(idle && hasPositions);
    m_positionList->setEnabled(positionEnabled);
    m_xSpin->setEnabled(positionEnabled && hasSelectedPosition);
    m_ySpin->setEnabled(positionEnabled && hasSelectedPosition);
    m_positionPicker->setEnabled(idle);
    m_removePositionButton->setEnabled(positionEnabled && hasSelectedPosition);
    m_movePositionUpButton->setEnabled(positionEnabled && selectedPosition > 0);
    m_movePositionDownButton->setEnabled(positionEnabled && hasSelectedPosition
                                         && selectedPosition < m_positionList->count() - 1);
    m_clickButton->setEnabled(!recording && !playing);

    m_recordButton->setEnabled(!clicking && !playing);
    m_playButton->setEnabled(!clicking && !recording
                             && (playing || m_controller.recordedEventCount() > 0));
    m_clearButton->setEnabled(idle && m_controller.recordedEventCount() > 0);
    m_speedSpin->setEnabled(idle);
    m_repeatModeCombo->setEnabled(idle);
    m_repeatSpin->setEnabled(idle && m_repeatModeCombo->currentIndex() == 0);
    m_clickHotkeyEdit->setEnabled(idle);
    m_recordHotkeyEdit->setEnabled(idle);
    m_playbackHotkeyEdit->setEnabled(idle);
    m_applyHotkeysButton->setEnabled(idle);
    m_addTextButton->setEnabled(idle);
    m_addImageButton->setEnabled(idle);
    m_editOverlayButton->setEnabled(idle);
}

void MainWindow::setStatus(const QString &text)
{
    m_statusLabel->setText(text);
}
