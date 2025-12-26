#ifndef MNEMOVIEW_H
#define MNEMOVIEW_H

#include <QHash>
#include <QPixmap>
#include <QWidget>
#include <QSharedPointer>
#include "MnemoConfig.h"
#include "MnemoScene.h"
#include "MnemoImageStore.h"
#include "MnemoTagStore.h"


class MnemoView : public QWidget
{
    Q_OBJECT
public:
    explicit MnemoView(QWidget *parent = nullptr);
    void setDebugShowZones(bool on) { m_debugShowZones = on; update(); }
    bool debugShowZones() const { return m_debugShowZones; }


    bool load(const QString& configPath, const QString& baseDir, QString* error = nullptr);

    int currentTabId() const { return m_currentTabId; }
    void setCurrentTab(int tabId);

    // Optional: provide tag values from /all
    void setTagValues(const QHash<QString,int>& tags);
    // Optional: provide tag status from /all
    void setTagStatus(const QHash<QString,QString>& status);

signals:
    void setRequested(const QString& tgName, int value, const QString& comment);
    void tabChanged(int tabId);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    // Mapping between logical coordinate system and widget
    QRectF targetRect() const;
    qreal  scaleFactor() const;
    QPointF toLogical(const QPointF& widgetPos, bool* ok = nullptr) const;
    QRectF  toWidgetRect(const QRectF& logicalRect) const;

    // Helper to get logical rect for current tab (with default fallback)
    QRectF getLogicalRect() const;

    bool m_debugShowZones = true;
    void buildScenes();

    MnemoImageStore m_images;        // image pool
    MnemoTagStore   m_tagStore;      // tag pool (name->id)
    QHash<int, QSharedPointer<MnemoScene>> m_scenes;

private:
    MnemoConfig m_cfg;
    QString m_baseDir;
    int m_currentTabId = 0;
};

#endif // MNEMOVIEW_H
