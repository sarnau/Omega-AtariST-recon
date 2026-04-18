"""Tiny stdlib HTTP server that exposes the OMEGA simulation as a
streamable web preview.

The server is intentionally minimal: ``http.server`` from the standard
library, no Flask, no extra dependencies. It is meant for two callers:

1. The local desktop user who runs ``python main.py --web`` and opens
   the printed URL in a browser.
2. The Claude Code Preview integration (the ``mcp__Claude_Preview__*``
   tools), which can point at ``http://127.0.0.1:<port>/`` to render
   the live battle inside the Claude Code UI without needing SDL2.

Architecture
------------
A background thread owns the simulation: it advances the VM by
``ticks_per_frame`` ticks, asks the :class:`WebRenderer` to draw a
fresh PNG, swaps it into a thread-safe slot, and then sleeps the
target frame interval. HTTP requests just pull whatever PNG is
currently in the slot, so the request handler never blocks the VM
(and the VM never blocks on the network).

Endpoints
---------
``GET /``           HTML viewer that polls ``/frame.png`` on a timer.
``GET /frame.png``  Latest rendered frame as a PNG.
``GET /state.json`` Lightweight battle status (winner, idle counter,
                    tick number) used by the viewer to overlay text.
``POST /control``   Body: ``action=pause|resume|toggle_satellite|
                    toggle_code|track_next|faster|slower``. Toggles
                    simulation flags from the browser's keyboard
                    handler.
"""

from __future__ import annotations

import json
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs


_INDEX_HTML = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>OMEGA Battle Simulator</title>
<style>
  html, body { margin: 0; padding: 0; background: #000; color: #ddd;
               font-family: -apple-system, system-ui, sans-serif; }
  .stage { display: flex; flex-direction: column; align-items: center;
           padding: 12px; gap: 8px; }
  img { image-rendering: pixelated; image-rendering: crisp-edges;
        max-width: 100%; height: auto; display: block;
        box-shadow: 0 0 12px #000; }
  .hud { font-size: 12px; opacity: 0.85; text-align: center; }
  .keys { font-size: 11px; opacity: 0.6; }
  .controls { display: flex; gap: 8px; }
  .controls button {
    font: inherit; font-size: 12px; padding: 6px 12px;
    background: #1b2a1b; color: #cde6cd; border: 1px solid #4a6a4a;
    border-radius: 4px; cursor: pointer;
  }
  .controls button:hover { background: #223522; }
  .controls button.on { background: #3c7a3c; color: #f0fff0; border-color: #8dd48d; }
  .controls button.hidden { display: none; }
</style>
</head>
<body>
  <div class="stage">
    <img id="frame" alt="OMEGA frame">
    <div class="hud" id="hud">loading…</div>
    <div class="controls">
      <button id="btnCode" class="hidden" onclick="send('toggle_code')">
        CODE: OFF
      </button>
    </div>
    <div class="keys">
      Space = pause/resume &nbsp;·&nbsp; Tab = next tank
      &nbsp;·&nbsp; S = satellite &nbsp;·&nbsp; C = code view
      &nbsp;·&nbsp; +/- = speed
    </div>
  </div>
<script>
  const frameImg = document.getElementById('frame');
  const hud = document.getElementById('hud');
  const btnCode = document.getElementById('btnCode');
  let inflight = false;
  let lastTick = 0;

  async function pull() {
    if (inflight) return;
    inflight = true;
    try {
      const ts = Date.now();
      frameImg.src = '/frame.png?t=' + ts;
      const r = await fetch('/state.json');
      if (r.ok) {
        const j = await r.json();
        const fps = j.tick - lastTick;
        lastTick = j.tick;
        hud.textContent =
          `tick=${j.tick}  active=${j.active}/${j.total}  ` +
          `teams=${j.teams_alive}  ` +
          (j.paused ? '[PAUSED]  ' : '') +
          (j.winner ? `WINNER: ${j.winner}` : '');
        // Only expose the Code button when the server was started
        // with --show-code (otherwise clicking it would be a no-op).
        if (j.code_available) {
          btnCode.classList.remove('hidden');
          btnCode.textContent = j.show_code ? 'CODE: ON' : 'CODE: OFF';
          btnCode.classList.toggle('on', !!j.show_code);
        } else {
          btnCode.classList.add('hidden');
        }
      }
    } catch (e) {
      hud.textContent = 'connection error';
    } finally {
      inflight = false;
    }
  }
  setInterval(pull, 100);
  pull();

  async function send(action) {
    await fetch('/control', {
      method: 'POST',
      headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body: 'action=' + encodeURIComponent(action),
    });
  }
  document.addEventListener('keydown', (ev) => {
    if (ev.key === ' ') { send('toggle_pause'); ev.preventDefault(); }
    else if (ev.key === 'Tab') { send('track_next'); ev.preventDefault(); }
    else if (ev.key === 's' || ev.key === 'S') { send('toggle_satellite'); }
    else if (ev.key === 'c' || ev.key === 'C') { send('toggle_code'); }
    else if (ev.key === '+' || ev.key === '=') { send('faster'); }
    else if (ev.key === '-') { send('slower'); }
  });
</script>
</body>
</html>
"""


class _SimRunner:
    """Owns the simulation thread and the latest rendered frame.

    Thread model: a single ``_loop`` thread advances the VM and renders
    a fresh frame at most every ``frame_interval`` seconds. HTTP
    request handlers read the latest PNG / JSON snapshot under
    ``self._lock``. The simulation never blocks on a network call,
    and request handlers never block on the VM beyond a short copy.
    """

    def __init__(self, state, renderer, run_one_tick,
                 ticks_per_frame=5, frame_interval=0.05,
                 advance_battle=None):
        self.state = state
        self.renderer = renderer
        self.run_one_tick = run_one_tick
        self.ticks_per_frame = ticks_per_frame
        self.frame_interval = frame_interval

        self.paused = False
        self.battle_over = False
        self.winner = None
        self.tick_count = 0
        self.battle_index = 0
        # Factory called as ``advance_battle(current_index)`` when the
        # current battle ends. Returns a new SimState for the next
        # battle or ``None`` to stop advancing (and leave the winner
        # screen up). If ``None`` is passed in, the server only ever
        # runs one battle — matching the pre-multi-battle behavior.
        self._advance_battle = advance_battle
        # Frames to linger on the winner screen before auto-advancing
        # to the next battle. At frame_interval=0.05 (20 FPS), this is
        # about 2 seconds — long enough to read the outcome.
        self._post_battle_frames = 0
        self._post_battle_budget = 40

        self._frame_png = b''
        self._lock = threading.Lock()
        self._stop = threading.Event()
        self._thread = None

    def start(self):
        # Render an initial frame so the first HTTP hit doesn't 404.
        with self._lock:
            self._frame_png = self.renderer.render_frame_png()
        self._thread = threading.Thread(target=self._loop, name='omega-sim',
                                        daemon=True)
        self._thread.start()

    def stop(self):
        self._stop.set()
        if self._thread:
            self._thread.join(timeout=1.0)

    def _loop(self):
        next_tick = time.monotonic()
        while not self._stop.is_set():
            if not self.paused and not self.battle_over:
                for _ in range(self.ticks_per_frame):
                    self.run_one_tick(self.state)
                    self.tick_count += 1
                    winner_team = self.state.battle_winner()
                    if winner_team != 0:
                        self.battle_over = True
                        self._post_battle_frames = 0
                        if winner_team < 0:
                            self.winner = 'Draw'
                        else:
                            survivors = [t.name for t in self.state.tanks
                                         if not t.is_dead and t.team == winner_team]
                            self.winner = (f'Team {winner_team}: '
                                           f'{", ".join(survivors)}')
                        break
            elif self.battle_over and self._advance_battle is not None:
                # Linger on the winner screen, then try to advance.
                # ``advance_battle`` may return ``None`` when the
                # lineup is exhausted, in which case we stay paused
                # on the final result indefinitely.
                self._post_battle_frames += 1
                if self._post_battle_frames >= self._post_battle_budget:
                    new_state = self._advance_battle(self.battle_index)
                    if new_state is not None:
                        self.state = new_state
                        self.renderer.state = new_state
                        self.battle_index += 1
                        self.battle_over = False
                        self.winner = None
                        self.tick_count = 0
                        self._post_battle_frames = 0
                    else:
                        # Suppress further advance attempts so we
                        # don't spam the factory after the last battle.
                        self._advance_battle = None
            png = self.renderer.render_frame_png()
            with self._lock:
                self._frame_png = png

            next_tick += self.frame_interval
            sleep_for = next_tick - time.monotonic()
            if sleep_for > 0:
                self._stop.wait(sleep_for)
            else:
                # We're running behind — reset the schedule rather
                # than spinning at 100% CPU.
                next_tick = time.monotonic()

    def get_frame_png(self):
        with self._lock:
            return self._frame_png

    def get_state_json(self):
        alive = self.state.alive_teams()
        # ``code_available`` tells the browser whether the live code
        # view can be toggled at all — set when the server was
        # started with ``--show-code``. ``show_code`` is the current
        # toggle state so the button label can reflect ON / OFF.
        code_available = getattr(self.renderer, 'code_trace', None) is not None
        return {
            'tick': self.tick_count,
            'active': self.state.active_count,
            'total': len(self.state.tanks),
            'teams_alive': len(alive),
            'paused': self.paused,
            'winner': self.winner,
            'idle': self.state.idle_counter,
            'tracked': self.state.tracked_tank,
            'speed': self.ticks_per_frame,
            'battle_index': self.battle_index,
            'code_available': code_available,
            'show_code': getattr(self.renderer, 'show_code', False),
        }

    # Control surface --------------------------------------------------

    def toggle_pause(self):
        self.paused = not self.paused

    def toggle_satellite(self):
        self.renderer.toggle_satellite()

    def toggle_code(self):
        self.renderer.toggle_code()

    def track_next(self):
        self.state.tracked_tank = (self.state.tracked_tank + 1) % len(self.state.tanks)

    def faster(self):
        self.ticks_per_frame = min(100, self.ticks_per_frame + 1)

    def slower(self):
        self.ticks_per_frame = max(1, self.ticks_per_frame - 1)


def _make_handler(runner):
    """Build a request handler class bound to ``runner``.

    Subclassed inline so each server instance gets its own runner
    reference without needing globals or class attributes that would
    leak across multiple sims in the same process.
    """

    class _Handler(BaseHTTPRequestHandler):
        # Silence the default per-request logging — it floods the
        # console at 20 fps. Errors still show up via log_error.
        def log_message(self, fmt, *args):
            return

        def _send(self, status, content_type, body, headers=None):
            self.send_response(status)
            self.send_header('Content-Type', content_type)
            self.send_header('Content-Length', str(len(body)))
            self.send_header('Cache-Control', 'no-store')
            for k, v in (headers or {}).items():
                self.send_header(k, v)
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            path = self.path.split('?', 1)[0]
            if path == '/' or path == '/index.html':
                self._send(200, 'text/html; charset=utf-8',
                           _INDEX_HTML.encode('utf-8'))
            elif path == '/frame.png':
                self._send(200, 'image/png', runner.get_frame_png())
            elif path == '/state.json':
                body = json.dumps(runner.get_state_json()).encode('utf-8')
                self._send(200, 'application/json', body)
            else:
                self._send(404, 'text/plain', b'not found')

        def do_POST(self):
            if self.path != '/control':
                self._send(404, 'text/plain', b'not found')
                return
            length = int(self.headers.get('Content-Length', '0') or '0')
            body = self.rfile.read(length).decode('utf-8') if length else ''
            params = parse_qs(body)
            action = (params.get('action') or [''])[0]
            handlers = {
                'toggle_pause': runner.toggle_pause,
                'toggle_satellite': runner.toggle_satellite,
                'toggle_code': runner.toggle_code,
                'track_next': runner.track_next,
                'faster': runner.faster,
                'slower': runner.slower,
            }
            fn = handlers.get(action)
            if fn is None:
                self._send(400, 'text/plain', b'unknown action')
                return
            fn()
            self._send(200, 'application/json', b'{"ok":true}')

    return _Handler


class WebPreviewServer:
    """High-level wrapper: start a sim thread + HTTP server in one call."""

    def __init__(self, state, renderer, run_one_tick, *,
                 host='127.0.0.1', port=8765, ticks_per_frame=5,
                 frame_interval=0.05, advance_battle=None):
        self.host = host
        self.port = port
        self.runner = _SimRunner(
            state=state, renderer=renderer, run_one_tick=run_one_tick,
            ticks_per_frame=ticks_per_frame, frame_interval=frame_interval,
            advance_battle=advance_battle,
        )
        self._httpd = None
        self._http_thread = None

    @property
    def url(self):
        return f'http://{self.host}:{self.port}/'

    def start(self):
        self.runner.start()
        handler_cls = _make_handler(self.runner)
        self._httpd = ThreadingHTTPServer((self.host, self.port), handler_cls)
        self._http_thread = threading.Thread(
            target=self._httpd.serve_forever, name='omega-web', daemon=True,
        )
        self._http_thread.start()

    def serve_forever(self):
        """Block the calling thread until KeyboardInterrupt."""
        try:
            while True:
                time.sleep(0.5)
        except KeyboardInterrupt:
            pass

    def stop(self):
        if self._httpd is not None:
            self._httpd.shutdown()
            self._httpd.server_close()
        self.runner.stop()
