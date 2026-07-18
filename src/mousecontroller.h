#pragma once

#include <QObject>
#include <QPoint>
#include <QString>
#include <QTimer>
#include <QVector>

#include <windows.h>

enum class ClickButton
{
    Left,
    Right,
    Middle
};

struct RecordedMouseEvent
{
    enum class Type
    {
        Move,
        LeftDown,
        LeftUp,
        RightDown,
        RightUp,
        MiddleDown,
        MiddleUp,
        Wheel
    };

    Type type = Type::Move;
    QPoint position;
    int wheelDelta = 0;
    int delayMs = 0;
};

class MouseController final : public QObject
{
    Q_OBJECT

public:
    explicit MouseController(QObject *parent = nullptr);
    ~MouseController() override;

    void configureClicker(ClickButton button, int intervalMs, int clickLimit,
                          bool fixedPosition, const QVector<QPoint> &positions);
    void startClicking();
    void stopClicking();
    [[nodiscard]] bool isClicking() const;

    bool startRecording();
    void stopRecording();
    [[nodiscard]] bool isRecording() const;
    [[nodiscard]] int recordedEventCount() const;
    void clearRecording();

    void startPlayback(double speed, int repeatCount);
    void stopPlayback();
    [[nodiscard]] bool isPlaying() const;

signals:
    void clickingChanged(bool active);
    void clickProgress(int completed, int limit);
    void recordingChanged(bool active);
    void recordingCountChanged(int count);
    void playbackChanged(bool active);
    void playbackProgress(int currentRepeat, int totalRepeats);
    void errorOccurred(const QString &message);

private:
    static LRESULT CALLBACK mouseHookProc(int code, WPARAM message, LPARAM data);
    void recordHookEvent(WPARAM message, const MSLLHOOKSTRUCT &data);
    void performClick();
    void playNextEvent();
    void injectRecordedEvent(const RecordedMouseEvent &event);
    void scheduleNextPlaybackEvent();
    static bool sendMouseInput(DWORD flags, DWORD mouseData = 0);

    QTimer m_clickTimer;
    QTimer m_playbackTimer;
    ClickButton m_button = ClickButton::Left;
    int m_clickLimit = 0;
    int m_clickCount = 0;
    bool m_fixedPosition = false;
    QVector<QPoint> m_clickPositions;
    int m_clickPositionIndex = 0;

    HHOOK m_mouseHook = nullptr;
    bool m_recording = false;
    qint64 m_lastRecordTime = 0;
    QPoint m_lastRecordedMove;
    QVector<RecordedMouseEvent> m_events;

    bool m_playing = false;
    int m_playbackIndex = 0;
    int m_playbackRepeat = 0;
    int m_playbackRepeatCount = 1;
    double m_playbackSpeed = 1.0;

    static MouseController *s_recordingInstance;
};
