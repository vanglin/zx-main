#include "pageDataList.hpp"

#include <QHash>
#include <QByteArray>
#include <QVariantMap>
#include <QJsonDocument>
#include <QJsonObject>

PageDataList::PageDataList(QObject* parent)
    : QAbstractListModel(parent) {
    // Cache roles once
    m_roles[DelegateRole] = "delegate";
}

int PageDataList::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return m_items.size();
}

QVariant PageDataList::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return QVariant();

    const auto& item = m_items.at(index.row());
    switch (role) {
        case DelegateRole: {
            return item.value(m_roles[DelegateRole]).toString();
        }
        default:
            return QVariant();
    }
}

QHash<int, QByteArray> PageDataList::roleNames() const {
    return m_roles;
}

void PageDataList::addItem(const QVariant& data) {
    // Accept QVariantMap or QJsonObject-like (converted to QVariantMap)
    QVariantMap map;
    if (data.canConvert<QVariantMap>()) {
        map = data.toMap();
    } else {
        // If it's a QString, treat it as the 'delegate' value
        const QString s = data.toString();
        if (!s.isEmpty()) {
            // First try JSON object; if not, fallback to mapping as delegate
            const auto doc = QJsonDocument::fromJson(s.toUtf8());
            if (doc.isObject()) {
                map = doc.object().toVariantMap();
            } else {
                map.insert(QString::fromUtf8(m_roles[DelegateRole]), s);
            }
        }
    }

    const int pos = m_items.size();
    beginInsertRows(QModelIndex(), pos, pos);
    m_items.push_back(map);
    endInsertRows();
}

void PageDataList::clear() {
    if (m_items.isEmpty()) return;
    beginResetModel();
    m_items.clear();
    endResetModel();
}
