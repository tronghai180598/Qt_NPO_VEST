#include "MnemoView.h"

#include <QDir>
#include <QFileInfo>
#include <QMouseEvent>
#include <QPainter>
#include <QSharedPointer>
#include "MnemoScene.h"
#include <QDebug>
#include "MnemoItems.h"

namespace {
    constexpr qreal DEFAULT_LOGICAL_SIZE = 1024.0;
    const QRectF DEFAULT_LOGICAL_RECT(0, 0, DEFAULT_LOGICAL_SIZE, DEFAULT_LOGICAL_SIZE);
}


MnemoView::MnemoView(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
}

void MnemoView::buildScenes()
{
    m_scenes.clear();
    m_images.clear();
    m_tagStore.clear();

    const auto ids = m_cfg.tabIds();
    qDebug() << "buildScenes tabs:" << ids;

    for (int tabId : ids) {
        const MnemoTab* t = m_cfg.tab(tabId);
        if (!t) continue;

        qDebug() << "tab" << tabId << "elms" << t->elms.size();

        auto sc = QSharedPointer<MnemoScene>::create();

        // Pass 1: default tag theo tab (nếu bạn cần)
        for (const auto& e : t->elms) {
            if (e.cmd == "get" && !e.tgName.isEmpty() && e.val < 0) {
                const int tid = m_tagStore.ensure(e.tgName);
                m_tagStore.setDefaultIfUnset(tid, e.val);
            }
        }

        // Pass 2: build items
        for (const auto& e : t->elms) {

            // A) GET
            if (e.cmd == "get") {
                auto it = std::make_unique<MnemoGetItem>();
                it->r = e.rect;
                it->images = &m_images;
                it->tags = &m_tagStore;

                it->tagId = m_tagStore.ensure(e.tgName);
                it->cmpVal = e.val;
                it->type = e.type;  // "alarm" để tự động chọn ảnh
                it->baseDir = m_baseDir;

                // Chỉ set bgId và imgId nếu không phải alarm (vì alarm tự động chọn ảnh)
                if (e.type != "alarm") {
                    it->bgId  = m_images.ensure(m_baseDir, e.bg);
                    it->imgId = m_images.ensure(m_baseDir, e.img);
                }

                sc->add(std::move(it));
                continue; // get không cần xử lý drawable/clickable bên dưới
            }

            // B) Drawable static (QUAN TRỌNG: cmd rỗng vẫn phải add background)
            if (!e.bg.isEmpty()) {
                auto it = std::make_unique<MnemoImageItem>();
                it->r = e.rect;
                it->images = &m_images;
                it->imgId = m_images.ensure(m_baseDir, e.bg);
                sc->add(std::move(it));
            }

            if (!e.img.isEmpty()) {
                auto it = std::make_unique<MnemoImageItem>();
                it->r = e.rect;
                it->images = &m_images;
                it->imgId = m_images.ensure(m_baseDir, e.img);
                sc->add(std::move(it));
            }

            // C) Clickable
            if (e.cmd == "intab") {
                auto it = std::make_unique<MnemoInTabItem>();
                it->r = e.rect;
                it->toTab = e.val;
                sc->add(std::move(it));
                continue;
            }

            if (e.cmd == "set") {
                auto it = std::make_unique<MnemoSetItem>();
                it->r = e.rect;
                it->tagId = m_tagStore.ensure(e.tgName);
                it->setVal = e.val;
                it->rm = e.rm;
                sc->add(std::move(it));
                continue;
            }
        }
        qDebug() << "tab" << tabId << "scene items =" << int(sc->all().size());
        m_scenes.insert(tabId, sc);
    }
}
bool MnemoView::load(const QString& configPath, const QString& baseDir, QString* error)
{
    m_baseDir = baseDir;

    QString err;
    if (!m_cfg.loadFromFile(configPath, &err)) {
        if (error) *error = err;
        return false;
    }

    // tab default
    if (!m_cfg.tab(m_currentTabId)) {
        const auto ids = m_cfg.tabIds();
        m_currentTabId = ids.isEmpty() ? 0 : ids.first();
    }

    buildScenes();   // NEW
    update();
    return true;
}

void MnemoView::setCurrentTab(int tabId)
{
    if (tabId == m_currentTabId)
        return;

    if (!m_cfg.tab(tabId))
        return;

    m_currentTabId = tabId;
    emit tabChanged(tabId);
    update();
}

void MnemoView::setTagValues(const QHash<QString,int>& tags)
{
    m_tagStore.setByNameMap(tags);
    update();
}

void MnemoView::setTagStatus(const QHash<QString,QString>& status)
{
    for (auto it = status.constBegin(); it != status.constEnd(); ++it) {
        m_tagStore.setStatusByName(it.key(), it.value());
    }
    update();
}

QRectF MnemoView::getLogicalRect() const
{
    const MnemoTab* tab = m_cfg.tab(m_currentTabId);
    QRectF logical = tab ? tab->logicalRect : DEFAULT_LOGICAL_RECT;
    if (logical.width() <= 0 || logical.height() <= 0) {
        logical = DEFAULT_LOGICAL_RECT;
    }
    return logical;
}

QRectF MnemoView::targetRect() const
{
    const QRectF logical = getLogicalRect();
    const QRectF widgetRect = rect();
    
    const qreal scaleX = widgetRect.width() / logical.width();
    const qreal scaleY = widgetRect.height() / logical.height();
    const qreal scale = qMin(scaleX, scaleY);

    const QSizeF drawSize(logical.width() * scale, logical.height() * scale);
    const QPointF topLeft((widgetRect.width() - drawSize.width()) / 2.0,
                          (widgetRect.height() - drawSize.height()) / 2.0);
    return QRectF(topLeft, drawSize);
}

qreal MnemoView::scaleFactor() const
{
    const QRectF logical = getLogicalRect();
    const QRectF widgetRect = rect();
    
    const qreal scaleX = widgetRect.width() / logical.width();
    const qreal scaleY = widgetRect.height() / logical.height();
    return qMin(scaleX, scaleY);
}

QPointF MnemoView::toLogical(const QPointF& widgetPos, bool* ok) const
{
    const QRectF target = targetRect();
    const qreal scale = scaleFactor();

    if (!target.contains(widgetPos)) {
        if (ok) *ok = false;
        return QPointF();
    }

    const QRectF logical = getLogicalRect();
    QPointF logicalPos = (widgetPos - target.topLeft()) / scale;
    logicalPos += logical.topLeft();
    
    if (ok) *ok = true;
    return logicalPos;
}

QRectF MnemoView::toWidgetRect(const QRectF& logicalRect) const
{
    const QRectF target = targetRect();
    const qreal scale = scaleFactor();
    const QRectF logical = getLogicalRect();

    const QPointF topLeft = target.topLeft() + (logicalRect.topLeft() - logical.topLeft()) * scale;
    const QSizeF size(logicalRect.width() * scale, logicalRect.height() * scale);
    return QRectF(topLeft, size);
}

void MnemoView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const MnemoTab* tab = m_cfg.tab(m_currentTabId);
    if (!tab) {
        const QColor bgColor(230, 230, 230);
        p.fillRect(rect(), bgColor);
        p.drawText(rect(), Qt::AlignCenter, "No mnemo config loaded");
        return;
    }

    const QColor bgColor(220, 230, 245);
    p.fillRect(rect(), bgColor);

    auto sit = m_scenes.find(m_currentTabId);
    if (sit != m_scenes.end() && !sit.value().isNull()) {

        sit.value()->draw(p, [this](const QRectF& lr){ return toWidgetRect(lr); });

        if (m_debugShowZones) {
            const QColor debugColor(255, 0, 255, 220);
            const QColor debugFillColor(255, 0, 255, 40);
            QPen pen(debugColor);
            pen.setWidth(2);
            p.setPen(pen);
            p.setBrush(debugFillColor);

            for (const auto& item : sit.value()->all()) {
                if (!item->isClickable()) continue;
                const QRectF widgetRect = toWidgetRect(item->logicalRect());
                p.drawRect(widgetRect);
            }
        }
    }
}


void MnemoView::mouseMoveEvent(QMouseEvent *event)
{
    bool ok=false;
    const QPointF lp = toLogical(event->pos(), &ok);
    if (!ok) { unsetCursor(); return; }

    auto sit = m_scenes.find(m_currentTabId);
    if (sit == m_scenes.end() || sit.value().isNull()) { unsetCursor(); return; }

    setCursor(sit.value()->hitClickable(lp) ? Qt::PointingHandCursor : Qt::ArrowCursor);
}


void MnemoView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    bool ok=false;
    const QPointF lp = toLogical(event->pos(), &ok);
    if (!ok) return;

    auto sit = m_scenes.find(m_currentTabId);
    if (sit == m_scenes.end() || sit.value().isNull()) return;

    MnemoAction a = sit.value()->mousePress(lp, event->button());

    if (a.type == MnemoAction::GoTab) {
        setCurrentTab(a.tabId);
        return;
    }

    if (a.type == MnemoAction::SetTag) {
        m_tagStore.setLocal(a.tagId, a.value);
        update();

        const QString tgName = m_tagStore.name(a.tagId);
        emit setRequested(tgName, a.value, a.rm);
        return;
    }
}

void MnemoView::leaveEvent(QEvent *event)
{
    Q_UNUSED(event);
    unsetCursor();
}
