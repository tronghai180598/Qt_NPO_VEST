#pragma once
#include <QString>

struct MnemoAction {
    enum Type { None, GoTab, SetTag } type = None;
    int tabId = 0;
    int tagId = -1;
    int value = 0;
    QString rm;
};

