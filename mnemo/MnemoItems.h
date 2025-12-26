#pragma once
#include "IMnemoItem.h"
#include "MnemoImageStore.h"
#include "MnemoTagStore.h"

// 1) Background / Image (vẽ 1 ảnh tĩnh)
class MnemoImageItem : public IMnemoItem {
public:
    QRectF r;
    int imgId = -1;
    MnemoImageStore* images = nullptr;

    void draw(QPainter& p, const std::function<QRectF(const QRectF&)>& toWidgetRect) override {
        if (!images) return;
        const QPixmap& pm = images->pix(imgId);
        if (pm.isNull()) return;
        p.drawPixmap(toWidgetRect(r).toAlignedRect(), pm);
    }

    bool isClickable() const override { return false; }
    QRectF logicalRect() const override { return r; }
    bool hitTest(const QPointF& lp) const override { return r.contains(lp); }
    MnemoAction onMousePress(const QPointF&, Qt::MouseButton) override { return {}; }
};

// 2) ActiveImage/Get (vẽ theo tag)
class MnemoGetItem : public IMnemoItem {
public:
    QRectF r;
    int tagId = -1;
    int cmpVal = 0;

    int bgId = -1;     // tùy chọn
    int imgId = -1;    // tùy chọn
    QString type;      // "alarm" để tự động chọn ảnh theo status
    QString baseDir;   // để load ảnh động

    MnemoImageStore* images = nullptr;
    MnemoTagStore* tags = nullptr;

    void draw(QPainter& p, const std::function<QRectF(const QRectF&)>& toWidgetRect) override {
        if (!images || !tags) return;
        const int tv = tags->valueOrDefault(tagId);
        const QString status = tags->status(tagId);
        const QRectF wr = toWidgetRect(r);

        // Nếu type="alarm", tự động chọn ảnh theo status và value từ baseDir
        if (type == "alarm" && !baseDir.isEmpty()) {
            QString imageFile;
            if (status.contains("Авария", Qt::CaseInsensitive) || tv == 2) {
                // Màu đỏ khi có tai họa
                imageFile = "bnred.png";
            } else if (tv != 0) {
                // Màu xanh khi ON: thử lOnn.png trước, nếu không có thì dùng lOn.png
                imageFile = "lOnn.png";
                int imgId = images->ensure(baseDir, imageFile);
                const QPixmap& pm = images->pix(imgId);
                if (pm.isNull()) {
                    // Nếu lOnn.png không tồn tại, thử lOn.png
                    imageFile = "lOn.png";
                    imgId = images->ensure(baseDir, imageFile);
                }
                const QPixmap& finalPm = images->pix(imgId);
                if (!finalPm.isNull()) {
                    const QRect targetRect = wr.toAlignedRect();
                    const QPixmap scaledPm = finalPm.scaled(targetRect.width(), targetRect.height(), 
                                                          Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
                    p.drawPixmap(targetRect.topLeft(), scaledPm);
                }
                return;
            } else {
                // Màu xám khi OFF
                imageFile = "lOff.png";
            }
            
            // Load và vẽ ảnh (cho bnred.png và lOff.png)
            const int dynamicImgId = images->ensure(baseDir, imageFile);
            const QPixmap& pm = images->pix(dynamicImgId);
            if (!pm.isNull()) {
                const QRect targetRect = wr.toAlignedRect();
                const QPixmap scaledPm = pm.scaled(targetRect.width(), targetRect.height(), 
                                                   Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
                p.drawPixmap(targetRect.topLeft(), scaledPm);
            }
            return;
        }

        // Logic cũ: (bg + img): tv==cmpVal -> draw bg else draw img
        if (bgId >= 0 && imgId >= 0) {
            const int use = (tv == cmpVal) ? bgId : imgId;
            const QPixmap& pm = images->pix(use);
            if (!pm.isNull()) p.drawPixmap(wr.toAlignedRect(), pm);
            return;
        }

        // only img: draw when match
        if (imgId >= 0) {
            if (tv == cmpVal) {
                const QPixmap& pm = images->pix(imgId);
                if (!pm.isNull()) p.drawPixmap(wr.toAlignedRect(), pm);
            }
            return;
        }

        // only bg: draw when match
        if (bgId >= 0) {
            if (tv == cmpVal) {
                const QPixmap& pm = images->pix(bgId);
                if (!pm.isNull()) p.drawPixmap(wr.toAlignedRect(), pm);
            }
            return;
        }
    }

    bool isClickable() const override { return false; }
    QRectF logicalRect() const override { return r; }
    bool hitTest(const QPointF& lp) const override { return r.contains(lp); }
    MnemoAction onMousePress(const QPointF&, Qt::MouseButton) override { return {}; }
};

// 3) Button/Key (set tag)
class MnemoSetItem : public IMnemoItem {
public:
    QRectF r;
    int tagId = -1;
    int setVal = 0;
    QString rm;

    void draw(QPainter&, const std::function<QRectF(const QRectF&)>&) override {}
    bool isClickable() const override { return true; }
    QRectF logicalRect() const override { return r; }
    bool hitTest(const QPointF& lp) const override { return r.contains(lp); }

    MnemoAction onMousePress(const QPointF& lp, Qt::MouseButton btn) override {
        if (btn != Qt::LeftButton) return {};
        if (!hitTest(lp)) return {};
        MnemoAction a; a.type = MnemoAction::SetTag; a.tagId = tagId; a.value = setVal; a.rm = rm;
        return a;
    }
};

// 4) InTab (đổi tab)
class MnemoInTabItem : public IMnemoItem {
public:
    QRectF r;
    int toTab = 0;

    void draw(QPainter&, const std::function<QRectF(const QRectF&)>&) override {}
    bool isClickable() const override { return true; }
    QRectF logicalRect() const override { return r; }
    bool hitTest(const QPointF& lp) const override { return r.contains(lp); }

    MnemoAction onMousePress(const QPointF& lp, Qt::MouseButton btn) override {
        if (btn != Qt::LeftButton) return {};
        if (!hitTest(lp)) return {};
        MnemoAction a; a.type = MnemoAction::GoTab; a.tabId = toTab;
        return a;
    }
};

