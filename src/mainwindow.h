#pragma once

#include "customoverlayitem.h"
#include "mousecontroller.h"

#include <QKeySequence>
#include <QMainWindow>

class QCheckBox;
class QCloseEvent;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QKeySequenceEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QToolButton;
class PositionPickerButton;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void buildUi();
    void connectSignals();
    void loadHotkeys();
    bool registerGlobalHotkeys();
    void unregisterGlobalHotkeys();
    void applyHotkeys();
    void resetHotkeys();
    void updateHotkeyLabels();
    static bool hotkeyToNative(const QKeySequence &sequence, UINT &modifiers, UINT &key);
    void loadClickPositions();
    void saveClickPositions() const;
    void addClickPosition(const QPoint &position);
    void removeSelectedPosition();
    void moveSelectedPosition(int offset);
    void updatePositionEditor();
    void updateSelectedPosition();
    [[nodiscard]] QVector<QPoint> clickPositions() const;
    void loadOverlays();
    void saveOverlays() const;
    void addTextOverlay();
    void addImageOverlay();
    CustomOverlayItem *createOverlayItem(CustomOverlayItem::Kind kind, const QString &value,
                                         int tabIndex, const QPoint &position);
    void setOverlayEditing(bool editing);
    void updateClickConfiguration();
    void toggleClicking();
    void toggleRecording();
    void togglePlayback();
    void updateControls();
    void setStatus(const QString &text);

    MouseController m_controller;
    QComboBox *m_buttonCombo = nullptr;
    QSpinBox *m_intervalSpin = nullptr;
    QComboBox *m_clickModeCombo = nullptr;
    QSpinBox *m_clickCountSpin = nullptr;
    QCheckBox *m_fixedPositionCheck = nullptr;
    QListWidget *m_positionList = nullptr;
    QSpinBox *m_xSpin = nullptr;
    QSpinBox *m_ySpin = nullptr;
    PositionPickerButton *m_positionPicker = nullptr;
    QPushButton *m_removePositionButton = nullptr;
    QPushButton *m_movePositionUpButton = nullptr;
    QPushButton *m_movePositionDownButton = nullptr;
    QPushButton *m_clickButton = nullptr;
    QLabel *m_clickProgressLabel = nullptr;

    QLabel *m_recordingCountLabel = nullptr;
    QDoubleSpinBox *m_speedSpin = nullptr;
    QComboBox *m_repeatModeCombo = nullptr;
    QSpinBox *m_repeatSpin = nullptr;
    QPushButton *m_recordButton = nullptr;
    QPushButton *m_playButton = nullptr;
    QPushButton *m_clearButton = nullptr;
    QKeySequenceEdit *m_clickHotkeyEdit = nullptr;
    QKeySequenceEdit *m_recordHotkeyEdit = nullptr;
    QKeySequenceEdit *m_playbackHotkeyEdit = nullptr;
    QLabel *m_clickHotkeyLabel = nullptr;
    QLabel *m_recordHotkeyLabel = nullptr;
    QLabel *m_playbackHotkeyLabel = nullptr;
    QPushButton *m_applyHotkeysButton = nullptr;
    QTabWidget *m_tabs = nullptr;
    QToolButton *m_addTextButton = nullptr;
    QToolButton *m_addImageButton = nullptr;
    QToolButton *m_editOverlayButton = nullptr;
    QLabel *m_statusLabel = nullptr;

    QVector<CustomOverlayItem *> m_overlayItems;

    QKeySequence m_clickHotkey;
    QKeySequence m_recordHotkey;
    QKeySequence m_playbackHotkey;
};
