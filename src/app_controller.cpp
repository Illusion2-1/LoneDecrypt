#include "app_controller.hpp"

#include <QClipboard>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QTimeZone>

namespace {
QTimeZone queryZone(const QString &name)
{
    if (name == "local") return QTimeZone::systemTimeZone();
    if (name == "utc") return QTimeZone::UTC;
    if (name == "beijing") return QTimeZone::fromSecondsAheadOfUtc(8 * 3600);
    return {};
}

QVariantMap errorResult(const QString &error)
{
    return {{"status", error}, {"codes", QVariantList{}}};
}

QVariantMap confidenceResult(const lonedecrypt::core::PredictionConfidence &confidence)
{
    using lonedecrypt::core::ConfidenceTier;
    QString tier;
    switch (confidence.tier) {
    case ConfidenceTier::Low:    tier = QStringLiteral("low"); break;
    case ConfidenceTier::Medium: tier = QStringLiteral("medium"); break;
    case ConfidenceTier::High:   tier = QStringLiteral("high"); break;
    }
    QVariantMap result{{"tier", tier}, {"hoursSinceStart", confidence.hours_since_start}};
    if (const auto &rate = confidence.historical_hit_rate) {
        result.insert("historicalHitRate", QVariantMap{{"percent", rate->percent},
                      {"isoYear", rate->iso_year}, {"weeks", static_cast<int>(rate->weeks)}});
    }
    return result;
}
}

AppController::AppController(QObject *parent) : QObject(parent)
{
    language_ = settings_.value("ui/language", "zh").toString();
    if (language_ != "zh" && language_ != "en") language_ = "zh";
    minimalMode_ = settings_.value("ui/minimalMode", false).toBool();
    screenTexture_ = settings_.value("ui/screenTexture", true).toBool();
    refreshCurrent();
    refreshTimer_.setInterval(30000);
    connect(&refreshTimer_, &QTimer::timeout, this, &AppController::refreshCurrent);
    refreshTimer_.start();
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
            [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive) refreshCurrent();
    });
}

void AppController::save(const QString &key, const QVariant &value)
{
    settings_.setValue(key, value);
    settings_.sync();
    settingsSaved_ = settings_.status() == QSettings::NoError;
    emit settingsSavedChanged();
}

void AppController::setLanguage(const QString &value)
{
    if ((value != "zh" && value != "en") || value == language_) return;
    language_ = value;
    save("ui/language", value);
    emit languageChanged();
}

void AppController::setMinimalMode(bool value)
{
    if (minimalMode_ == value) return;
    minimalMode_ = value;
    save("ui/minimalMode", value);
    emit minimalModeChanged();
}

void AppController::setScreenTexture(bool value)
{
    if (screenTexture_ == value) return;
    screenTexture_ = value;
    save("ui/screenTexture", value);
    emit screenTextureChanged();
}

QVariantMap AppController::predictionAt(const QDateTime &time) const
{
    const auto utc = time.toUTC();
    if (!utc.isValid() || utc.date().year() < 2019 || utc.date().year() > 9999)
        return errorResult("unsupportedYear");
    const auto prediction = predictor_.predict(lonedecrypt::core::UtcTime{
        std::chrono::seconds{utc.toSecsSinceEpoch()}});
    QVariantList codes;
    if (const auto *result = prediction.codes()) {
        codes = {QString::fromStdString(result->alpha), QString::fromStdString(result->bravo),
                 QString::fromStdString(result->charlie)};
    }
    const QString status = prediction.status == lonedecrypt::core::PredictionStatus::Predicted
        ? "predicted" : prediction.status == lonedecrypt::core::PredictionStatus::Ambiguous
        ? "ambiguous" : "noEvidence";
    QVariantMap result{{"status", status}, {"codes", codes},
            {"utc", utc.toString("yyyy-MM-dd HH:mm:ss 'UTC'")},
            {"local", time.toLocalTime().toString("yyyy-MM-dd HH:mm:ss ttt")},
            {"votingYears", static_cast<int>(prediction.voting_years)},
            {"conflictingYears", static_cast<int>(prediction.conflicting_years)}};
    if (prediction.confidence)
        result.insert("confidence", confidenceResult(*prediction.confidence));
    return result;
}

void AppController::refreshCurrent()
{
    currentPrediction_ = predictionAt(QDateTime::currentDateTimeUtc());
    emit currentPredictionChanged();
}

QVariantMap AppController::predictForText(const QString &text, const QString &zone) const
{
    static const QRegularExpression format(QStringLiteral(
        "^([0-9]{4})-([0-9]{2})-([0-9]{2}) ([0-9]{2}):([0-9]{2})$"));
    const auto match = format.match(text.trimmed());
    if (!match.hasMatch()) return errorResult("invalidFormat");
    const QDate date(match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt());
    const QTime clock(match.captured(4).toInt(), match.captured(5).toInt());
    if (!date.isValid() || !clock.isValid()) return errorResult("invalidDate");
    const auto timeZone = queryZone(zone);
    if (!timeZone.isValid()) return errorResult("invalidZone");
    // Reject missing/repeated local times around DST instead of silently moving the query.
    const QDateTime time(date, clock, timeZone, QDateTime::TransitionResolution::Reject);
    if (!time.isValid()) return errorResult("invalidLocalTime");
    return predictionAt(time);
}

QString AppController::nowInput(const QString &zone) const
{
    const auto timeZone = queryZone(zone);
    return timeZone.isValid() ? QDateTime::currentDateTimeUtc().toTimeZone(timeZone)
                                  .toString("yyyy-MM-dd HH:mm") : QString{};
}

void AppController::copyText(const QString &text) const
{
    QGuiApplication::clipboard()->setText(text);
}
