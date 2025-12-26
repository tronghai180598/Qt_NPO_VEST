#include "MnemoConfig.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

static QRectF rectFromObj(const QJsonObject& obj)
{
    const double x = obj.value("x").toDouble(0.0);
    const double y = obj.value("y").toDouble(0.0);
    const double width = obj.value("w").toDouble(0.0);
    const double height = obj.value("h").toDouble(0.0);
    return QRectF(x, y, width, height);
}

bool MnemoConfig::loadFromFile(const QString& filePath, QString* error)
{
    m_tabs.clear();

    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = QString("Cannot open %1").arg(filePath);
        return false;
    }

    QJsonParseError jerr;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &jerr);
    if (jerr.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error) *error = QString("JSON parse error: %1").arg(jerr.errorString());
        return false;
    }

    const QJsonObject root = doc.object();
    const QJsonObject mnemo = root.value("mnemo").toObject();
    const QJsonArray tabs = mnemo.value("tabs").toArray();

    for (const QJsonValue& tabValue : tabs) {
        if (!tabValue.isObject()) continue;
        const QJsonObject tabObj = tabValue.toObject();

        MnemoTab tab;
        tab.id = tabObj.value("id").toInt();

        const QJsonArray elements = tabObj.value("elms").toArray();
        for (const QJsonValue& elementValue : elements) {
            if (!elementValue.isObject()) continue;
            const QJsonObject elementObj = elementValue.toObject();

            MnemoElm element;
            element.bg = elementObj.value("bg").toString();
            element.img = elementObj.value("img").toString();
            element.cmd = elementObj.value("cmd").toString();
            element.val = elementObj.value("val").toInt(0);
            element.tgName = elementObj.value("tgName").toString();
            element.rm = elementObj.value("rm").toString();
            element.type = elementObj.value("type").toString();
            element.rect = rectFromObj(elementObj);

            // Basic validation: require width/height if element is drawable or clickable
            if ((element.rect.width() <= 0 || element.rect.height() <= 0) &&
                (!element.bg.isEmpty() || !element.img.isEmpty() || !element.cmd.isEmpty())) {
                // Skip invalid element
                continue;
            }

            tab.elms.push_back(element);
        }

        m_tabs.insert(tab.id, tab);
    }

    computeLogicalRects();
    return isValid();
}

const MnemoTab* MnemoConfig::tab(int id) const
{
    const auto it = m_tabs.constFind(id);
    if (it == m_tabs.constEnd())
        return nullptr;
    return &it.value();
}

void MnemoConfig::computeLogicalRects()
{
    for (auto it = m_tabs.begin(); it != m_tabs.end(); ++it) {
        it.value().logicalRect = QRectF(0, 0, 1024, 1024);
    }
}

