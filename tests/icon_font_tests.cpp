#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRawFont>
#include <QRegularExpression>
#include <QtTest>

namespace {
// The text with its \u{...} and \uXXXX escapes replaced by what they stand for.
QString unescaped(const QString &text)
{
    static const QRegularExpression escape(QStringLiteral(R"(\\u\{([0-9A-Fa-f]+)\}|\\u([0-9A-Fa-f]{4}))"));
    QString result;
    qsizetype last = 0;
    QRegularExpressionMatchIterator matches = escape.globalMatch(text);
    while (matches.hasNext()) {
        const QRegularExpressionMatch match = matches.next();
        result += text.mid(last, match.capturedStart() - last);
        if (match.hasCaptured(1)) {
            const char32_t codepoint = match.captured(1).toUInt(nullptr, 16);
            result += QString::fromUcs4(&codepoint, 1);
        } else {
            result += QChar(char16_t(match.captured(2).toUShort(nullptr, 16)));
        }
        last = match.capturedEnd();
    }
    return result + text.mid(last);
}

bool isPrivateUse(char32_t codepoint)
{
    return (codepoint >= 0xE000 && codepoint <= 0xF8FF) || codepoint >= 0xF0000;
}
} // namespace

class IconFontTests : public QObject {
    Q_OBJECT

private slots:
    void everyShellIconIsInTheShippedFont();
};

void IconFontTests::everyShellIconIsInTheShippedFont()
{
    const QRawFont font(QStringLiteral(ICON_FONT_FILE), 16);
    QVERIFY(font.isValid());

    QStringList files{QStringLiteral(SHELL_SOURCE_DIR "/shell.qml"), QStringLiteral(SHELL_SOURCE_DIR "/DynamicIslandWindow.qml")};
    QDirIterator qml(QStringLiteral(SHELL_SOURCE_DIR "/qml"), {QStringLiteral("*.qml"), QStringLiteral("*.js")},
                     QDir::Files, QDirIterator::Subdirectories);
    while (qml.hasNext())
        files << qml.next();

    int icons = 0;
    QStringList missing;
    for (const QString &path : files) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString text = unescaped(QString::fromUtf8(file.readAll()));
        for (const char32_t codepoint : text.toUcs4()) {
            if (!isPrivateUse(codepoint))
                continue;
            ++icons;
            if (!font.supportsCharacter(codepoint))
                missing << QStringLiteral("U+%1 in %2").arg(uint(codepoint), 0, 16).arg(QFileInfo(path).fileName());
        }
    }
    QVERIFY(icons > 0);
    QVERIFY2(missing.isEmpty(), qPrintable(missing.join(QStringLiteral(", "))));
}

QTEST_MAIN(IconFontTests)

#include "icon_font_tests.moc"
