#pragma once
#include <QDir>
#include <QHash>
#include <QPixmap>
#include <QString>
#include <QVector>

 //Use Id to get the pixmap instead of filename 
 //(Nhiệm vụ quản lý ảnh)
class MnemoImageStore {
public:
    void clear() { m_keyToId.clear(); m_pix.clear(); }

    int ensure(const QString& baseDir, const QString& fileName) {
        if (fileName.isEmpty()) return -1;
        
        // Check cache first
        auto it = m_keyToId.constFind(fileName);
        if (it != m_keyToId.constEnd()) return it.value();

        // Load image from file
        const QString fullPath = QDir(baseDir).filePath(fileName);
        QPixmap pixmap;
        if (!pixmap.load(fullPath)) {
            // Image failed to load, return -1 to indicate error
            return -1;
        }

        const int id = m_pix.size();
        m_keyToId.insert(fileName, id);
        m_pix.push_back(pixmap);
        return id;
    }

    const QPixmap& pix(int id) const {
        static QPixmap empty;
        if (id < 0 || id >= m_pix.size()) return empty;
        return m_pix[id];
    }

private:
    QHash<QString,int> m_keyToId;
    QVector<QPixmap> m_pix;
};

