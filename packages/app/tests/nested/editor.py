"""Test editor: one text area, contents mirrored to the file in argv[1]."""
import sys
import gi
gi.require_version("Gtk", "4.0")
from gi.repository import Gtk

def start(app):
    view = Gtk.TextView(wrap_mode=Gtk.WrapMode.WORD)
    buf = view.get_buffer()
    save = lambda *_: open(sys.argv[1], "w").write(buf.get_text(*buf.get_bounds(), True))
    buf.connect("changed", save)
    save()
    Gtk.ApplicationWindow(application=app, title="Test editor", default_width=420, default_height=300, child=view).present()

app = Gtk.Application(application_id="test.stoop.editor")
app.connect("activate", start)
app.run()
