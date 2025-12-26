#pragma once
#include <memory>
#include <vector>
#include "IMnemoItem.h"

// (Nhiệm vụ quản lý items)
class MnemoScene {
public:
    void clear() { items.clear(); }
    void add(std::unique_ptr<IMnemoItem> it) { items.push_back(std::move(it)); }

    void draw(QPainter& p, const std::function<QRectF(const QRectF&)>& toWidgetRect) {
        for (auto& it : items) it->draw(p, toWidgetRect);
    }

    bool hitClickable(const QPointF& lp) const {
        for (auto it = items.rbegin(); it != items.rend(); ++it) {
            if ((*it)->isClickable() && (*it)->hitTest(lp)) return true;
        }
        return false;
    }

    MnemoAction mousePress(const QPointF& lp, Qt::MouseButton btn) {
        for (auto it = items.rbegin(); it != items.rend(); ++it) {
            if (!(*it)->isClickable()) continue;
            MnemoAction a = (*it)->onMousePress(lp, btn);
            if (a.type != MnemoAction::None) return a;
        }
        return {};
    }

    const std::vector<std::unique_ptr<IMnemoItem>>& all() const { return items; }

private:
    std::vector<std::unique_ptr<IMnemoItem>> items;
};

