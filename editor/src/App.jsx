import { useEffect, useRef, useState } from "react";
import { createEditor } from "./create-editor.js";
import { NODE_MENU } from "./nodes.js";
import { drawMatrix } from "./matrix.js";
import { assembleListing, disassemble, fromHex, toHex } from "./asm.js";
import { api, readyApi, openStatusStream } from "./api.js";

function Toolbox({ onAdd }) {
  const [filter, setFilter] = useState("");
  const q = filter.trim().toLowerCase();
  return (
    <aside className="toolbox">
      <h2>Toolbox</h2>
      <p className="sock-legend">
        <span className="sock-hit sock-pulse"><span className="sock-shape" /></span> tick
        <span className="sock-hit sock-pulses"><span className="sock-shape" /></span> many
        <span className="sock-hit sock-number"><span className="sock-shape" /></span> number
        <span className="sock-hit sock-boolean"><span className="sock-shape" /></span> yes/no
        <span className="sock-hit sock-slot"><span className="sock-shape" /></span> var
      </p>
      <input className="search" placeholder="Filter" value={filter} onChange={(e) => setFilter(e.target.value)} />
      {NODE_MENU.map((group) => {
        const items = group.items.filter((item) => !q || item.title.toLowerCase().includes(q) || group.group.toLowerCase().includes(q));
        if (!items.length) return null;
        return (
          <div key={group.group} className="tool-group">
            <div className="tool-h">{group.group}</div>
            {items.map((item) => (
              <button key={item.type} type="button" className="tool" onClick={() => onAdd(item.type)}>
                {item.title}
              </button>
            ))}
          </div>
        );
      })}
    </aside>
  );
}

function Controls({ status, onPulse, onKnob, onStop }) {
  const canvasRef = useRef(null);
  useEffect(() => {
    drawMatrix(canvasRef.current, status && status.matrix);
  }, [status]);
  const ui = (status && status.ui) || [];
  const hasKnob = status && typeof status.knob === "number";
  return (
    <aside className="controls">
      <h2>Controls</h2>
      <p className="meta">{status && status.running ? "Running" : "Idle"}{status && status.out ? " · " + status.out : ""}</p>
      <div className="widgets">
        {ui.length === 0 && !hasKnob ? <p className="empty">No inputs in the graph.</p> : ui.map((w) => (
          <button
            key={w.id}
            type="button"
            className={w.on ? "widget on" : "widget"}
            onPointerDown={(e) => { e.preventDefault(); onPulse(w.id); }}
          >
            {w.label || w.id}
          </button>
        ))}
        {hasKnob ? (
          <label className="knob">
            <span>Knob {status.knob}</span>
            <input
              type="range"
              min="-100"
              max="100"
              value={status.knob}
              onChange={(e) => onKnob(Number(e.target.value))}
            />
          </label>
        ) : null}
      </div>
      <canvas ref={canvasRef} className="matrix" width="90" height="62" />
      <button type="button" className="stop" onClick={onStop}>Stop</button>
    </aside>
  );
}

const LAST_PROGRAM_KEY = "ardunodes-last-program";

function graphFrom(body) {
  if (body && body.graph && body.graph.nodes && body.graph.nodes.length) return body.graph;
  return null;
}

function readLocalProgram() {
  try {
    const raw = localStorage.getItem(LAST_PROGRAM_KEY);
    if (!raw) return null;
    return JSON.parse(raw);
  } catch (_) {
    return null;
  }
}

function writeLocalProgram(payload) {
  try {
    localStorage.setItem(LAST_PROGRAM_KEY, JSON.stringify(payload));
  } catch (_) {}
}

export default function App() {
  const reteRef = useRef(null);
  const sessionRef = useRef(null);
  const lastPulse = useRef({ id: "", at: 0 });
  const sending = useRef(false);
  const lastGraph = useRef(null);
  const [status, setStatus] = useState(null);
  const [note, setNote] = useState("");
  const [codeOpen, setCodeOpen] = useState(false);
  const [listing, setListing] = useState("");
  const [hex, setHex] = useState("");
  const [codeDirty, setCodeDirty] = useState(false);

  useEffect(() => {
    let session;
    let cancelled = false;
    (async () => {
      const gw = await readyApi();
      let graph = null;
      let source = "";
      let loadedHex = "";
      try {
        const r = await api("/api/program");
        if (r.ok) {
          const text = await r.text();
          try {
            const body = JSON.parse(text);
            graph = graphFrom(body);
            if (graph) source = "board";
            if (body && body.hex) loadedHex = body.hex;
          } catch (_) {
            source = "bad";
          }
        }
      } catch (_) {}
      if (!graph) {
        const local = readLocalProgram();
        graph = graphFrom(local);
        if (graph) source = "saved";
        if (!loadedHex && local && local.hex) loadedHex = local.hex;
      }
      if (loadedHex) setHex(loadedHex);
      if (graph) lastGraph.current = graph;
      if (cancelled) return;
      session = await createEditor(reteRef.current, graph);
      if (cancelled) { session.destroy(); return; }
      sessionRef.current = session;
      if (source === "board") setNote("Loaded program from the board.");
      else if (source === "saved") setNote("Loaded the last program you ran.");
      else if (source === "bad") setNote("Board program was unreadable. Start from a new graph, then Run to save it.");
      else setNote(gw ? "Gateway ready. Run saves the graph so Load editor can restore it." : "");
    })();
    return () => {
      cancelled = true;
      if (session) session.destroy();
    };
  }, []);

  useEffect(() => {
    let stop = function () {};
    readyApi().then(function () {
      stop = openStatusStream(setStatus);
    });
    return () => stop();
  }, []);

  function addNode(type) {
    if (sessionRef.current) sessionRef.current.add(type);
  }

  function deleteSelected() {
    const session = sessionRef.current;
    if (!session) return;
    session.removeSelected().then((n) => {
      setNote(n ? "Deleted " + n + (n === 1 ? " node." : " nodes.") : "Select a node, then Delete.");
    });
  }

  function syncFromGraph() {
    const session = sessionRef.current;
    if (!session) return null;
    const built = session.compile();
    setListing(built.listing || "");
    setHex(built.hex || "");
    setCodeDirty(false);
    return built;
  }

  function sendHex(nextHex, graph) {
    setNote("Sending…");
    sending.current = true;
    const payload = { kind: "asm", hex: nextHex };
    const keep = graph && graph.nodes && graph.nodes.length ? graph : lastGraph.current;
    if (keep && keep.nodes && keep.nodes.length) {
      payload.graph = keep;
      lastGraph.current = keep;
    }
    writeLocalProgram(payload);
    const body = JSON.stringify(payload);
    const ctrl = new AbortController();
    const timer = setTimeout(() => ctrl.abort(), 8000);
    api("/api/message", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: body,
      signal: ctrl.signal
    }).then((r) => {
      if (!r.ok) throw new Error("board said " + r.status);
      return r.json().catch(() => ({}));
    }).then(() => setNote("Running. " + nextHex.length / 2 + " bytes.")).catch((err) => {
      const why = err && err.name === "AbortError" ? "timed out" : (err && err.message) || "failed";
      setNote("Could not reach the board. " + why);
    }).finally(() => {
      clearTimeout(timer);
      sending.current = false;
    });
  }

  function run() {
    if (codeDirty && hex) {
      try {
        const bytes = fromHex(hex);
        if (!bytes.length) throw new Error("empty");
        setListing(disassemble(hex));
        sendHex(toHex(bytes), lastGraph.current);
      } catch (err) {
        setNote("Bad hex. " + err.message);
      }
      return;
    }
    const built = syncFromGraph();
    if (!built) return;
    if (!built.nodes) {
      setNote("Add a node first.");
      return;
    }
    lastGraph.current = built.graph;
    setNote(built.links ? built.nodes + " nodes, " + built.links + " links." : "No wires.");
    sendHex(built.hex, built.graph);
  }

  function applyListing() {
    try {
      const bytes = assembleListing(listing);
      const next = toHex(bytes);
      setHex(next);
      setListing(disassemble(next));
      setCodeDirty(true);
      setNote("Listing assembled, " + bytes.length + " bytes. Run to send.");
    } catch (err) {
      setNote("Could not assemble. " + err.message);
    }
  }

  function stop() {
    api("/api/command", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ command: "stop" })
    }).then(() => setNote("Stopped.")).catch(() => {});
  }

  function pulse(id) {
    const now = Date.now();
    if (now - lastPulse.current.at < 250) return;
    lastPulse.current = { id, at: now };
    api("/api/input", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ id })
    }).then((r) => r.json()).then(setStatus).catch(() => {});
  }

  function setKnob(value) {
    api("/api/input", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ value: value })
    }).then((r) => r.json()).then(setStatus).catch(() => {});
  }

  return (
    <div className="chrome">
      <header className="bar">
        <a href="/">Board</a>
        <span className="grow" />
        <button type="button" className="ghost danger" onClick={deleteSelected}>Delete</button>
        <button type="button" className="ghost" onClick={() => { setCodeOpen((v) => !v); if (!listing) syncFromGraph(); }}>Code</button>
        <button type="button" className="run" onClick={run}>Run</button>
        <button type="button" className="ghost" onClick={stop}>Stop</button>
      </header>
      {note ? <p className="note">{note}</p> : null}
      <div className="workspace">
        <Toolbox onAdd={addNode} />
        <div className="rete-wrap">
          <div className="rete" ref={reteRef} />
        </div>
        <Controls status={status} onPulse={pulse} onKnob={setKnob} onStop={stop} />
        {codeOpen ? (
          <div className="code-panel">
            <div className="code-bar">
              <span>Bytecode</span>
              <button type="button" className="ghost" onClick={syncFromGraph}>From graph</button>
              <button type="button" className="ghost" onClick={applyListing}>Assemble</button>
            </div>
            <textarea
              className="listing"
              spellCheck="false"
              value={listing}
              onChange={(e) => { setListing(e.target.value); setCodeDirty(true); }}
            />
            <textarea
              className="hex"
              spellCheck="false"
              value={hex}
              onChange={(e) => { setHex(e.target.value); setCodeDirty(true); setListing(disassemble(e.target.value)); }}
            />
          </div>
        ) : null}
      </div>
    </div>
  );
}
