#pragma once
#include <QPointF>
#include <QRectF>
#include <QPainter>
#include <functional>
#include "MnemoAction.h"

//định nghĩa các hàm cơ bản của item và interface

class IMnemoItem {
public:
    virtual ~IMnemoItem() = default;

    virtual void draw(QPainter& p,
                      const std::function<QRectF(const QRectF&)>& toWidgetRect) = 0;

    virtual bool isClickable() const = 0;
    virtual QRectF logicalRect() const = 0;
    virtual bool hitTest(const QPointF& logicalPos) const = 0;

    virtual MnemoAction onMousePress(const QPointF& logicalPos, Qt::MouseButton btn) = 0;
};

