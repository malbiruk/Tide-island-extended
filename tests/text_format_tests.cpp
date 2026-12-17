#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QtTest>

// A Text or Label without textFormat draws text that looks like HTML as HTML, and fetches its
// <img src="http://...">. So each one whose text is more than our own literals must say its format.

// Before the patterns below, whose quotes moc stumbles over.
class TextFormatTests : public QObject {
    Q_OBJECT

private slots:
    void findsTextsWithoutFormat_data();
    void findsTextsWithoutFormat();
    void everyTextFromOutsideIsPlain();
};

namespace {
// The source with comments, regular expressions and the insides of strings blanked, so that every
// position stays the same.
QString blanked(QString source)
{
    static const QRegularExpression token(
        QStringLiteral(R"(//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|`(?:\\.|[^`\\])*`)"
                       R"(|(?:[(,=:]|\breturn)\s*\K/(?:\\.|\[(?:\\.|[^\]\\\n])*\]|[^/\\\[\n])+/)"),
        QRegularExpression::DotMatchesEverythingOption);
    QRegularExpressionMatchIterator matches = token.globalMatch(source);
    while (matches.hasNext()) {
        const QRegularExpressionMatch match = matches.next();
        const int quote = source.at(match.capturedStart()) == u'/' ? 0 : 1;
        for (qsizetype i = match.capturedStart() + quote; i < match.capturedEnd() - quote; ++i) {
            if (source.at(i) != u'\n')
                source[i] = u' ';
        }
    }
    return source;
}

// What stands directly between the brackets that open at `open`, with everything nested blanked.
// Null if they never close.
QString ownLevel(const QString &code, qsizetype open)
{
    QString own;
    int depth = 0;
    for (qsizetype i = open; i < code.size(); ++i) {
        const QChar c = code.at(i);
        if (QStringView(u"}])").contains(c) && --depth == 0)
            return own + u'}';
        own += depth == 1 || c == u'\n' ? c : QChar(u' ');
        if (QStringView(u"{[(").contains(c))
            ++depth;
    }
    return {};
}

// The lines of the Text and Label elements whose text isn't a literal, or a choice between
// literals, and that have no textFormat. {0} if the brackets don't match.
QList<int> textsWithoutFormat(const QString &source)
{
    static const QRegularExpression element(QStringLiteral(R"(\b(?:Text|Label)\s*(\{))"));
    static const QRegularExpression format(QStringLiteral(R"([\s;]textFormat\s*:)"));
    static const QRegularExpression text(QStringLiteral(R"([\s;]text\s*:)"));
    static const QRegularExpression literal(
        QStringLiteral(R"(\s*(?:[^?:;{}]*\?\s*(?&string)\s*:\s*)*(?&string)\s*[;}\w](?(DEFINE)(?<string>"[^"]*"|'[^']*'|qsTr\(\s*(?:"[^"]*"|'[^']*')\s*\))))"));

    const QString code = blanked(source);
    QList<int> lines;
    QRegularExpressionMatchIterator elements = element.globalMatch(code);
    while (elements.hasNext()) {
        const QRegularExpressionMatch match = elements.next();
        const QString own = ownLevel(code, match.capturedStart(1));
        if (own.isNull())
            return {0};
        if (format.match(own).hasMatch())
            continue;
        const QRegularExpressionMatch binding = text.match(own);
        if (binding.hasMatch()
            && literal.match(code, match.capturedStart(1) + binding.capturedEnd(), QRegularExpression::NormalMatch,
                             QRegularExpression::AnchorAtOffsetMatchOption).hasMatch())
            continue;
        lines << source.left(match.capturedStart()).count(u'\n') + 1;
    }
    return lines;
}
} // namespace

void TextFormatTests::findsTextsWithoutFormat_data()
{
    QTest::addColumn<QString>("body");
    QTest::addColumn<bool>("found");
    QTest::newRow("literal") << R"(text: "Wi-Fi"; color: "red")" << false;
    QTest::newRow("translated literal") << R"(text: qsTr("Wi-Fi"))" << false;
    QTest::newRow("choice of literals") << "text: root.on && a(b)\n ? \"On\" // now\n : \"Off\"\n width: 1" << false;
    QTest::newRow("binding") << "text: root.ssid" << true;
    QTest::newRow("fallback") << R"(text: root.ssid || "Wi-Fi")" << true;
    QTest::newRow("literal plus binding") << "text: \"Join \"\n + root.ssid" << true;
    QTest::newRow("translated with argument") << R"(text: qsTr("Join %1").arg(root.ssid))" << true;
    QTest::newRow("choice with a binding") << R"(text: root.on ? root.ssid : "Off")" << true;
    QTest::newRow("template") << "text: `Join ${root.ssid}`" << true;
    QTest::newRow("set from elsewhere") << "id: label" << true;
    QTest::newRow("plain binding") << "text: root.ssid\n textFormat: Text.PlainText" << false;
    QTest::newRow("format of a child") << "text: root.ssid\n Text { text: \"}\"; textFormat: Text.PlainText }" << true;
    QTest::newRow("format in a comment") << "text: root.ssid // textFormat: Text.PlainText" << true;
    QTest::newRow("brace in a regular expression") << "text: root.ssid.replace(/[\"}]/g, \"\")" << true;
}

void TextFormatTests::findsTextsWithoutFormat()
{
    QFETCH(QString, body);
    QFETCH(bool, found);
    const QList<int> expected = found ? QList<int>{2} : QList<int>{};
    QCOMPARE(textsWithoutFormat(QStringLiteral("Item {\n    Text { %1 }\n}").arg(body)), expected);
    QCOMPARE(textsWithoutFormat(QStringLiteral("Item {\n    component Title: Label {\n%1\n}\n}").arg(body)), expected);
}

void TextFormatTests::everyTextFromOutsideIsPlain()
{
    const QDir root(QStringLiteral(SOURCE_DIR));
    QStringList files;
    for (const QString &name : root.entryList({QStringLiteral("*.qml")}, QDir::Files))
        files << root.filePath(name);
    for (const QString &directory : {QStringLiteral("qml"), QStringLiteral("settings-app")}) {
        QDirIterator qml(root.filePath(directory), {QStringLiteral("*.qml")}, QDir::Files, QDirIterator::Subdirectories);
        while (qml.hasNext())
            files << qml.next();
    }
    QVERIFY(files.size() > 40);

    QStringList found;
    for (const QString &path : std::as_const(files)) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        for (const int line : textsWithoutFormat(QString::fromUtf8(file.readAll())))
            found << QStringLiteral("%1:%2").arg(root.relativeFilePath(path)).arg(line);
    }
    QVERIFY2(found.isEmpty(), qPrintable(QStringLiteral("Add `textFormat: Text.PlainText`, the text here is not a literal:\n")
                                         + found.join(u'\n')));
}

QTEST_APPLESS_MAIN(TextFormatTests)
#include "text_format_tests.moc"
