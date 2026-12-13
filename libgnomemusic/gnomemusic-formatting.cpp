// SPDX-License-Identifier: GPL-3.0-or-later WITH GStreamer-exception-2008
// SPDX-FileCopyrightText: The GNOME Music developers

#include <unicode/gregocal.h>
#include <unicode/measfmt.h>
#include <unicode/numberformatter.h>
#include <unicode/smpdtfmt.h>
#include <unicode/tmutamt.h>
#include <vector>

#include "gnomemusic-formatting.h"

static gchar *
to_c_string (const icu::UnicodeString &unicode_string)
{
    auto const bytes = reinterpret_cast<const guint16 *> (unicode_string.getBuffer ());
    return g_utf16_to_utf8 (bytes, unicode_string.length (),
                            nullptr, nullptr, nullptr);
}

const int64_t SECONDS_PER_MINUTE = 60;
const int64_t MINUTES_PER_HOUR = 60;

/**
 * music_format_duration:
 * @total_seconds: duration in seconds
 * @error: #GError for error reporting, or %NULL to ignore.
 *
 * Formats @total_seconds "digital"-style according to the current
 * locale. For example, 123 seconds would be formatted as "2:03" in many
 * locales.
 *
 * Returns: (transfer full): the formatted duration
 */
gchar *
music_format_duration (int64_t total_seconds, GError **error)
{
    g_return_val_if_fail (error == nullptr || *error == nullptr, nullptr);

    if (total_seconds < 0)
        return music_format_duration (0, error);

    auto const locale = icu::Locale::getDefault ();
    auto errorCode = U_ZERO_ERROR;
    auto const format = icu::MeasureFormat{ locale, UMEASFMT_WIDTH_NUMERIC, errorCode };

    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to create a Unicode number formatter: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    auto minutes = total_seconds / SECONDS_PER_MINUTE;
    auto const seconds = total_seconds % SECONDS_PER_MINUTE;
    auto const hours = minutes / MINUTES_PER_HOUR;
    minutes = minutes % MINUTES_PER_HOUR;

    auto const seconds_value = icu::Formattable{ seconds };
    auto seconds_amount = icu::TimeUnitAmount{ seconds_value, icu::TimeUnit::UTIMEUNIT_SECOND, errorCode };
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to create a Unicode measure: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    auto const minutes_value = icu::Formattable{ minutes };
    auto const minutes_amount = icu::TimeUnitAmount{ minutes_value, icu::TimeUnit::UTIMEUNIT_MINUTE, errorCode };
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to create a Unicode measure: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    std::vector<icu::Measure> measures = { std::move (minutes_amount),
                                           std::move (seconds_amount) };

    if (hours >= 1)
        {
            auto const hours_value = icu::Formattable{ hours };
            auto hours_amount = icu::TimeUnitAmount{ hours_value, icu::TimeUnit::UTIMEUNIT_HOUR, errorCode };
            if (U_FAILURE (errorCode))
                {
                    g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                                 "Failed to create a Unicode measure: %s",
                                 u_errorName (errorCode));
                    return nullptr;
                }

            measures.insert (measures.begin (), std::move (hours_amount));
        }

    auto output = icu::UnicodeString{};
    auto fieldPosition = icu::FieldPosition{ icu::FieldPosition::DONT_CARE };
    format.formatMeasures (measures.data (), measures.size (), output,
                           fieldPosition, errorCode);
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to format duration: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    return to_c_string (output);
}

/**
 * music_format_album_duration:
 * @total_seconds: duration in seconds
 * @error: #GError for error reporting, or %NULL to ignore.
 *
 * Formats @total_seconds using spelled-out units according to the current locale.
 * Example: `14 minutes`
 *
 * Returns: (transfer full): the formatted duration
 */
gchar *
music_format_album_duration (int64_t total_seconds, GError **error)
{
    g_return_val_if_fail (error == nullptr || *error == nullptr, nullptr);

    auto const locale = icu::Locale::getDefault ();
    auto errorCode = U_ZERO_ERROR;
    auto const format = icu::MeasureFormat{ locale, UMEASFMT_WIDTH_WIDE, errorCode };

    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to create a Unicode number formatter: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    std::unique_ptr<icu::Measure> measure = nullptr;

    if (total_seconds < SECONDS_PER_MINUTE)
        {
            auto const seconds_value = icu::Formattable{ total_seconds };
            measure = std::make_unique<icu::Measure> (
                icu::TimeUnitAmount{ seconds_value, icu::TimeUnit::UTIMEUNIT_SECOND, errorCode });
            if (U_FAILURE (errorCode))
                {
                    g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                                 "Failed to create a Unicode measure: %s",
                                 u_errorName (errorCode));
                    return nullptr;
                }
        }
    else
        {
            auto const minutes_value = icu::Formattable{ total_seconds / SECONDS_PER_MINUTE };
            measure = std::make_unique<icu::Measure> (
                icu::TimeUnitAmount{ minutes_value, icu::TimeUnit::UTIMEUNIT_MINUTE, errorCode });
            if (U_FAILURE (errorCode))
                {
                    g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                                 "Failed to create a Unicode measure: %s",
                                 u_errorName (errorCode));
                    return nullptr;
                }
        }

    auto output = icu::UnicodeString{};
    auto fieldPosition = icu::FieldPosition{ icu::FieldPosition::DONT_CARE };
    format.formatMeasures (measure.get (), 1, output,
                           fieldPosition, errorCode);
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to format duration: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    return to_c_string (output);
}

/**
 * music_format_year:
 * @year: Gregorian calendar year
 * @error: #GError for error reporting, or %NULL to ignore.
 *
 * Formats @year according to the current locale.
 *
 * Returns: (transfer full): the formatted year
 */
gchar *
music_format_year (int64_t year, GError **error)
{
    g_return_val_if_fail (error == nullptr || *error == nullptr, nullptr);

    auto errorCode = U_ZERO_ERROR;
    auto const locale = icu::Locale::getDefault ();

    auto cal = std::unique_ptr<icu::Calendar> (
        icu::GregorianCalendar::createInstance (locale, errorCode));
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to create Gregorian calendar: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    cal->clear ();
    cal->set (UCAL_MONTH, UCAL_JANUARY);
    cal->set (UCAL_DATE, 1);
    cal->set (UCAL_YEAR, year);

    // Converting just a year to a different calendar doesn't make any sense
    // so we force the use of the Gregorian calendar by passing the locale here.
    auto format = std::unique_ptr<icu::DateFormat> (
        icu::DateFormat::createInstanceForSkeleton (cal->clone (), "yyyy", locale, errorCode));
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to create date format: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    auto output = icu::UnicodeString{};
    format->format (*cal, output, nullptr, errorCode);
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to format year: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    return to_c_string (output);
}

/**
 * music_format_unitless_number:
 * @number: Number
 * @error: #GError for error reporting, or %NULL to ignore.
 *
 * Formats a unitless @number according to the current locale.
 * Examples are track numbers or counts.
 *
 * Returns: (transfer full): the formatted number
 */
gchar *
music_format_unitless_number (int64_t number, GError **error)
{
    g_return_val_if_fail (error == nullptr || *error == nullptr, nullptr);

    auto errorCode = U_ZERO_ERROR;
    auto const locale = icu::Locale::getDefault ();

    auto formatter = icu::number::NumberFormatter::forSkeleton ("", errorCode);
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to create number formatter: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    auto const formatted = formatter.locale (locale).formatInt (number, errorCode);
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to format number: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    auto const string = formatted.toString (errorCode);
    if (U_FAILURE (errorCode))
        {
            g_set_error (error, MUSIC_FORMATTING_ERROR, MUSIC_FORMATTING_ERROR_OTHER,
                         "Failed to format number: %s",
                         u_errorName (errorCode));
            return nullptr;
        }

    return to_c_string (string);
}
