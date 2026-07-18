#include "mousecontroller.h"

#include <QDateTime>
#include <QtMath>

#include <algorithm>

MouseController *MouseController::s_recordingInstance = nullptr;

MouseController::MouseController(QObject *parent)
    : QObject(parent)
{
    m_clickTimer.setTimerType(Qt::PreciseTimer);
    m_playbackTimer.setSingleShot(true);
    m_playbackTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_clickTimer, &QTimer::timeout, this, &MouseController::performClick);
    connect(&m_playbackTimer, &QTimer::timeout, this, &MouseController::playNextEvent);
}

MouseController::~MouseController()
{
    stopClicking();
    stopPlayback();
    stopRecording();
}

void MouseController::configureClicker(ClickButton button, int intervalMs, int clickLimit,
                                       bool fixedPosition, const QVector<QPoint> &positions)
{
    m_button = button;
    m_clickTimer.setInterval(std::max(1, intervalMs));
    m_clickLimit = std::max(0, clickLimit);
    m_fixedPosition = fixedPosition;
    m_clickPositions = positions;
}

void MouseController::startClicking()
{
    if (m_clickTimer.isActive())
        return;

    stopPlayback();
    stopRecording();
    m_clickCount = 0;
    m_clickPositionIndex = 0;
    m_clickTimer.start();
    emit clickingChanged(true);
}

void MouseController::stopClicking()
{
    if (!m_clickTimer.isActive())
        return;

    m_clickTimer.stop();
    emit clickingChanged(false);
}

bool MouseController::isClicking() const
{
    return m_clickTimer.isActive();
}

bool MouseController::startRecording()
{
    if (m_recording)
        return true;

    stopClicking();
    stopPlayback();
    m_events.clear();
    emit recordingCountChanged(0);

    s_recordingInstance = this;
    m_mouseHook = SetWindowsHookExW(WH_MOUSE_LL, &MouseController::mouseHookProc,
                                    GetModuleHandleW(nullptr), 0);
    if (!m_mouseHook) {
        s_recordingInstance = nullptr;
        emit errorOccurred(tr("无法安装全局鼠标钩子，错误码：%1").arg(GetLastError()));
        return false;
    }

    POINT cursor{};
    GetCursorPos(&cursor);
    m_lastRecordedMove = QPoint(cursor.x, cursor.y);
    m_lastRecordTime = QDateTime::currentMSecsSinceEpoch();
    m_recording = true;
    emit recordingChanged(true);
    return true;
}

void MouseController::stopRecording()
{
    if (!m_recording && !m_mouseHook)
        return;

    m_recording = false;
    if (m_mouseHook) {
        UnhookWindowsHookEx(m_mouseHook);
        m_mouseHook = nullptr;
    }
    if (s_recordingInstance == this)
        s_recordingInstance = nullptr;
    emit recordingChanged(false);
}

bool MouseController::isRecording() const
{
    return m_recording;
}

int MouseController::recordedEventCount() const
{
    return m_events.size();
}

void MouseController::clearRecording()
{
    if (m_recording || m_playing)
        return;

    m_events.clear();
    emit recordingCountChanged(0);
}

void MouseController::startPlayback(double speed, int repeatCount)
{
    if (m_events.isEmpty()) {
        emit errorOccurred(tr("没有可回放的录制内容。"));
        return;
    }

    stopClicking();
    stopRecording();
    stopPlayback();

    m_playbackSpeed = std::clamp(speed, 0.1, 10.0);
    m_playbackRepeatCount = std::max(0, repeatCount);
    m_playbackRepeat = 1;
    m_playbackIndex = 0;
    m_playing = true;
    emit playbackChanged(true);
    emit playbackProgress(m_playbackRepeat, m_playbackRepeatCount);
    scheduleNextPlaybackEvent();
}

void MouseController::stopPlayback()
{
    if (!m_playing)
        return;

    m_playbackTimer.stop();
    m_playing = false;
    emit playbackChanged(false);
}

bool MouseController::isPlaying() const
{
    return m_playing;
}

LRESULT CALLBACK MouseController::mouseHookProc(int code, WPARAM message, LPARAM data)
{
    if (code >= 0 && s_recordingInstance) {
        const auto *hookData = reinterpret_cast<const MSLLHOOKSTRUCT *>(data);
        if ((hookData->flags & LLMHF_INJECTED) == 0)
            s_recordingInstance->recordHookEvent(message, *hookData);
    }
    return CallNextHookEx(nullptr, code, message, data);
}

void MouseController::recordHookEvent(WPARAM message, const MSLLHOOKSTRUCT &data)
{
    if (!m_recording)
        return;

    DWORD targetProcessId = 0;
    const HWND targetWindow = WindowFromPoint(data.pt);
    GetWindowThreadProcessId(targetWindow, &targetProcessId);
    if (targetProcessId == GetCurrentProcessId())
        return;

    RecordedMouseEvent event;
    event.position = QPoint(data.pt.x, data.pt.y);

    switch (message) {
    case WM_MOUSEMOVE:
        if ((event.position - m_lastRecordedMove).manhattanLength() < 3)
            return;
        event.type = RecordedMouseEvent::Type::Move;
        m_lastRecordedMove = event.position;
        break;
    case WM_LBUTTONDOWN: event.type = RecordedMouseEvent::Type::LeftDown; break;
    case WM_LBUTTONUP: event.type = RecordedMouseEvent::Type::LeftUp; break;
    case WM_RBUTTONDOWN: event.type = RecordedMouseEvent::Type::RightDown; break;
    case WM_RBUTTONUP: event.type = RecordedMouseEvent::Type::RightUp; break;
    case WM_MBUTTONDOWN: event.type = RecordedMouseEvent::Type::MiddleDown; break;
    case WM_MBUTTONUP: event.type = RecordedMouseEvent::Type::MiddleUp; break;
    case WM_MOUSEWHEEL:
        event.type = RecordedMouseEvent::Type::Wheel;
        event.wheelDelta = static_cast<short>(HIWORD(data.mouseData));
        break;
    default:
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    event.delayMs = static_cast<int>(std::clamp<qint64>(now - m_lastRecordTime, 0, 60000));
    m_lastRecordTime = now;
    m_events.append(event);
    emit recordingCountChanged(m_events.size());
}

void MouseController::performClick()
{
    if (m_fixedPosition && !m_clickPositions.isEmpty()) {
        const QPoint &position = m_clickPositions.at(m_clickPositionIndex);
        SetCursorPos(position.x(), position.y());
    }

    DWORD downFlag = MOUSEEVENTF_LEFTDOWN;
    DWORD upFlag = MOUSEEVENTF_LEFTUP;
    if (m_button == ClickButton::Right) {
        downFlag = MOUSEEVENTF_RIGHTDOWN;
        upFlag = MOUSEEVENTF_RIGHTUP;
    } else if (m_button == ClickButton::Middle) {
        downFlag = MOUSEEVENTF_MIDDLEDOWN;
        upFlag = MOUSEEVENTF_MIDDLEUP;
    }

    if (!sendMouseInput(downFlag) || !sendMouseInput(upFlag)) {
        stopClicking();
        emit errorOccurred(tr("系统未能发送鼠标输入，错误码：%1").arg(GetLastError()));
        return;
    }

    ++m_clickCount;
    if (m_fixedPosition && !m_clickPositions.isEmpty())
        m_clickPositionIndex = (m_clickPositionIndex + 1) % m_clickPositions.size();
    emit clickProgress(m_clickCount, m_clickLimit);
    if (m_clickLimit > 0 && m_clickCount >= m_clickLimit)
        stopClicking();
}

void MouseController::playNextEvent()
{
    if (!m_playing || m_events.isEmpty())
        return;

    injectRecordedEvent(m_events.at(m_playbackIndex));
    ++m_playbackIndex;
    if (m_playbackIndex >= m_events.size()) {
        if (m_playbackRepeatCount > 0 && m_playbackRepeat >= m_playbackRepeatCount) {
            stopPlayback();
            return;
        }
        ++m_playbackRepeat;
        m_playbackIndex = 0;
        emit playbackProgress(m_playbackRepeat, m_playbackRepeatCount);
    }
    scheduleNextPlaybackEvent();
}

void MouseController::injectRecordedEvent(const RecordedMouseEvent &event)
{
    SetCursorPos(event.position.x(), event.position.y());
    switch (event.type) {
    case RecordedMouseEvent::Type::Move: break;
    case RecordedMouseEvent::Type::LeftDown: sendMouseInput(MOUSEEVENTF_LEFTDOWN); break;
    case RecordedMouseEvent::Type::LeftUp: sendMouseInput(MOUSEEVENTF_LEFTUP); break;
    case RecordedMouseEvent::Type::RightDown: sendMouseInput(MOUSEEVENTF_RIGHTDOWN); break;
    case RecordedMouseEvent::Type::RightUp: sendMouseInput(MOUSEEVENTF_RIGHTUP); break;
    case RecordedMouseEvent::Type::MiddleDown: sendMouseInput(MOUSEEVENTF_MIDDLEDOWN); break;
    case RecordedMouseEvent::Type::MiddleUp: sendMouseInput(MOUSEEVENTF_MIDDLEUP); break;
    case RecordedMouseEvent::Type::Wheel:
        sendMouseInput(MOUSEEVENTF_WHEEL, static_cast<DWORD>(event.wheelDelta));
        break;
    }
}

void MouseController::scheduleNextPlaybackEvent()
{
    if (!m_playing)
        return;

    const int delay = std::max(0, qRound(m_events.at(m_playbackIndex).delayMs / m_playbackSpeed));
    m_playbackTimer.start(delay);
}

bool MouseController::sendMouseInput(DWORD flags, DWORD mouseData)
{
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = flags;
    input.mi.mouseData = mouseData;
    return SendInput(1, &input, sizeof(INPUT)) == 1;
}
