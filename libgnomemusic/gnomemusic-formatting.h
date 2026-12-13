// SPDX-License-Identifier: GPL-3.0-or-later WITH GStreamer-exception-2008
// SPDX-FileCopyrightText: The GNOME Music developers

#pragma once

#include <glib-object.h>

G_BEGIN_DECLS

typedef enum /*< skip >*/
{
    MUSIC_FORMATTING_ERROR_OTHER,
    /*< private >*/
    MUSIC_FORMATTING_ERROR_LAST,
} MusicFormattingError;

#define MUSIC_FORMATTING_ERROR (music_formatting_error_quark ())

GQuark music_formatting_error_quark (void);

gchar *music_format_duration (int64_t total_seconds, GError **error);

gchar *music_format_album_duration (int64_t total_seconds, GError **error);

gchar *music_format_year (int64_t year, GError **error);

gchar *music_format_unitless_number (int64_t number, GError **error);

G_END_DECLS
