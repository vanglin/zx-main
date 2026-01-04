#ifndef __PageItemModel_H__
#define __PageItemModel_H__

#include <QAbstractListModel>
#include <QVector>
#include <QString>
#include <QVariant>

class PageDataList : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        DelegateRole = Qt::UserRole + 1,
        TextRole,
    };

    explicit PageDataList(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void addItem(const QVariant& data); // expects QVariantMap or QJsonObject-like
    Q_INVOKABLE void clear();

private:

    QHash<int, QByteArray> m_roles;
    QVector<QVariantMap> m_items;
};

#endif
