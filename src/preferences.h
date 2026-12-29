#pragma once
#include <QObject>
#include <QJsonObject>
#include <QTime>
#include <QVariantList>

class Preferences : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList names READ names NOTIFY changed)
    Q_PROPERTY(QVariantMap options READ options NOTIFY changed)
    Q_PROPERTY(bool failed READ failed NOTIFY changed)
public:
    explicit Preferences(QString file = {});
    QStringList names() const;
    QVariantMap options() const { return data.toVariantMap(); }
    bool failed() const { return bad; }
    static bool valid(const QVariantList &v);
    static bool validOutput(const QString &name);
    Q_INVOKABLE QVariantList values(int index) const;
    Q_INVOKABLE bool store(QString name, int brightness, int dim, int kelvin);
    Q_INVOKABLE bool remove(int index);
    Q_INVOKABLE bool configure(bool restore, bool automatic, QString morning, QString evening,
                               int day, int night, QString output);
    bool remember(QString output, QVariantList values);
    QVariantList scheduled(QTime time) const;
    bool enabled() const { return data["automatic"].toBool(); }
    bool restore() const { return data["restore"].toBool(); }
    QString target() const { return data[enabled() ? "output" : "lastOutput"].toString(); }
    QVariantList last() const { return data["last"].toVariant().toList(); }
signals:
    void changed();
    void reschedule();
private:
    bool commit(QJsonObject next);
    const QString path;
    QJsonObject data;
    bool bad = false, unreadable = false;
};
