#ifndef MNEMOCONFIG_H
#define MNEMOCONFIG_H

#include <QHash>
#include <QList>
#include <QRectF>
#include <QString>
#include <QVector>

// One element on a mnemonic tab.
struct MnemoElm
{
    QString bg;      // background image (optional)
    QString img;     // overlay image (optional)
    QString cmd;     // "intab" | "set" | "get" | "color" (optional)
    int     val = 0; // value for cmd or state discriminator
    QString tgName;  // tag name for set/get (optional)
    QString rm;      // comment (optional)
    QString type;    // for "color" cmd: "button" or "alarm" (optional)
    QRectF  rect;    // logical coordinates (x,y,w,h)

    bool isClickable() const { return cmd == "intab" || cmd == "set"; }
    bool isGet() const { return cmd == "get"; }
};

struct MnemoTab
{
    int id = 0;
    QVector<MnemoElm> elms;

    // Bounding rect of all elements (logical coordinate system)
    QRectF logicalRect;
};

class MnemoConfig
{
public:
    bool loadFromFile(const QString& filePath, QString* error = nullptr);

    bool isValid() const { return !m_tabs.isEmpty(); }
    QList<int> tabIds() const { return m_tabs.keys(); }
    const MnemoTab* tab(int id) const;

private:
    void computeLogicalRects();
    QHash<int, MnemoTab> m_tabs; // key = tab id
};

#endif // MNEMOCONFIG_H
