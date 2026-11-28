#pragma once

#include <lonedecrypt/core/expiry_predictor.hpp>
#include <QDateTime>
#include <QObject>
#include <QQmlEngine>
#include <QSettings>
#include <QTimer>
#include <QVariantMap>

class AppController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool minimalMode READ minimalMode WRITE setMinimalMode NOTIFY minimalModeChanged)
    Q_PROPERTY(bool screenTexture READ screenTexture WRITE setScreenTexture NOTIFY screenTextureChanged)
    Q_PROPERTY(bool settingsSaved READ settingsSaved NOTIFY settingsSavedChanged)
    Q_PROPERTY(QVariantMap currentPrediction READ currentPrediction NOTIFY currentPredictionChanged)

public:
    explicit AppController(QObject *parent = nullptr);
    QString language() const { return language_; }
    bool minimalMode() const { return minimalMode_; }
    bool screenTexture() const { return screenTexture_; }
    bool settingsSaved() const { return settingsSaved_; }
    QVariantMap currentPrediction() const { return currentPrediction_; }
    void setLanguage(const QString &value);
    void setMinimalMode(bool value);
    void setScreenTexture(bool value);

    Q_INVOKABLE void refreshCurrent();
    Q_INVOKABLE QVariantMap predictForText(const QString &text, const QString &zone) const;
    Q_INVOKABLE QString nowInput(const QString &zone) const;
    Q_INVOKABLE void copyText(const QString &text) const;

signals:
    void languageChanged();
    void minimalModeChanged();
    void screenTextureChanged();
    void settingsSavedChanged();
    void currentPredictionChanged();

private:
    QVariantMap predictionAt(const QDateTime &time) const;
    void save(const QString &key, const QVariant &value);
    QSettings settings_;
    lonedecrypt::core::ExpiryPredictor predictor_{lonedecrypt::core::bundled_expiries()};
    QTimer refreshTimer_;
    QString language_;
    bool minimalMode_ = false;
    bool screenTexture_ = true;
    bool settingsSaved_ = true;
    QVariantMap currentPrediction_;
};
