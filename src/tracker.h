#ifndef TRACKER_H
#define TRACKER_H

#include <QNetworkAccessManager>
#include <QObject>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QVariantList>

class Tracker : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int dailyGoal READ dailyGoal WRITE setDailyGoal NOTIFY settingsChanged)
    Q_PROPERTY(QString leetcodeHandle READ leetcodeHandle WRITE setLeetcodeHandle NOTIFY settingsChanged)
    Q_PROPERTY(QString codeforcesHandle READ codeforcesHandle WRITE setCodeforcesHandle NOTIFY settingsChanged)
    Q_PROPERTY(QString codechefHandle READ codechefHandle WRITE setCodechefHandle NOTIFY settingsChanged)
    Q_PROPERTY(QString atcoderHandle READ atcoderHandle WRITE setAtcoderHandle NOTIFY settingsChanged)
    Q_PROPERTY(QString reminderTime READ reminderTime WRITE setReminderTime NOTIFY settingsChanged)
    Q_PROPERTY(bool reminderEnabled READ reminderEnabled WRITE setReminderEnabled NOTIFY settingsChanged)

    Q_PROPERTY(int leetcodeToday READ leetcodeToday NOTIFY countsChanged)
    Q_PROPERTY(int codeforcesToday READ codeforcesToday NOTIFY countsChanged)
    Q_PROPERTY(int atcoderToday READ atcoderToday NOTIFY countsChanged)
    Q_PROPERTY(int manualToday READ manualToday NOTIFY countsChanged)
    Q_PROPERTY(int todayTotal READ todayTotal NOTIFY countsChanged)
    Q_PROPERTY(int leetcodeTotal READ leetcodeTotal NOTIFY countsChanged)
    Q_PROPERTY(bool goalMet READ goalMet NOTIFY countsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString codechefInfo READ codechefInfo NOTIFY codechefInfoChanged)
    Q_PROPERTY(QString historyText READ historyText NOTIFY historyChanged)
    Q_PROPERTY(QVariantList manualEntries READ manualEntries NOTIFY countsChanged)

public:
    explicit Tracker(QObject *parent = nullptr);

    int dailyGoal() const { return m_dailyGoal; }
    void setDailyGoal(int goal);
    QString leetcodeHandle() const { return m_leetcodeHandle; }
    void setLeetcodeHandle(const QString &handle);
    QString codeforcesHandle() const { return m_codeforcesHandle; }
    void setCodeforcesHandle(const QString &handle);
    QString codechefHandle() const { return m_codechefHandle; }
    void setCodechefHandle(const QString &handle);
    QString atcoderHandle() const { return m_atcoderHandle; }
    void setAtcoderHandle(const QString &handle);
    QString reminderTime() const { return m_reminderTime; }
    void setReminderTime(const QString &time);
    bool reminderEnabled() const { return m_reminderEnabled; }
    void setReminderEnabled(bool enabled);

    int leetcodeToday() const { return m_leetcodeToday; }
    int codeforcesToday() const { return m_codeforcesToday; }
    int atcoderToday() const { return m_atcoderToday; }
    int manualToday() const;
    int todayTotal() const;
    int leetcodeTotal() const { return m_leetcodeTotal; }
    bool goalMet() const { return todayTotal() >= m_dailyGoal && m_dailyGoal > 0; }
    bool busy() const { return m_busyCount > 0; }
    QString statusText() const { return m_statusText; }
    QString codechefInfo() const { return m_codechefInfo; }
    QString historyText() const;
    QVariantList manualEntries() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void addManual(const QString &title, const QString &platform);
    Q_INVOKABLE void removeManual(int index);
    Q_INVOKABLE void testReminder();

Q_SIGNALS:
    void settingsChanged();
    void countsChanged();
    void busyChanged();
    void statusTextChanged();
    void codechefInfoChanged();
    void historyChanged();
    void reminderDue(int solved, int goal);

private:
    void fetchCodeforces();
    void fetchLeetCode();
    void fetchAtCoder();
    void fetchCodeChef();
    void checkReminder();
    void notify(const QString &title, const QString &body);
    void setStatus(const QString &text);
    void requestFinished();
    void rolloverDayIfNeeded();
    void loadManualToday();
    void saveManualToday();

    QNetworkAccessManager *m_nam = nullptr;
    QSettings m_settings;
    QTimer m_reminderTimer;
    QSystemTrayIcon *m_tray = nullptr;

    int m_dailyGoal = 5;
    QString m_leetcodeHandle = QStringLiteral("dudpatil07");
    QString m_codeforcesHandle = QStringLiteral("dudpatil07");
    QString m_codechefHandle = QStringLiteral("dudfarms");
    QString m_atcoderHandle = QStringLiteral("dudpatil07");
    QString m_reminderTime = QStringLiteral("21:00");
    bool m_reminderEnabled = true;

    int m_leetcodeToday = 0;
    int m_codeforcesToday = 0;
    int m_atcoderToday = 0;
    int m_leetcodeTotal = 0;
    int m_busyCount = 0;

    QString m_statusText = tr("Not synced yet");
    QString m_codechefInfo = tr("not synced");
    QString m_currentDay; // yyyy-MM-dd the counters belong to
    QVariantList m_manual; // today's entries: {title, platform, time}
};

#endif // TRACKER_H
