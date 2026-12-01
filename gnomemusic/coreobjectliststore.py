# SPDX-License-Identifier: GPL-2.0-or-later WITH GStreamer-exception-2008
# SPDX-FileCopyrightText: Copyright the GNOME Music authors

from gi.repository import Gio, GObject


class CoreObjectListStore(GObject.Object, Gio.ListModel):
    """A list store that also allows cheap lookups by id.
    """
    def __init__(self, item_type: GObject.Type):
        super().__init__()
        self._inner = Gio.ListStore.new(item_type)
        self._inner.connect('items-changed', self._on_items_changed)
        self._items_by_id = {}

    def readonly(self) -> Gio.ListModel:
        """Returns the underlying list model for read access"""
        return self._inner

    def get(self, id: str) -> GObject.Object | None:
        return self._items_by_id.get(id)

    def __getitem__(self, id: str) -> GObject.Object:
        return self._items_by_id[id]

    def append(self, item: GObject.Object) -> None:
        self._items_by_id[item.props.id] = item
        self._inner.append(item)

    def extend(self, items: list[GObject.Object]) -> None:
        for item in items:
            self._items_by_id[item.props.id] = item
        self._inner.splice(self._inner.get_n_items(), 0, items)

    def remove_by_id(self, id: str) -> GObject.Object | None:
        if item := self._items_by_id.get(id):
            del self._items_by_id[id]
            found, position = self._inner.find_with_equal_func(
                item, lambda x, y: x.props.id == y.props.id)
            if found:
                item = self._inner.get_item(position)
                self._inner.remove(position)
            return item

    def do_get_item(self, position: int) -> GObject.Object:
        return self._inner.get_item(position)

    def do_get_item_type(self) -> GObject.Type:
        return self._inner.get_item_type()

    def do_get_n_items(self) -> int:
        return self._inner.get_n_items()

    def _on_items_changed(
            self, _store: Gio.ListStore,
            position: int, removed: int, added: int) -> None:
        self.emit('items-changed', position, removed, added)
