import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ApplicationWindow {
    id: root
    width: 900
    height: 620
    title: i18n("R-mme — Daily DSA Goal")

    property string reminderBanner: ""
    property int currentTab: 0

    Connections {
        target: tracker
        function onReminderDue(solved, goal) {
            root.reminderBanner = i18n("Reminder: you solved %1 of %2 today — keep going!", solved, goal)
        }
    }

    Kirigami.Page {
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: Kirigami.Units.largeSpacing
            spacing: Kirigami.Units.largeSpacing

            Kirigami.Heading {
                Layout.alignment: Qt.AlignHCenter
                text: i18n("Today's Goal")
                level: 1
            }

            Label {
                Layout.alignment: Qt.AlignHCenter
                horizontalAlignment: Text.AlignHCenter
                text: i18n("%1 / %2 solved", tracker.todayTotal, tracker.dailyGoal)
                font.pointSize: Kirigami.Units.headingFontSize * 1.6
            }

            ProgressBar {
                Layout.fillWidth: true
                from: 0
                to: 1
                value: tracker.dailyGoal > 0 ? tracker.todayTotal / tracker.dailyGoal : 0
            }

            Label {
                Layout.alignment: Qt.AlignHCenter
                text: tracker.goalMet
                    ? i18n("Goal met — nice work!")
                    : i18n("%1 to go", Math.max(0, tracker.dailyGoal - tracker.todayTotal))
            }

            Label {
                Layout.fillWidth: true
                visible: root.reminderBanner.length > 0
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: root.reminderBanner
                color: Kirigami.Theme.positiveTextColor
            }

            RowLayout {
                Layout.fillWidth: true
                Button {
                    Layout.fillWidth: true
                    text: i18n("Overview")
                    checkable: true
                    checked: root.currentTab === 0
                    onClicked: root.currentTab = 0
                }
                Button {
                    Layout.fillWidth: true
                    text: i18n("Log CTF / Offline")
                    checkable: true
                    checked: root.currentTab === 1
                    onClicked: root.currentTab = 1
                }
                Button {
                    Layout.fillWidth: true
                    text: i18n("Settings")
                    checkable: true
                    checked: root.currentTab === 2
                    onClicked: root.currentTab = 2
                }
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: root.currentTab

                // ---------- Overview ----------
                ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing

                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            icon.name: "document"
                            text: i18n("Refresh")
                            enabled: !tracker.busy
                            onClicked: tracker.refresh()
                        }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            text: tracker.statusText
                            opacity: 0.8
                        }
                        Text {
                            visible: tracker.busy
                            text: "…"
                        }
                    }

                    Kirigami.Separator { Layout.fillWidth: true }

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("LeetCode"); Layout.preferredWidth: 140 }
                        Label { text: tracker.leetcodeHandle; opacity: 0.7 }
                        Label { text: i18n("· %1 today · %2 total", tracker.leetcodeToday, tracker.leetcodeTotal) }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("Codeforces"); Layout.preferredWidth: 140 }
                        Label { text: tracker.codeforcesHandle; opacity: 0.7 }
                        Label { text: i18n("· %1 today", tracker.codeforcesToday) }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("AtCoder"); Layout.preferredWidth: 140 }
                        Label { text: tracker.atcoderHandle; opacity: 0.7 }
                        Label { text: i18n("· %1 today", tracker.atcoderToday) }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("CodeChef"); Layout.preferredWidth: 140 }
                        Label { text: tracker.codechefHandle; opacity: 0.7 }
                        Label { text: "· " + tracker.codechefInfo }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("Logged (CTF/offline)"); Layout.preferredWidth: 140 }
                        Label { text: i18n("· %1 today", tracker.manualToday) }
                    }

                    Kirigami.Separator { Layout.fillWidth: true }

                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            text: i18n("Manual +1")
                            onClicked: tracker.addManual(i18n("Manual practice"), i18n("Other"))
                        }
                        Button {
                            text: i18n("Manual −1")
                            enabled: tracker.manualToday > 0
                            onClicked: tracker.removeManual(0)
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            Layout.fillWidth: true
                            Layout.maximumWidth: 280
                            wrapMode: Text.Wrap
                            horizontalAlignment: Text.AlignRight
                            text: i18n("Counts for CTF, CodeChef and offline practice")
                            opacity: 0.7
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        topPadding: Kirigami.Units.largeSpacing
                        text: i18n("History")
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: tracker.historyText
                        opacity: 0.85
                    }
                    Item { Layout.fillHeight: true }
                }

                // ---------- Log CTF / offline ----------
                ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing

                    Label {
                        text: i18n("Log a problem solved outside the synced platforms (CTF, CodeChef, offline):")
                        wrapMode: Text.Wrap
                    }
                    TextField {
                        id: logTitle
                        Layout.fillWidth: true
                        placeholderText: i18n("Problem / contest name (optional)")
                    }
                    ComboBox {
                        id: logPlatform
                        Layout.fillWidth: true
                        model: [i18n("CTF"), i18n("CodeChef"), i18n("Other"), i18n("Offline")]
                        currentIndex: 0
                    }
                    Button {
                        text: i18n("Log solved (+1)")
                        onClicked: {
                            tracker.addManual(logTitle.text, logPlatform.currentText)
                            logTitle.text = ""
                        }
                    }

                    Kirigami.Separator { Layout.fillWidth: true }

                    Label { text: i18n("Logged today (%1)", tracker.manualToday) }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: tracker.manualEntries
                        delegate: RowLayout {
                            required property var modelData
                            required property int index
                            width: ListView.view.width
                            spacing: Kirigami.Units.smallSpacing
                            Label { text: modelData.time ?? "" }
                            Label { text: modelData.platform ?? ""; opacity: 0.8 }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.title ?? ""
                                elide: Text.ElideRight
                            }
                            Button {
                                text: i18n("Remove")
                                flat: true
                                onClicked: tracker.removeManual(index)
                            }
                        }
                    }
                }

                // ---------- Settings ----------
                ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("Daily goal (questions)"); Layout.preferredWidth: 170 }
                        SpinBox {
                            from: 1
                            to: 100
                            value: tracker.dailyGoal
                            onValueModified: tracker.dailyGoal = value
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("Reminder time (HH:mm)"); Layout.preferredWidth: 170 }
                        TextField {
                            text: tracker.reminderTime
                            onEditingFinished: tracker.reminderTime = text
                        }
                    }
                    CheckBox {
                        text: i18n("Remind me if the goal is incomplete after that time")
                        checked: tracker.reminderEnabled
                        onToggled: tracker.reminderEnabled = checked
                    }
                    Button {
                        text: i18n("Send test reminder")
                        onClicked: tracker.testReminder()
                    }

                    Kirigami.Separator { Layout.fillWidth: true }

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("LeetCode handle"); Layout.preferredWidth: 170 }
                        TextField {
                            Layout.fillWidth: true
                            text: tracker.leetcodeHandle
                            onEditingFinished: tracker.leetcodeHandle = text
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("Codeforces handle"); Layout.preferredWidth: 170 }
                        TextField {
                            Layout.fillWidth: true
                            text: tracker.codeforcesHandle
                            onEditingFinished: tracker.codeforcesHandle = text
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("AtCoder handle"); Layout.preferredWidth: 170 }
                        TextField {
                            Layout.fillWidth: true
                            text: tracker.atcoderHandle
                            onEditingFinished: tracker.atcoderHandle = text
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: i18n("CodeChef handle"); Layout.preferredWidth: 170 }
                        TextField {
                            Layout.fillWidth: true
                            text: tracker.codechefHandle
                            onEditingFinished: tracker.codechefHandle = text
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        opacity: 0.8
                        text: i18n("LeetCode, Codeforces and AtCoder are synced automatically. CodeChef has no public daily-solved API, so its rating is shown and its solves can be logged manually.")
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
}
