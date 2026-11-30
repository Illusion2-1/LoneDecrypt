#include "app_controller.hpp"
#include <QClipboard>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QTimeZone>
#include <array>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("LoneDecryptTests");
    QCoreApplication::setApplicationName("Controller");
    QTemporaryDir config;
    if (!config.isValid()) return EXIT_FAILURE;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, config.path());
    try {
        {
            AppController controller;
            require(controller.language() == "zh" && !controller.minimalMode(), "First-launch defaults");
            const auto utc = controller.predictForText("2026-11-28 10:30", "utc");
            const auto beijing = controller.predictForText("2026-11-28 18:30", "beijing");
            require(utc == beijing, "Offset-equivalent instants must match");
            const lonedecrypt::core::ExpiryPredictor predictor(lonedecrypt::core::bundled_expiries());
            const auto target = QDateTime::fromString("2026-11-28T10:30:00Z", Qt::ISODate);
            const auto expected = predictor.predict(lonedecrypt::core::UtcTime{std::chrono::seconds{target.toSecsSinceEpoch()}});
            const auto codes = utc.value("codes").toList();
            require(expected.codes() && codes.size() == 3, "Known date returns three codes");
            require(codes[0].toString() == QString::fromStdString(expected.codes()->alpha)
                    && codes[1].toString() == QString::fromStdString(expected.codes()->bravo)
                    && codes[2].toString() == QString::fromStdString(expected.codes()->charlie), "Bridge matches core");
            // The same archive traverses all three tiers in the first two days of 2025.
            for (const auto &[text, tier] : std::array{
                     std::pair{"2025-01-01 00:00", "low"}, std::pair{"2025-01-01 12:00", "medium"},
                     std::pair{"2025-01-02 00:00", "high"}}) {
                const auto isoTime = QString(text).replace(' ', 'T') + ":00Z";
                const auto seconds = QDateTime::fromString(isoTime, Qt::ISODate).toSecsSinceEpoch();
                const auto source = predictor.predict(lonedecrypt::core::UtcTime{std::chrono::seconds{seconds}});
                const auto confidence = controller.predictForText(text, "utc").value("confidence").toMap();
                const auto rate = confidence.value("historicalHitRate").toMap();
                require(source.confidence && source.confidence->historical_hit_rate, "Expected calibrated answer");
                const auto &reference = *source.confidence->historical_hit_rate;
                require(confidence.value("tier") == tier
                        && confidence.value("hoursSinceStart") == source.confidence->hours_since_start
                        && rate.value("percent") == reference.percent && rate.value("isoYear") == reference.iso_year
                        && rate.value("weeks").toInt() == static_cast<int>(reference.weeks), "Expose core confidence and its reference");
            }
            const auto early = controller.predictForText("2022-07-04 12:00", "utc").value("confidence").toMap();
            require(early.contains("tier") && !early.contains("historicalHitRate"), "Tier available before calibration");
            for (const auto &[text, status] : std::array{
                     std::pair{"2019-01-01 00:00", "noEvidence"}, std::pair{"2025-01-07 00:00", "ambiguous"}}) {
                const auto missing = controller.predictForText(text, "utc");
                require(missing.value("status") == status && missing.value("codes").toList().isEmpty()
                        && !missing.contains("confidence"), "Preserve abstention reason without confidence or codes");
            }
            // Exercise code strings containing leading zeroes using the bundled history.
            for (const auto &record : predictor.history()) {
                if (record.codes.alpha.front() != '0' && record.codes.bravo.front() != '0'
                    && record.codes.charlie.front() != '0') continue;
                const auto time = QDateTime::fromSecsSinceEpoch(record.expires_at.time_since_epoch().count(), QTimeZone::UTC).addDays(-2);
                const auto result = controller.predictForText(time.toString("yyyy-MM-dd HH:mm"), "utc");
                if (result.value("status") == "predicted") {
                    for (const auto &code : result.value("codes").toList())
                        require(code.toString().size() == 8, "Keep eight digits including leading zeroes");
                }
            }
            for (const auto &text : {"2026-02-30 12:00", "2026-11-28 25:00", "not a date", "2018-12-31 23:59"})
                require(controller.predictForText(text, "utc").value("codes").toList().isEmpty(), "Invalid input never yields stale codes");
            require(controller.predictForText("2026-11-28 10:30", "invalid").value("status") == "invalidZone", "Reject invalid zone");
            // Unix honors the test's TZ override; Windows uses the OS time zone.
            if (QTimeZone::systemTimeZone().id() == "America/New_York") {
                require(controller.predictForText("2026-03-08 02:30", "local").value("status") == "invalidLocalTime", "Reject missing DST time");
                require(controller.predictForText("2026-11-01 01:30", "local").value("status") == "invalidLocalTime", "Reject repeated DST time");
            }
            controller.copyText("00123456");
            require(QGuiApplication::clipboard()->text() == "00123456", "Clipboard preserves leading zeroes");
            controller.setLanguage("en");
            controller.setLanguage("unsupported");
            controller.setMinimalMode(true);
            controller.setScreenTexture(false);
            require(controller.settingsSaved(), "Settings saved successfully");
        }
        AppController reloaded;
        require(reloaded.language() == "en" && reloaded.minimalMode() && !reloaded.screenTexture(), "Settings survive controller restart");
        std::cout << "PASS: core bridge, time zones, DST, validation, clipboard, persisted settings\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
