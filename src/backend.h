#pragma once
#include <QObject>
#include "preferences.h"
#include <QFutureWatcher>
#include <QTimer>

struct PanelState {
    int raw = 0, maximum = 0, kelvin = 6500, gamma = 100;
    QString device;
    QString output = {};
    int percent() const { return maximum ? qRound(100.0 * raw / maximum) : 0; }
};

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(Preferences* prefs READ prefs CONSTANT)
    Q_PROPERTY(QStringList outputs READ outputs NOTIFY changed)
    Q_PROPERTY(QString output READ output NOTIFY changed)
    Q_PROPERTY(int brightness READ brightness NOTIFY changed)
    Q_PROPERTY(int temperature READ temperature NOTIFY changed)
    Q_PROPERTY(int dimming READ dimming NOTIFY changed)
    Q_PROPERTY(int seconds READ seconds NOTIFY changed)
    Q_PROPERTY(int error READ error NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
public:
    explicit Backend(bool demo = false, int interval = 1000, QString config = {}, bool startup = false);
    Preferences *prefs() { return &settings; }
    QStringList outputs() const { return monitors; }
    QString output() const { return selected; }
    Q_INVOKABLE void selectOutput(QString name);
    void login();
    void quick(int index);
    ~Backend() override;
    int brightness() const { return current.percent(); }
    int temperature() const { return current.kelvin; }
    int dimming() const { return 100 - current.gamma; }
    int seconds() const { return remaining; }
    int error() const { return failure; }
    bool busy() const { return working; }
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void preview(int panel, int dim, int kelvin);
    Q_INVOKABLE void keep();
    Q_INVOKABLE void revert();
signals:
    void changed();
    void quickReady(int index);
    void sync();
private:
    struct Result {
        PanelState value, previous;
        int error = 0;
        bool preview = false;
        QStringList outputs = {};
    };
    void arm();
    void automatic();
    void loadTarget(QVariantList v);
    Preferences settings;
    QStringList monitors;
    QString selected;
    QVariantList pending;
    int requested = -1;
    bool applying = false, delayed = false;
    QTimer clockTimer;
private slots:
    void resume(bool asleep);
private:
    void run(std::function<Result()> action);
    void finish();
    PanelState current, saved;
    bool simulated, working = false;
    int remaining = 0, failure = 0;
    QTimer tick;
    QFutureWatcher<Result> task;
};
