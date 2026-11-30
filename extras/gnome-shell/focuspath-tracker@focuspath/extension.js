// FocusPath Tracker — GNOME Shell extension
//
// On Wayland, applications cannot ask which window is focused; only the
// compositor knows. This extension publishes that single piece of
// information on the session bus so FocusPath can log focus sessions:
//
//   bus name   io.github.alihaydarsucu.FocusPath.Tracker
//   object     /io/github/alihaydarsucu/FocusPath/Tracker
//   method     GetFocus() -> (app_id, app_name, wm_class, title)
//   signal     FocusChanged(app_id, app_name, wm_class, title)
//
// The signal fires when focus moves to another window and when the focused
// window's title changes. When nothing is focused (overview, lock screen)
// all four strings are empty.

import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import Shell from 'gi://Shell';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';

const BUS_NAME = 'io.github.alihaydarsucu.FocusPath.Tracker';
const OBJECT_PATH = '/io/github/alihaydarsucu/FocusPath/Tracker';
const IFACE_XML = `
<node>
  <interface name="${BUS_NAME}">
    <method name="GetFocus">
      <arg type="s" direction="out" name="app_id"/>
      <arg type="s" direction="out" name="app_name"/>
      <arg type="s" direction="out" name="wm_class"/>
      <arg type="s" direction="out" name="title"/>
    </method>
    <signal name="FocusChanged">
      <arg type="s" name="app_id"/>
      <arg type="s" name="app_name"/>
      <arg type="s" name="wm_class"/>
      <arg type="s" name="title"/>
    </signal>
    <property name="Version" type="u" access="read"/>
  </interface>
</node>`;

export default class FocusPathTrackerExtension extends Extension {
    enable() {
        this._windowTracker = Shell.WindowTracker.get_default();
        this._window = null;
        this._titleId = 0;
        this._last = null;

        this._dbus = Gio.DBusExportedObject.wrapJSObject(IFACE_XML, this);
        this._dbus.export(Gio.DBus.session, OBJECT_PATH);
        this._nameId = Gio.bus_own_name_on_connection(
            Gio.DBus.session, BUS_NAME, Gio.BusNameOwnerFlags.REPLACE, null, null);

        this._focusId = global.display.connect('notify::focus-window', () => this._onFocusWindow());
        this._onFocusWindow();
    }

    disable() {
        global.display.disconnect(this._focusId);
        this._watchWindow(null);
        Gio.bus_unown_name(this._nameId);
        this._dbus.unexport();
        this._dbus = null;
        this._windowTracker = null;
        this._last = null;
    }

    get Version() {
        return 1;
    }

    GetFocus() {
        return this._info();
    }

    _info() {
        const win = this._window;
        if (!win)
            return ['', '', '', ''];
        // Windows without a .desktop file get a per-session id like
        // "window:12"; it is meaningless across sessions, so leave it empty
        // and let FocusPath match on the WM class instead.
        const app = this._windowTracker.get_window_app(win);
        const real = app && !app.is_window_backed();
        return [
            real ? app.get_id() : '',
            real ? app.get_name() : '',
            win.get_wm_class() ?? '',
            win.get_title() ?? '',
        ];
    }

    _watchWindow(win) {
        if (this._window && this._titleId)
            this._window.disconnect(this._titleId);
        this._titleId = 0;
        this._window = win;
        if (win)
            this._titleId = win.connect('notify::title', () => this._emitIfChanged());
    }

    _onFocusWindow() {
        this._watchWindow(global.display.focus_window);
        this._emitIfChanged();
    }

    _emitIfChanged() {
        const info = this._info();
        const key = info.join('\u0001');
        if (key === this._last)
            return;
        this._last = key;
        this._dbus?.emit_signal('FocusChanged', new GLib.Variant('(ssss)', info));
    }
}
