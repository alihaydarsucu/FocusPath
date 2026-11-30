# Fake KWin scripting service for tests/kwin/run.sh.
# Minimal stand-in for KWin's scripting D-Bus API, on a private bus.
import json, subprocess, sys, time
from gi.repository import Gio, GLib
HARNESS, PLASMA = sys.argv[1], sys.argv[2]
XML = '''<node>
<interface name="org.kde.kwin.Scripting">
 <method name="loadScript"><arg type="s" direction="in"/><arg type="s" direction="in"/><arg type="i" direction="out"/></method>
 <method name="unloadScript"><arg type="s" direction="in"/><arg type="b" direction="out"/></method>
</interface>
<interface name="org.kde.kwin.Script"><method name="run"/></interface>
</node>'''
info = Gio.DBusNodeInfo.new_for_xml(XML)
bus = Gio.bus_get_sync(Gio.BusType.SESSION)
loop = GLib.MainLoop()
state = {}
log = lambda *a: print('[fake-kwin]', *a, flush=True)

def play():
    lines = subprocess.run(['node', HARNESS, state['path'], PLASMA], capture_output=True, text=True, check=True).stdout.splitlines()
    calls = [json.loads(l) for l in lines]
    log('script produced', len(calls), 'calls')
    # A different client pretending to be KWin: must be ignored.
    rogue = Gio.DBusConnection.new_for_address_sync(Gio.dbus_address_get_for_bus_sync(Gio.BusType.SESSION),
        Gio.DBusConnectionFlags.AUTHENTICATION_CLIENT | Gio.DBusConnectionFlags.MESSAGE_BUS_CONNECTION)
    seq = [(c, bus) for c in calls[:3]] + [(calls[0][:4] + ['evil', 'evil', 'EVIL WINDOW'], rogue)] + [(c, bus) for c in calls[3:]]
    def step(i=[0]):
        if i[0] >= len(seq): return False
        c, conn = seq[i[0]]; i[0] += 1
        log('Focus', c[4:], 'rogue' if conn is rogue else '')
        conn.call_sync(c[0], c[1], c[2], c[3], GLib.Variant('(sss)', tuple(c[4:])), None, 0, 1000, None)
        return True
    GLib.timeout_add(500, step)
    return False

def on_call(conn, sender, path, iface, method, params, inv):
    if method == 'loadScript':
        state['path'] = params[0]; log('loadScript', params[0], params[1]); inv.return_value(GLib.Variant('(i)', (7,)))
        conn.register_object('/Scripting/Script7' if PLASMA == '6' else '/7', info.interfaces[1], on_call, None, None)
    elif method == 'unloadScript':
        log('unloadScript', params[0]); inv.return_value(GLib.Variant('(b)', (False,)))
    elif method == 'run':
        log('run at', path); inv.return_value(None); GLib.timeout_add(100, play)

bus.register_object('/Scripting', info.interfaces[0], on_call, None, None)
Gio.bus_own_name_on_connection(bus, 'org.kde.KWin', 0, None, None)
GLib.timeout_add_seconds(15, loop.quit)
loop.run()
