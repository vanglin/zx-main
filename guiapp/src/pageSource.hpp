#ifndef __PageSource_H__
#define __PageSource_H__

#include <QObject>
#include <QAbstractItemModel>
#include <QString>

#include "pageDataList.hpp"

class PageSource : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged)
    Q_PROPERTY(QAbstractItemModel* dataList READ dataList NOTIFY dataListChanged)

public:
    explicit PageSource(QObject *parent = nullptr)
        : QObject(parent)
        , m_model(new PageDataList(this))
    {}

    QString title() const { return m_title; }
    void setTitle(const QString &title) {
        if (m_title != title) {
            m_title = title;
            emit titleChanged();
        }
    }
    void setDataList(PageDataList* model) {
        if (m_model != model) {
            m_model = model;
            emit dataListChanged();
        }
    }

    QAbstractItemModel* dataList() const { return m_model; }

signals:
    void titleChanged();
    void dataListChanged();

private:
    QString m_title;
    PageDataList* m_model;
};

#endif
