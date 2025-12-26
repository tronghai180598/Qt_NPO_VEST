#pragma once
#include <QHash>
#include <QString>
#include <QVector>

// convert tag name to id and store the tag name and id in the vector
// (Nhiệm vụ quản lý tag)
class MnemoTagStore {
public:
    void clear() { m_nameToId.clear(); m_name.clear(); m_value.clear(); m_hasValue.clear(); m_default.clear(); m_status.clear(); }

    int ensure(const QString& tgName) {
        auto it = m_nameToId.constFind(tgName);
        if (it != m_nameToId.constEnd()) return it.value();
        const int id = m_name.size();
        m_nameToId.insert(tgName, id);
        m_name.push_back(tgName);
        m_value.push_back(0);
        m_hasValue.push_back(false);
        m_default.push_back(0);
        m_status.push_back(QString());
        return id;
    }

    QString name(int tagId) const {
        if (tagId < 0 || tagId >= m_name.size()) return {};
        return m_name[tagId];
    }

    // set the default value for the tag if the tag is not set
    void setDefaultIfUnset(int tagId, int defVal) {
        if (tagId < 0 || tagId >= m_default.size()) return;
        // ưu tiên default âm nếu có
        if (!m_hasValue[tagId]) m_default[tagId] = defVal;
    }

    // set the value for the tag by name
    void setByNameMap(const QHash<QString,int>& tags) {
        // cập nhật theo name, nhưng lưu nội bộ theo id
        for (auto it = tags.constBegin(); it != tags.constEnd(); ++it) {
            const int id = ensure(it.key());
            m_value[id] = it.value();
            m_hasValue[id] = true;
        }
    }

    // set status for tag by name
    void setStatusByName(const QString& tgName, const QString& status) {
        const int id = ensure(tgName);
        if (id >= 0 && id < m_status.size()) {
            m_status[id] = status;
        }
    }

    // get status for tag by id
    QString status(int tagId) const {
        if (tagId < 0 || tagId >= m_status.size()) return QString();
        return m_status[tagId];
    }

    // get the value for the tag by id
    int valueOrDefault(int tagId) const {
        if (tagId < 0 || tagId >= m_value.size()) return 0;
        return m_hasValue[tagId] ? m_value[tagId] : m_default[tagId];
    }
    
    void setLocal(int tagId, int v) {
        if (tagId < 0 || tagId >= m_value.size()) return;
        m_value[tagId] = v;
        m_hasValue[tagId] = true;
    }

private:
    QHash<QString,int> m_nameToId;
    QVector<QString> m_name;
    QVector<int> m_value;
    QVector<bool> m_hasValue;
    QVector<int> m_default;
    QVector<QString> m_status;
};

