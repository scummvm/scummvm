#!/usr/bin/env python3

# Inspect and author ScummVM Event Recorder files (the PBCK format written by
# common/recorderfile.cpp).
#
#   event_recorder_tool.py info FILE
#   event_recorder_tool.py splice BASELINE SCRIPT OUTPUT [--set KEY=VALUE] [--tail MS] [--keep-checks]
#   event_recorder_tool.py roundtrip FILE
#
# "splice" takes a baseline recording (a headless run without any input, see
# HEADLESS.md) and inserts the input events and screenshot commands listed in
# SCRIPT at the requested game times. Script lines look like:
#
#   1000  move 320 240
#   +500  click 100 200          # button down, 100 ms hold, button up
#   +0    key a                 # with modifiers: key alt+s, key ctrl+f5
#   +2000 shot after_click       # saves <screenshotpath>/after_click.png
#   +0    shotov dialog          # the GUI overlay (a modal dialog) as <screenshotpath>/dialog.png
#   +0    modal on               # the recorder stays active inside modal dialogs (input and time
#                                # reach them); "modal off" restores the default
#
# The time is milliseconds of game (recorder) time, absolute or, with a
# leading '+', relative to the previous line.

import argparse
import gzip
import struct
import sys

EV_KEYDOWN = 1
EV_KEYUP = 2
EV_MOUSEMOVE = 3
EV_LBUTTONDOWN = 4
EV_LBUTTONUP = 5
EV_RBUTTONDOWN = 6
EV_RBUTTONUP = 7
EV_MBUTTONDOWN = 13
EV_MBUTTONUP = 14
EV_QUIT = 10

MOUSE_TYPES = {3, 4, 5, 6, 7, 8, 9, 13, 14, 30, 31, 32, 33}
CUSTOM_TYPES = {18, 19, 20, 21}
JOY_TYPES = {24, 25, 26}

RT_NORMAL = 0
RT_TIMER = 1
RT_TIMEDATE = 2
RT_SCREENUPDATE = 3
RT_POLL = 4
RT_RAW_INPUT = 5   # input that playback still has to pass through the keymapper

KIND_NAMES = {RT_NORMAL: "event", RT_TIMER: "timer", RT_TIMEDATE: "timedate",
              RT_SCREENUPDATE: "screenupdate", RT_POLL: "poll"}

MAX_RECORDS_PER_CHUNK = 10000

KEY_NAMES = {
	"backspace": 8, "tab": 9, "return": 13, "enter": 13, "escape": 27, "esc": 27,
	"space": 32, "delete": 127, "lshift": 304, "lctrl": 306, "lalt": 308, "up": 273, "down": 274, "right": 275, "left": 276,
}
MODIFIERS = {"ctrl": 1, "alt": 2, "shift": 4, "meta": 8}   # Common::KBD_*
for _i in range(1, 13):
	KEY_NAMES["f%d" % _i] = 281 + _i


class Record:
	def __init__(self, kind, raw, time=0, etype=None):
		self.kind = kind
		self.raw = raw
		self.time = time
		self.etype = etype


class Item:
	"""A body item: either an event record or a raw chunk (checks, SHOT)."""
	def __init__(self, record=None, chunk=None):
		self.record = record
		self.chunk = chunk


class RecorderFile:
	def __init__(self):
		self.version = 2
		self.header_chunks = []   # [(tag, payload)] for HEAD/HASH/RAND/SCRN/SAVE kept as is
		self.settings = []        # [(key, value)] in file order
		self.items = []

	@staticmethod
	def load(path):
		with open(path, "rb") as f:
			data = f.read()
		if data[:2] == b"\x1f\x8b":
			data = gzip.decompress(data)
		rf = RecorderFile()
		rf._parse(data)
		return rf

	def _parse(self, d):
		pos = 0
		if d[0:4] != b"PBCK":
			raise ValueError("not a recorder file (bad signature)")
		pos = 8
		if d[pos:pos + 4] != b"VERS":
			raise ValueError("missing version chunk")
		self.version = struct.unpack_from(">I", d, pos + 8)[0]
		if self.version != 2:
			raise ValueError("unsupported record version %d" % self.version)
		pos += 12
		# Header sections: the length of a section covers its children.
		while pos + 8 <= len(d):
			tag = d[pos:pos + 4]
			if tag in (b"EVNT", b"THMB", b"MD5 ", b"SHOT", b"OSHT", b"MODL"):
				break
			length = struct.unpack_from(">I", d, pos + 4)[0]
			payload = d[pos + 8:pos + 8 + length]
			if tag == b"SETT":
				self._parse_settings(payload)
			else:
				self.header_chunks.append((tag, payload))
			pos += 8 + length
		self._parse_body(d, pos)

	def _parse_settings(self, payload):
		p = 0
		while p < len(payload):
			tag, length = payload[p:p + 4], struct.unpack_from(">I", payload, p + 4)[0]
			if tag != b"SREC":
				raise ValueError("bad settings record")
			rec = payload[p + 8:p + 8 + length]
			klen = struct.unpack_from(">I", rec, 4)[0]
			key = rec[8:8 + klen].decode("utf-8")
			vlen = struct.unpack_from(">I", rec, 8 + klen + 4)[0]
			value = rec[8 + klen + 8:8 + klen + 8 + vlen].decode("utf-8")
			self.settings.append((key, value))
			p += 8 + length

	def _parse_body(self, d, pos):
		while pos + 8 <= len(d):
			tag = d[pos:pos + 4]
			length = struct.unpack_from(">I", d, pos + 4)[0]
			if tag == b"EVNT":
				self._parse_events(d[pos + 8:pos + 8 + length])
				pos += 8 + length
			elif tag == b"THMB":
				# thumbnail: its length field includes the 8 byte header
				self.items.append(Item(chunk=(b"THMB", d[pos + 8:pos + length])))
				pos += length
			else:
				self.items.append(Item(chunk=(tag, d[pos + 8:pos + 8 + length])))
				pos += 8 + length

	def _parse_events(self, ev):
		q = 0
		while q < len(ev):
			start = q
			rt = ev[q]
			q += 1
			if rt in (RT_TIMER, RT_SCREENUPDATE, RT_POLL):
				t = struct.unpack_from(">I", ev, q)[0]
				q += 4
				self.items.append(Item(record=Record(rt, ev[start:q], t)))
				continue
			if rt == RT_TIMEDATE:
				q += 28
				self.items.append(Item(record=Record(rt, ev[start:q])))
				continue
			etype = struct.unpack_from(">I", ev, q)[0]
			if etype == EV_KEYDOWN:
				size, toff = 16, 9
			elif etype == EV_KEYUP:
				size, toff = 15, 4
			elif etype in MOUSE_TYPES or etype in CUSTOM_TYPES or etype in JOY_TYPES:
				size, toff = 12, 4
			else:
				size, toff = 8, 4
			t = struct.unpack_from(">I", ev, q + toff)[0]
			q += size
			self.items.append(Item(record=Record(RT_NORMAL, ev[start:q], t, etype)))

	def save(self, path):
		out = bytearray()
		out += b"PBCK" + struct.pack(">I", 0)
		out += b"VERS" + struct.pack(">II", 4, self.version)
		# same section order as PlaybackFile::dumpHeaderToFile()
		for wanted in (b"HEAD", b"HASH", b"RAND", b"SETT", b"SCRN", b"SAVE"):
			if wanted == b"SETT":
				out += self._settings_chunk()
				continue
			for tag, payload in self.header_chunks:
				if tag == wanted:
					out += tag + struct.pack(">I", len(payload)) + payload
		pending = bytearray()
		count = 0

		def flush():
			nonlocal pending, count
			if count:
				out.extend(b"EVNT" + struct.pack(">I", len(pending)) + pending)
			pending = bytearray()
			count = 0

		for item in self.items:
			if item.record is not None:
				pending += item.record.raw
				count += 1
				if count == MAX_RECORDS_PER_CHUNK:
					flush()
			else:
				flush()
				tag, payload = item.chunk
				if tag == b"THMB":
					out += tag + struct.pack(">I", len(payload) + 8) + payload
				else:
					out += tag + struct.pack(">I", len(payload)) + payload
		flush()
		with open(path, "wb") as f:
			f.write(gzip.compress(bytes(out), mtime=0))

	def _settings_chunk(self):
		body = bytearray()
		for key, value in self.settings:
			k, v = key.encode("utf-8"), value.encode("utf-8")
			rec = b"SKEY" + struct.pack(">I", len(k)) + k + b"SVAL" + struct.pack(">I", len(v)) + v
			body += b"SREC" + struct.pack(">I", len(rec)) + rec
		return b"SETT" + struct.pack(">I", len(body)) + bytes(body)


def mouse_record(etype, x, y, t):
	raw = bytes([RT_RAW_INPUT]) + struct.pack(">IIhh", etype, t, x, y)
	return Record(RT_NORMAL, raw, t, etype)


def key_record(down, keycode, ascii_code, t, flags=0):
	if down:
		raw = bytes([RT_RAW_INPUT]) + struct.pack(">IBIiHB", EV_KEYDOWN, 0, t, keycode, ascii_code, flags)
		return Record(RT_NORMAL, raw, t, EV_KEYDOWN)
	raw = bytes([RT_RAW_INPUT]) + struct.pack(">IIiHB", EV_KEYUP, t, keycode, ascii_code, flags)
	return Record(RT_NORMAL, raw, t, EV_KEYUP)


def quit_record(t):
	raw = bytes([RT_RAW_INPUT]) + struct.pack(">II", EV_QUIT, t)
	return Record(RT_NORMAL, raw, t, EV_QUIT)


CHUNK_KINDS = {"shot": b"SHOT", "shotov": b"OSHT", "modal": b"MODL"}


class Step:
	def __init__(self, time, kind, builder=None, name=None):
		self.time = time
		self.kind = kind          # "input" or "shot"
		self.builder = builder    # callable(t) -> [Record]
		self.name = name


def parse_script(path):
	steps = []
	last = 0
	with open(path, encoding="utf-8") as f:
		for lineno, line in enumerate(f, 1):
			line = line.split("#", 1)[0].strip()
			if not line:
				continue
			words = line.split()
			if len(words) < 2:
				raise ValueError("%s:%d: expected '<time> <command> ...'" % (path, lineno))
			tok = words[0]
			t = last + int(tok[1:]) if tok.startswith("+") else int(tok)
			if t < last:
				raise ValueError("%s:%d: time goes backwards" % (path, lineno))
			last = t
			try:
				steps.extend(make_steps(t, words[1], words[2:]))
			except (ValueError, IndexError, KeyError) as e:
				raise ValueError("%s:%d: bad command '%s' (%s)" % (path, lineno, line, e))
	steps.sort(key=lambda s: s.time)   # stable: keeps script order for equal times
	return steps


BUTTONS = {"left": (EV_LBUTTONDOWN, EV_LBUTTONUP), "right": (EV_RBUTTONDOWN, EV_RBUTTONUP),
           "middle": (EV_MBUTTONDOWN, EV_MBUTTONUP)}


def make_steps(t, cmd, args):
	if cmd == "move":
		x, y = int(args[0]), int(args[1])
		return [Step(t, "input", lambda tt: [mouse_record(EV_MOUSEMOVE, x, y, tt)])]
	if cmd in ("click", "down", "up"):
		x, y = int(args[0]), int(args[1])
		button = "left"
		hold = 100
		still = False
		for a in args[2:]:
			if a in BUTTONS:
				button = a
			elif a == "still":
				still = True   # a press without the mouse move before it
			else:
				hold = int(a)
		down, up = BUTTONS[button]
		steps = []
		if cmd in ("click", "down"):
			steps.append(Step(t, "input", lambda tt: ([] if still else [mouse_record(EV_MOUSEMOVE, x, y, tt)]) + [mouse_record(down, x, y, tt)]))
		if cmd == "click":
			steps.append(Step(t + hold, "input", lambda tt: [mouse_record(up, x, y, tt)]))
		if cmd == "up":
			steps.append(Step(t, "input", lambda tt: [mouse_record(up, x, y, tt)]))
		return steps
	if cmd == "key":
		name = args[0]
		hold = int(args[1]) if len(args) > 1 else 50
		flags = 0
		if len(name) > 1:
			*modifiers, name = name.split("+")
			for m in modifiers:
				flags |= MODIFIERS[m.lower()]
		if name.lower() in KEY_NAMES:
			keycode = KEY_NAMES[name.lower()]
			ascii_code = keycode if keycode < 128 else 0
		elif len(name) == 1:
			keycode = ord(name.lower())
			ascii_code = ord(name.upper() if flags & MODIFIERS["shift"] else name)
		else:
			raise ValueError("unknown key '%s'" % name)
		return [Step(t, "input", lambda tt: [key_record(True, keycode, ascii_code, tt, flags)]),
		        Step(t + hold, "input", lambda tt: [key_record(False, keycode, ascii_code, tt, flags)])]
	if cmd == "shot":
		name = args[0]
		if "/" in name or "\\" in name:
			raise ValueError("screenshot names must not contain a path")
		return [Step(t, "shot", name=name)]
	if cmd == "shotov":
		name = args[0]
		if "/" in name or "\\" in name:
			raise ValueError("screenshot names must not contain a path")
		return [Step(t, "shotov", name=name)]
	if cmd == "modal":
		if not args or args[0] not in ("on", "off"):
			raise ValueError("modal needs on or off")
		return [Step(t, "modal", name=args[0])]
	if cmd == "quit":
		return [Step(t, "input", lambda tt: [quit_record(tt)])]
	raise ValueError("unknown command '%s'" % cmd)


def splice(rf, steps, tail, keep_checks):
	steps = sorted(steps, key=lambda s: s.time)
	last_time = steps[-1].time if steps else 0
	out = []
	queue = list(steps)
	for item in rf.items:
		if item.record is None:
			if item.chunk[0] in (b"MD5 ", b"THMB") and not keep_checks:
				continue
			if item.chunk[0] in (b"SHOT", b"OSHT", b"MODL"):
				continue
			out.append(item)
			continue
		r = item.record
		if r.kind == RT_POLL:
			while queue and queue[0].kind == "input" and queue[0].time <= r.time:
				for rec in queue.pop(0).builder(r.time):
					out.append(Item(record=rec))
		out.append(item)
		if r.kind == RT_SCREENUPDATE:
			while queue and queue[0].kind in CHUNK_KINDS and queue[0].time <= r.time:
				step = queue.pop(0)
				out.append(Item(chunk=(CHUNK_KINDS[step.kind], step.name.encode("utf-8"))))
		if not queue and r.kind in (RT_TIMER, RT_SCREENUPDATE, RT_POLL) and r.time >= last_time + tail:
			break
	if queue:
		raise ValueError("baseline ends at game time %d ms, before the step at %d ms; "
		                 "record a longer baseline" % (max(i.record.time for i in rf.items if i.record), queue[0].time))
	rf.items = out


def describe(rf):
	print("version:", rf.version)
	for tag, payload in rf.header_chunks:
		if tag == b"SCRN":
			print("mouse positions in a %dx%d screen" % struct.unpack_from(">hh", payload))
		else:
			print("section %s: %d bytes" % (tag.decode(), len(payload)))
	for key, value in rf.settings:
		print("  setting %s = %s" % (key, value))
	kinds = {}
	last_time = 0
	shots = []
	checks = 0
	for item in rf.items:
		if item.record is not None:
			kinds[item.record.kind] = kinds.get(item.record.kind, 0) + 1
			if item.record.kind != RT_TIMEDATE:
				last_time = max(last_time, item.record.time)
		elif item.chunk[0] in (b"SHOT", b"OSHT", b"MODL"):
			label = {b"SHOT": "screenshot", b"OSHT": "overlay screenshot", b"MODL": "modal"}[item.chunk[0]]
			shots.append((label, item.chunk[1].decode("utf-8"), last_time))
		elif item.chunk[0] == b"MD5 ":
			checks += 1
	for kind, count in sorted(kinds.items()):
		print("records %-12s %d" % (KIND_NAMES.get(kind, kind), count))
	print("duration: %d ms of game time" % last_time)
	print("screenshot checks (MD5): %d" % checks)
	for label, name, t in shots:
		print("%s command: %s (after game time %d ms)" % (label, name, t))


def main():
	ap = argparse.ArgumentParser(description="Inspect and author ScummVM Event Recorder files.")
	sub = ap.add_subparsers(dest="cmd", required=True)
	p = sub.add_parser("info")
	p.add_argument("file")
	p = sub.add_parser("roundtrip")
	p.add_argument("file")
	p = sub.add_parser("splice")
	p.add_argument("baseline")
	p.add_argument("script")
	p.add_argument("output")
	p.add_argument("--set", action="append", default=[], metavar="KEY=VALUE",
	               help="override or add a game setting stored in the record header")
	p.add_argument("--tail", type=int, default=1000,
	               help="game ms to keep after the last step (default 1000)")
	p.add_argument("--keep-checks", action="store_true",
	               help="keep the baseline's own screenshot MD5 checks")
	args = ap.parse_args()

	try:
		rf = RecorderFile.load(args.file if args.cmd != "splice" else args.baseline)
		if args.cmd == "info":
			describe(rf)
		elif args.cmd == "roundtrip":
			import tempfile, os
			tmp = tempfile.mkdtemp()
			out = os.path.join(tmp, "rt.rec")
			rf.save(out)
			a = open(args.file, "rb").read()
			a = gzip.decompress(a) if a[:2] == b"\x1f\x8b" else a
			b = gzip.decompress(open(out, "rb").read())
			print("identical" if a == b else "DIFFERENT (%d vs %d bytes)" % (len(a), len(b)))
			sys.exit(0 if a == b else 1)
		else:
			for kv in args.set:
				key, _, value = kv.partition("=")
				for i, (k, _v) in enumerate(rf.settings):
					if k == key:
						rf.settings[i] = (key, value)
						break
				else:
					rf.settings.append((key, value))
			splice(rf, parse_script(args.script), args.tail, args.keep_checks)
			rf.save(args.output)
			print("wrote %s" % args.output)
	except (ValueError, OSError) as e:
		print("error: %s" % e, file=sys.stderr)
		sys.exit(1)


if __name__ == "__main__":
	main()
