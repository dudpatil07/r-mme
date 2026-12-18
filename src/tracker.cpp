#include "tracker.h"

#include <QDateTime>
#include <algorithm>
#include <QJsonArray>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QUrlQuery>

namespace {
QString todayKey()
{
    return QDate::currentDate().toString(Qt::ISODate);
}
qint64 todayStartEpoch()
{
    return QDateTime(QDate::currentDate(), QTime(0, 0)).toSecsSinceEpoch();
}
bool validHandle(const QString &h)
{
    for (const QChar c : h) {
        if (!c.isLetterOrNumber() && c != '_' && c != '-') {
            return false;
        }
    }
    return !h.isEmpty();
}
QJsonObject parseObject(const QByteArray &data, bool *ok)
{
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (!doc.isObject()) {
        *ok = false;
        return {};
    }
    *ok = true;
    return doc.object();
}
} // namespace

Tracker::Tracker(QObject *parent)
    : QObject(parent)
    , m_settings(QStringLiteral("dudpatil07"), QStringLiteral("r-mme"))
    , m_nam(new QNetworkAccessManager(this))
{
    m_dailyGoal = m_settings.value(QStringLiteral("dailyGoal"), 5).toInt();
    m_leetcodeHandle = m_settings.value(QStringLiteral("leetcodeHandle"), m_leetcodeHandle).toString();
    m_codeforcesHandle = m_settings.value(QStringLiteral("codeforcesHandle"), m_codeforcesHandle).toString();
    m_codechefHandle = m_settings.value(QStringLiteral("codechefHandle"), m_codechefHandle).toString();
    m_atcoderHandle = m_settings.value(QStringLiteral("atcoderHandle"), m_atcoderHandle).toString();
    m_reminderTime = m_settings.value(QStringLiteral("reminderTime"), m_reminderTime).toString();
    m_reminderEnabled = m_settings.value(QStringLiteral("reminderEnabled"), true).toBool();

    m_currentDay = todayKey();
    loadManualToday();

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_tray = new QSystemTrayIcon(QIcon::fromTheme(QStringLiteral("view-task-symbolic")), this);
        m_tray->setToolTip(tr("R-mme - daily DSA goal"));
        m_tray->show();
    }

    m_reminderTimer.setInterval(30 * 1000);
    connect(&m_reminderTimer, &QTimer::timeout, this, &Tracker::checkReminder);
    m_reminderTimer.start();

    QTimer::singleShot(600, this, &Tracker::refresh);
}

void Tracker::setDailyGoal(int goal)
{
    goal = qBound(1, goal, 100);
    if (goal == m_dailyGoal) {
        return;
    }
    m_dailyGoal = goal;
    m_settings.setValue(QStringLiteral("dailyGoal"), goal);
    Q_EMIT settingsChanged();
    Q_EMIT countsChanged();
    checkReminder();
}

void Tracker::setLeetcodeHandle(const QString &handle)
{
    if (handle == m_leetcodeHandle) return;
    m_leetcodeHandle = handle.trimmed();
    m_settings.setValue(QStringLiteral("leetcodeHandle"), m_leetcodeHandle);
    Q_EMIT settingsChanged();
}
void Tracker::setCodeforcesHandle(const QString &handle)
{
    if (handle == m_codeforcesHandle) return;
    m_codeforcesHandle = handle.trimmed();
    m_settings.setValue(QStringLiteral("codeforcesHandle"), m_codeforcesHandle);
    Q_EMIT settingsChanged();
}
void Tracker::setCodechefHandle(const QString &handle)
{
    if (handle == m_codechefHandle) return;
    m_codechefHandle = handle.trimmed();
    m_settings.setValue(QStringLiteral("codechefHandle"), m_codechefHandle);
    Q_EMIT settingsChanged();
}
void Tracker::setAtcoderHandle(const QString &handle)
{
    if (handle == m_atcoderHandle) return;
    m_atcoderHandle = handle.trimmed();
    m_settings.setValue(QStringLiteral("atcoderHandle"), m_atcoderHandle);
    Q_EMIT settingsChanged();
}
void Tracker::setReminderTime(const QString &time)
{
    const QString trimmed = time.trimmed();
    if (trimmed == m_reminderTime || QTime::fromString(trimmed, QStringLiteral("HH:mm")).isNull()) {
        return;
    }
    m_reminderTime = trimmed;
    m_settings.setValue(QStringLiteral("reminderTime"), trimmed);
    Q_EMIT settingsChanged();
}
void Tracker::setReminderEnabled(bool enabled)
{
    if (enabled == m_reminderEnabled) return;
    m_reminderEnabled = enabled;
    m_settings.setValue(QStringLiteral("reminderEnabled"), enabled);
    Q_EMIT settingsChanged();
}

int Tracker::manualToday() const
{
    return m_manual.size();
}

int Tracker::todayTotal() const
{
    return m_leetcodeToday + m_codeforcesToday + m_atcoderToday + m_manual.size();
}

QString Tracker::historyText() const
{
    const QStringList keys = m_settings.allKeys();
    QStringList lines;
    for (const QString &key : keys) {
        if (key.startsWith(QStringLiteral("history/"))) {
            lines.append(QStringLiteral("%1: %2 solved")
                             .arg(key.mid(8), QString::number(m_settings.value(key).toInt())));
        }
    }
    std::sort(lines.begin(), lines.end(), [](const QString &a, const QString &b) { return a > b; });
    if (lines.size() > 14) {
        lines = lines.mid(0, 14);
    }
    return lines.isEmpty() ? tr("No past days recorded yet. Finish a day and it will show up here.")
                           : lines.join(QLatin1Char('\n'));
}

QVariantList Tracker::manualEntries() const
{
    return m_manual;
}

void Tracker::setStatus(const QString &text)
{
    m_statusText = text;
    Q_EMIT statusTextChanged();
}

void Tracker::requestFinished()
{
    if (--m_busyCount <= 0) {
        m_busyCount = 0;
        Q_EMIT busyChanged();
        setStatus(tr("Synced %1 - LC %2 - CF %3 - AtCoder %4 - Manual %5")
                      .arg(QTime::currentTime().toString(QStringLiteral("HH:mm")),
                           QString::number(m_leetcodeToday),
                           QString::number(m_codeforcesToday),
                           QString::number(m_atcoderToday),
                           QString::number(m_manual.size())));
        checkReminder();
    }
}

void Tracker::refresh()
{
    rolloverDayIfNeeded();
    if (m_leetcodeToday > 0 || m_codeforcesToday > 0 || m_atcoderToday > 0) {
        // keep showing last counts until fresh replies arrive
    }
    fetchLeetCode();
    fetchCodeforces();
    fetchAtCoder();
    fetchCodeChef();
}

void Tracker::fetchCodeforces()
{
    if (!validHandle(m_codeforcesHandle)) {
        m_codeforcesToday = 0;
        Q_EMIT countsChanged();
        return;
    }
    QUrl url(QStringLiteral("https://codeforces.com/api/user.status"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("handle"), m_codeforcesHandle);
    q.addQueryItem(QStringLiteral("from"), QStringLiteral("1"));
    q.addQueryItem(QStringLiteral("count"), QStringLiteral("500"));
    url.setQuery(q);
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("r-mme/0.1"));
    ++m_busyCount;
    Q_EMIT busyChanged();
    QNetworkReply *reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        bool ok = false;
        const QJsonObject root = parseObject(reply->readAll(), &ok);
        if (!ok || root.value(QStringLiteral("status")).toString() != QStringLiteral("OK")) {
            setStatus(tr("Codeforces: could not sync (check handle/network)"));
            requestFinished();
            return;
        }
        QSet<QString> solved;
        const qint64 start = todayStartEpoch();
        for (const QJsonValue &v : root.value(QStringLiteral("result")).toArray()) {
            const QJsonObject s = v.toObject();
            if (s.value(QStringLiteral("verdict")).toString() == QStringLiteral("OK")
                && s.value(QStringLiteral("creationTimeSeconds")).toVariant().toLongLong() >= start) {
                const QJsonObject p = s.value(QStringLiteral("problem")).toObject();
                solved.insert(QStringLiteral("%1:%2")
                                  .arg(QString::number(p.value(QStringLiteral("contestId")).toInt()),
                                       p.value(QStringLiteral("index")).toString()));
            }
        }
        m_codeforcesToday = solved.size();
        Q_EMIT countsChanged();
        requestFinished();
    });
}

void Tracker::fetchLeetCode()
{
    if (!validHandle(m_leetcodeHandle)) {
        m_leetcodeToday = 0;
        Q_EMIT countsChanged();
        return;
    }
    const QString query = QStringLiteral(
                              "query { matchedUser(username: \"%1\") { username submitStats { "
                              "acSubmissionNum { difficulty count } } } "
                              "recentAcSubmissionList(username: \"%1\", limit: 30) { titleSlug timestamp } }")
                              .arg(m_leetcodeHandle);
    QJsonObject body;
    body.insert(QStringLiteral("query"), query);
    QNetworkRequest req(QUrl(QStringLiteral("https://leetcode.com/graphql")));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("User-Agent", "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36");
    req.setRawHeader("Referer", "https://leetcode.com/");
    ++m_busyCount;
    Q_EMIT busyChanged();
    QNetworkReply *reply = m_nam->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        bool ok = false;
        const QJsonObject root = parseObject(reply->readAll(), &ok);
        const QJsonObject data = root.value(QStringLiteral("data")).toObject();
        if (!ok || data.isEmpty()) {
            setStatus(tr("LeetCode: could not sync (check handle/network)"));
            requestFinished();
            return;
        }
        const QJsonObject matched = data.value(QStringLiteral("matchedUser")).toObject();
        const QJsonArray stats = matched.value(QStringLiteral("submitStats")).toObject().value(QStringLiteral("acSubmissionNum")).toArray();
        for (const QJsonValue &v : stats) {
            const QJsonObject d = v.toObject();
            if (d.value(QStringLiteral("difficulty")).toString() == QStringLiteral("All")) {
                m_leetcodeTotal = d.value(QStringLiteral("count")).toInt();
            }
        }
        QSet<QString> solved;
        const qint64 start = todayStartEpoch();
        for (const QJsonValue &v : data.value(QStringLiteral("recentAcSubmissionList")).toArray()) {
            const QJsonObject s = v.toObject();
            if (s.value(QStringLiteral("timestamp")).toString().toLongLong() >= start) {
                solved.insert(s.value(QStringLiteral("titleSlug")).toString());
            }
        }
        m_leetcodeToday = solved.size();
        Q_EMIT countsChanged();
        requestFinished();
    });
}

void Tracker::fetchAtCoder()
{
    if (!validHandle(m_atcoderHandle)) {
        m_atcoderToday = 0;
        Q_EMIT countsChanged();
        return;
    }
    QUrl url(QStringLiteral("https://kenkoooo.com/atcoder/atcoder-api/v3/user/submissions"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("user"), m_atcoderHandle);
    q.addQueryItem(QStringLiteral("from_second"), QString::number(todayStartEpoch() - 3600));
    url.setQuery(q);
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("r-mme/0.1"));
    ++m_busyCount;
    Q_EMIT busyChanged();
    QNetworkReply *reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonParseError parseErr;
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &parseErr);
        bool ok = parseErr.error == QJsonParseError::NoError;
        if (!ok || !doc.isArray()) {
            setStatus(tr("AtCoder: could not sync (check handle/network)"));
            requestFinished();
            return;
        }
        QSet<QString> solved;
        const qint64 start = todayStartEpoch();
        for (const QJsonValue &v : doc.array()) {
            const QJsonObject s = v.toObject();
            if (s.value(QStringLiteral("result")).toString() == QStringLiteral("AC")
                && s.value(QStringLiteral("epoch_second")).toVariant().toLongLong() >= start) {
                solved.insert(s.value(QStringLiteral("problem_id")).toString());
            }
        }
        m_atcoderToday = solved.size();
        Q_EMIT countsChanged();
        requestFinished();
    });
}

void Tracker::fetchCodeChef()
{
    if (!validHandle(m_codechefHandle)) {
        m_codechefInfo = tr("no handle set");
        Q_EMIT codechefInfoChanged();
        return;
    }
    const QUrl url(QStringLiteral("https://competeapi.vercel.app/user/codechef/%1").arg(m_codechefHandle));
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("r-mme/0.1"));
    ++m_busyCount;
    Q_EMIT busyChanged();
    QNetworkReply *reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        bool ok = false;
        const QJsonObject root = parseObject(reply->readAll(), &ok);
        if (!ok || root.contains(QStringLiteral("error"))) {
            m_codechefInfo = tr("could not sync");
        } else {
            m_codechefInfo = tr("%1 - rating %2")
                                 .arg(root.value(QStringLiteral("rating")).toString(),
                                      QString::number(root.value(QStringLiteral("rating_number")).toInt()));
        }
        Q_EMIT codechefInfoChanged();
        requestFinished();
    });
}

void Tracker::addManual(const QString &title, const QString &platform)
{
    rolloverDayIfNeeded();
    QVariantMap entry;
    entry.insert(QStringLiteral("title"), title.trimmed().isEmpty() ? tr("Practice session") : title.trimmed());
    entry.insert(QStringLiteral("platform"), platform.trimmed().isEmpty() ? QStringLiteral("Other") : platform.trimmed());
    entry.insert(QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("HH:mm")));
    m_manual.prepend(entry);
    saveManualToday();
    Q_EMIT countsChanged();
    checkReminder();
}

void Tracker::removeManual(int index)
{
    if (index < 0 || index >= m_manual.size()) {
        return;
    }
    m_manual.removeAt(index);
    saveManualToday();
    Q_EMIT countsChanged();
}

void Tracker::loadManualToday()
{
    const QString raw = m_settings.value(QStringLiteral("manual/%1").arg(m_currentDay)).toString();
    m_manual.clear();
    if (raw.isEmpty()) {
        return;
    }
    QJsonParseError parseErr;
    const QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8(), &parseErr);
    bool ok = parseErr.error == QJsonParseError::NoError;
    if (ok && doc.isArray()) {
        for (const QJsonValue &v : doc.array()) {
            m_manual.append(v.toVariant().toMap());
        }
    }
}

void Tracker::saveManualToday()
{
    QJsonArray arr;
    for (const QVariant &v : m_manual) {
        arr.append(QJsonObject::fromVariantMap(v.toMap()));
    }
    m_settings.setValue(QStringLiteral("manual/%1").arg(m_currentDay),
                        QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
}

void Tracker::rolloverDayIfNeeded()
{
    const QString today = todayKey();
    if (m_currentDay == today) {
        return;
    }
    if (!m_currentDay.isEmpty()) {
        m_settings.setValue(QStringLiteral("history/%1").arg(m_currentDay), todayTotal());
    }
    m_currentDay = today;
    m_leetcodeToday = 0;
    m_codeforcesToday = 0;
    m_atcoderToday = 0;
    loadManualToday();
    Q_EMIT countsChanged();
    Q_EMIT historyChanged();
}

void Tracker::checkReminder()
{
    rolloverDayIfNeeded();
    if (!m_reminderEnabled || goalMet() || m_busyCount > 0) {
        return;
    }
    const QTime at = QTime::fromString(m_reminderTime, QStringLiteral("HH:mm"));
    if (at.isNull() || QTime::currentTime() < at) {
        return;
    }
    const QString notifiedKey = QStringLiteral("notified/%1").arg(m_currentDay);
    if (m_settings.value(notifiedKey).toBool()) {
        return;
    }
    m_settings.setValue(notifiedKey, true);
    const int solved = todayTotal();
    const int remaining = qMax(0, m_dailyGoal - solved);
    notify(tr("R-mme reminder"),
           tr("You solved %1 of %2 today - %3 to go!").arg(solved).arg(m_dailyGoal).arg(remaining));
    Q_EMIT reminderDue(solved, m_dailyGoal);
}

void Tracker::testReminder()
{
    const int solved = todayTotal();
    notify(tr("R-mme reminder (test)"),
           tr("You solved %1 of %2 today - %3 to go!")
               .arg(solved)
               .arg(m_dailyGoal)
               .arg(qMax(0, m_dailyGoal - solved)));
    Q_EMIT reminderDue(solved, m_dailyGoal);
}

void Tracker::notify(const QString &title, const QString &body)
{
    if (m_tray) {
        m_tray->showMessage(title, body, QSystemTrayIcon::Information, 8000);
    }
}
