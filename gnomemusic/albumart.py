# Copyright 2020 The GNOME Music developers
#
# GNOME Music is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 2 of the License, or
# (at your option) any later version.
#
# GNOME Music is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License along
# with GNOME Music; if not, write to the Free Software Foundation, Inc.,
# 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
#
# The GNOME Music authors hereby grant permission for non-GPL compatible
# GStreamer plugins to be used and distributed together with GStreamer
# and GNOME Music.  This permission is above and beyond the permissions
# granted by the GPL license by which GNOME Music is covered.  If you
# modify this code, you may extend this exception to your version of the
# code, but you are not obligated to do so.  If you do not wish to do so,
# delete this exception statement from your version.

import typing

import gi
gi.require_version("MediaArt", "2.0")
from gi.repository import GLib, GObject, Gio, MediaArt

from gnomemusic.asynciolimiter import StrictLimiter
from gnomemusic.embeddedart import EmbeddedArt
from gnomemusic.utils import create_idle_task

if typing.TYPE_CHECKING:
    from gnomemusic.application import Application
    from gnomemusic.corealbum import CoreAlbum
    from gnomemusic.coregrilo import CoreGrilo


class AlbumArt(GObject.GObject):
    """AlbumArt retrieval object
    """

    _limiter = StrictLimiter(5 / 1)

    def __init__(
            self, application: Application, corealbum: CoreAlbum) -> None:
        """Initialize AlbumArt

        :param Application application: The application object
        :param CoreAlbum corealbum: The corealbum to use
        """
        super().__init__()

        self._corealbum = corealbum
        self._coregrilo: CoreGrilo = application.props.coregrilo
        self._album: str = self._corealbum.props.title
        self._artist: str = self._corealbum.props.artist
        self._embedded: EmbeddedArt | None = None

        create_idle_task(self._in_cache())

    def _on_embedded_art_found(
            self, embeddedart: EmbeddedArt, found: bool) -> None:
        if found:
            create_idle_task(self._in_cache())
        else:
            self._coregrilo.get_album_art(self._corealbum)

    async def _in_cache(self) -> None:
        success, thumb_file = MediaArt.get_file(
            self._artist, self._album, "album")
        if not success:
            return

        try:
            result = await thumb_file.query_info_async(
                Gio.FILE_ATTRIBUTE_STANDARD_TYPE, Gio.FileQueryInfoFlags.NONE,
                GLib.PRIORITY_DEFAULT_IDLE)
        except GLib.Error:
            # This indicates that the file has not been created, so
            # there is no art in the MediaArt cache.
            result = False

        if result:
            self._corealbum.props.thumbnail = thumb_file.get_uri()
        else:
            self._embedded = EmbeddedArt()
            self._embedded.connect(
                "art-found", self._on_embedded_art_found, weak=True)
            await self._limiter.wait()
            self._embedded.query(self._corealbum, self._album)
