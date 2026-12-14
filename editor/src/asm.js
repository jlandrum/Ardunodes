import { frameBytes } from "./matrix.js";

const OP = {
  HALT: 0x00,
  BTN: 0x01,
  MBTN: 0x02,
  KNOB: 0x03,
  JMP: 0x10,
  JZ: 0x11,
  JNZ: 0x12,
  SET: 0x20,
  MTX: 0x21,
  FILL: 0x22,
  BEEP: 0x23,
  PIX: 0x24,
  TEXT: 0x25,
  VIB: 0x26,
  FRAME: 0x27,
  SLEEP: 0x28,
  LIT: 0x29,
  MOV: 0x2A,
  ADD: 0x2B,
  SUB: 0x2C,
  MUL: 0x2D,
  DIV: 0x2E,
  CMP: 0x2F
};

export const USER_VAR_BASE = 16;

function u16(n) {
  return [n & 255, (n >> 8) & 255];
}

function i16(n) {
  let v = Number(n);
  if (!v) v = 0;
  v = v | 0;
  if (v > 32767) v = 32767;
  if (v < -32768) v = -32768;
  return [v & 255, (v >> 8) & 255];
}

function cmpCode(op) {
  const s = String(op || "=").replace(/\s/g, "").toLowerCase();
  if (s === "=" || s === "==" || s === "eq" || s === "equal" || s === "equals") return 0;
  if (s === "!=" || s === "<>" || s === "ne" || s === "notequal") return 1;
  if (s === "<" || s === "lt" || s === "lessthan") return 2;
  if (s === ">" || s === "gt" || s === "greaterthan") return 3;
  if (s === "<=" || s === "le" || s === "lessthanorequal") return 4;
  if (s === ">=" || s === "ge" || s === "greaterthanorequal") return 5;
  return 0;
}

function bytesOf(text) {
  const out = [];
  const s = String(text || "");
  for (let i = 0; i < s.length && out.length < 15; i++) {
    const c = s.charCodeAt(i);
    if (c >= 32 && c < 127) out.push(c);
  }
  return out;
}

function speedUnits(ms) {
  let n = Number(ms);
  if (!n || n < 20) n = 100;
  if (n > 2550) n = 2550;
  return Math.round(n / 10);
}

function slotVar(n) {
  let s = Number(n);
  if (!s || s < 1) s = 1;
  if (s > 8) s = 8;
  return USER_VAR_BASE + (s - 1);
}

function sleepMs(ms) {
  let n = Number(ms);
  if (!n || n < 1) n = 500;
  if (n > 60000) n = 60000;
  return n | 0;
}

function emitOp(bytes, op) {
  if (op.op === "FILL") bytes.push(OP.FILL, op.v & 1);
  else if (op.op === "FRAME") bytes.push(OP.FRAME, ...(op.bytes || frameBytes(op.frame)));
  else if (op.op === "MTX") bytes.push(OP.MTX, op.x & 255, op.y & 255, op.v & 1);
  else if (op.op === "BEEP") bytes.push(OP.BEEP, ...u16(op.freq || 440), ...u16(op.ms || 200));
  else if (op.op === "PIX") bytes.push(OP.PIX, op.r & 255, op.g & 255, op.b & 255);
  else if (op.op === "TEXT") {
    const t = bytesOf(op.text || "HELLO");
    bytes.push(OP.TEXT, t.length, speedUnits(op.speed), ...t);
  } else if (op.op === "SET") bytes.push(OP.SET, op.var & 255, op.value & 255);
  else if (op.op === "LIT") bytes.push(OP.LIT, op.var & 255, ...i16(op.value));
  else if (op.op === "MOV") bytes.push(OP.MOV, op.var & 255, op.src & 255);
  else if (op.op === "ADD") bytes.push(OP.ADD, op.var & 255, op.a & 255, op.b & 255);
  else if (op.op === "SUB") bytes.push(OP.SUB, op.var & 255, op.a & 255, op.b & 255);
  else if (op.op === "MUL") bytes.push(OP.MUL, op.var & 255, op.a & 255, op.b & 255);
  else if (op.op === "DIV") bytes.push(OP.DIV, op.var & 255, op.a & 255, op.b & 255);
  else if (op.op === "CMP") bytes.push(OP.CMP, op.var & 255, op.a & 255, op.b & 255, op.cmp & 255);
  else if (op.op === "VIB") bytes.push(OP.VIB, ...u16(op.ms || 200), op.power == null ? 50 : op.power & 255);
  else if (op.op === "SLEEP") bytes.push(OP.SLEEP, ...u16(sleepMs(op.ms)));
}

function patch16(bytes, at, value) {
  bytes[at] = value & 255;
  bytes[at + 1] = (value >> 8) & 255;
}

function emitJz(bytes, varId) {
  bytes.push(OP.JZ, varId & 255);
  const at = bytes.length;
  bytes.push(0, 0);
  return at;
}

function emitJmp(bytes) {
  bytes.push(OP.JMP);
  const at = bytes.length;
  bytes.push(0, 0);
  return at;
}

function effectOp(node) {
  if (!node) return null;
  if (node.type === "mtx") return { op: "FRAME", bytes: frameBytes(node.frame) };
  if (node.type === "buz") return { op: "BEEP", freq: Number(node.freq) || 440, ms: Number(node.ms) || 200 };
  if (node.type === "pix") return { op: "PIX", r: 0, g: 220, b: 255 };
  if (node.type === "vib") {
    let power = Number(node.power);
    if (!power) power = 50;
    if (power > 50) power = 50;
    return { op: "VIB", ms: Number(node.ms) || 200, power: power };
  }
  if (node.type === "txt") return { op: "TEXT", text: node.text || "HELLO", speed: Number(node.speed) || 100 };
  if (node.type === "sleep") return { op: "SLEEP", ms: sleepMs(node.ms) };
  return null;
}

function targets(connections, source, socket) {
  return connections.filter(function (c) {
    return c.source === source && (c.sourceOutput || "out") === socket;
  });
}

function incoming(connections, target, socket) {
  for (let i = 0; i < connections.length; i++) {
    const c = connections[i];
    if (c.target === target && (c.targetInput || "in") === socket) return c;
  }
  return null;
}

function resolveValue(connections, outputs, target, socket) {
  const c = incoming(connections, target, socket);
  if (!c) return 0;
  const outs = outputs[c.source];
  if (!outs) return 0;
  const sock = c.sourceOutput || "value";
  if (outs[sock] != null) return outs[sock];
  if (outs.value != null) return outs.value;
  return 0;
}

function destVar(node, connections, outputs) {
  if (incoming(connections, node.id, "slot")) return resolveValue(connections, outputs, node.id, "slot");
  return slotVar(node.var);
}

function emitSet(bytes, node, connections, outputs) {
  const dest = destVar(node, connections, outputs);
  if (incoming(connections, node.id, "value")) {
    emitOp(bytes, { op: "MOV", var: dest, src: resolveValue(connections, outputs, node.id, "value") });
    return;
  }
  const n = Number(node.imm != null ? node.imm : node.value);
  if (n >= 0 && n <= 255) emitOp(bytes, { op: "SET", var: dest, value: n || 0 });
  else emitOp(bytes, { op: "LIT", var: dest, value: n || 0 });
}

function compileNode(nodeId, nodes, connections, bytes, at, outputs, nextVar, lits) {
  const node = nodes.find(function (n) { return n.id === nodeId; });
  if (!node) return;
  if (at[nodeId] != null) {
    patch16(bytes, emitJmp(bytes), at[nodeId]);
    return;
  }
  at[nodeId] = bytes.length;

  if (node.type === "if") {
    emitDataflow(nodes, connections, outputs, bytes, nextVar, lits);
    const v = incoming(connections, nodeId, "value")
      ? resolveValue(connections, outputs, nodeId, "value")
      : destVar(node, connections, outputs);
    const elseAt = emitJz(bytes, v);
    targets(connections, nodeId, "true").forEach(function (c) {
      compileNode(c.target, nodes, connections, bytes, at, outputs, nextVar, lits);
    });
    const endAt = emitJmp(bytes);
    patch16(bytes, elseAt, bytes.length);
    targets(connections, nodeId, "false").forEach(function (c) {
      compileNode(c.target, nodes, connections, bytes, at, outputs, nextVar, lits);
    });
    patch16(bytes, endAt, bytes.length);
    return;
  }

  if (node.type === "set") {
    emitDataflow(nodes, connections, outputs, bytes, nextVar, lits);
    emitSet(bytes, node, connections, outputs);
  } else {
    const op = effectOp(node);
    if (op) emitOp(bytes, op);
  }
  targets(connections, nodeId, "out").forEach(function (c) {
    compileNode(c.target, nodes, connections, bytes, at, outputs, nextVar, lits);
  });
}

export function assemble(decls, effects) {
  const bytes = [];
  (decls || []).forEach(function (d) {
    if (d.op === "BTN") {
      const label = bytesOf(d.label || "Go");
      bytes.push(OP.BTN, d.var & 255, label.length, ...label);
    } else if (d.op === "MBTN") bytes.push(OP.MBTN, d.var & 255);
    else if (d.op === "KNOB") bytes.push(OP.KNOB, d.var & 255);
  });
  const loop = bytes.length;
  Object.keys(effects || {}).forEach(function (key) {
    const varId = Number(key);
    const ops = effects[key] || [];
    const skip = emitJz(bytes, varId);
    ops.forEach(function (op) { emitOp(bytes, op); });
    patch16(bytes, skip, bytes.length);
  });
  bytes.push(OP.JMP, ...u16(loop));
  return bytes;
}

export function toHex(bytes) {
  return bytes.map(function (b) {
    return (b & 255).toString(16).padStart(2, "0");
  }).join("");
}

export function fromHex(hex) {
  const s = String(hex || "").replace(/[^0-9a-fA-F]/g, "");
  const out = [];
  for (let i = 0; i + 1 < s.length; i += 2) out.push(parseInt(s.slice(i, i + 2), 16));
  return out;
}

function addr(n) {
  return n.toString(16).padStart(4, "0");
}

function quote(bytes) {
  return '"' + bytes.map(function (b) { return String.fromCharCode(b); }).join("") + '"';
}

export function disassemble(hex) {
  const bytes = typeof hex === "string" ? fromHex(hex) : hex || [];
  const lines = [];
  let i = 0;
  while (i < bytes.length) {
    const at = i;
    const op = bytes[i++];
    let text = "DB " + op;
    if (op === OP.HALT) text = "HALT";
    else if (op === OP.BTN) {
      const v = bytes[i++] || 0, n = bytes[i++] || 0;
      const s = bytes.slice(i, i + n); i += n;
      text = "BTN " + v + " " + quote(s);
    } else if (op === OP.MBTN) text = "MBTN " + (bytes[i++] || 0);
    else if (op === OP.KNOB) text = "KNOB " + (bytes[i++] || 0);
    else if (op === OP.JMP) {
      const to = bytes[i] | ((bytes[i + 1] || 0) << 8); i += 2;
      text = "JMP " + addr(to);
    } else if (op === OP.JZ || op === OP.JNZ) {
      const v = bytes[i++] || 0;
      const to = bytes[i] | ((bytes[i + 1] || 0) << 8); i += 2;
      text = (op === OP.JZ ? "JZ " : "JNZ ") + v + " " + addr(to);
    } else if (op === OP.SET) text = "SET " + (bytes[i++] || 0) + " " + (bytes[i++] || 0);
    else if (op === OP.LIT) {
      const v = bytes[i++] || 0;
      const n = (bytes[i] | ((bytes[i + 1] || 0) << 8)) << 16 >> 16; i += 2;
      text = "LIT " + v + " " + n;
    } else if (op === OP.MOV) text = "MOV " + (bytes[i++] || 0) + " " + (bytes[i++] || 0);
    else if (op === OP.ADD) text = "ADD " + (bytes[i++] || 0) + " " + (bytes[i++] || 0) + " " + (bytes[i++] || 0);
    else if (op === OP.SUB) text = "SUB " + (bytes[i++] || 0) + " " + (bytes[i++] || 0) + " " + (bytes[i++] || 0);
    else if (op === OP.MUL) text = "MUL " + (bytes[i++] || 0) + " " + (bytes[i++] || 0) + " " + (bytes[i++] || 0);
    else if (op === OP.DIV) text = "DIV " + (bytes[i++] || 0) + " " + (bytes[i++] || 0) + " " + (bytes[i++] || 0);
    else if (op === OP.CMP) text = "CMP " + (bytes[i++] || 0) + " " + (bytes[i++] || 0) + " " + (bytes[i++] || 0) + " " + (bytes[i++] || 0);
    else if (op === OP.MTX) text = "MTX " + (bytes[i++] || 0) + " " + (bytes[i++] || 0) + " " + (bytes[i++] || 0);
    else if (op === OP.FILL) text = "FILL " + (bytes[i++] || 0);
    else if (op === OP.BEEP) {
      const freq = bytes[i] | ((bytes[i + 1] || 0) << 8); i += 2;
      const ms = bytes[i] | ((bytes[i + 1] || 0) << 8); i += 2;
      text = "BEEP " + freq + " " + ms;
    } else if (op === OP.PIX) text = "PIX " + (bytes[i++] || 0) + " " + (bytes[i++] || 0) + " " + (bytes[i++] || 0);
    else if (op === OP.TEXT) {
      const n = bytes[i++] || 0, spd = bytes[i++] || 0;
      const s = bytes.slice(i, i + n); i += n;
      text = "TEXT " + (spd * 10) + " " + quote(s);
    } else if (op === OP.VIB) {
      const ms = bytes[i] | ((bytes[i + 1] || 0) << 8); i += 2;
      text = "VIB " + ms + " " + (bytes[i++] || 0);
    } else if (op === OP.FRAME) {
      const frame = bytes.slice(i, i + 12); i += 12;
      text = "FRAME " + toHex(frame);
    } else if (op === OP.SLEEP) {
      const ms = bytes[i] | ((bytes[i + 1] || 0) << 8); i += 2;
      text = "SLEEP " + ms;
    }
    lines.push(addr(at) + "  " + text);
  }
  return lines.join("\n");
}

function parseNum(tok) {
  if (tok == null) return 0;
  if (/^0x/i.test(tok)) return parseInt(tok, 16) || 0;
  if (/^[0-9a-f]{4}$/i.test(tok)) return parseInt(tok, 16) || 0;
  return parseInt(tok, 10) || 0;
}

function parseLine(line) {
  const trimmed = line.replace(/[#;].*$/, "").trim();
  if (!trimmed) return null;
  if (/^[A-Za-z_][\w]*:$/.test(trimmed)) return { label: trimmed.slice(0, -1) };
  const rest = trimmed.replace(/^[0-9a-fA-F]{4}\s+/, "");
  const m = rest.match(/^([A-Za-z]+)\s*(.*)$/);
  if (!m) return null;
  const name = m[1].toUpperCase();
  const argStr = m[2] || "";
  const str = [];
  const args = [];
  argStr.replace(/"([^"]*)"|(\S+)/g, function (_, quoted, tok) {
    if (quoted != null) str.push(quoted);
    else args.push(tok);
  });
  return { name: name, args: args, str: str[0] };
}

function opSize(item) {
  if (item.label) return 0;
  const n = item.name;
  if (n === "HALT") return 1;
  if (n === "BTN") return 3 + bytesOf(item.str || "").length;
  if (n === "MBTN" || n === "KNOB" || n === "FILL") return 2;
  if (n === "JMP" || n === "SLEEP") return 3;
  if (n === "JZ" || n === "JNZ" || n === "SET" || n === "PIX" || n === "LIT" || n === "ADD" || n === "SUB" || n === "MUL" || n === "DIV") return 4;
  if (n === "MOV") return 3;
  if (n === "CMP") return 5;
  if (n === "MTX" || n === "VIB") return 4;
  if (n === "BEEP") return 5;
  if (n === "TEXT") return 3 + bytesOf(item.str || item.args[1] || "").length;
  if (n === "FRAME") return 13;
  return 1;
}

export function assembleListing(text) {
  const parsed = String(text || "").split("\n").map(parseLine).filter(Boolean);
  const labels = {};
  let pc = 0;
  parsed.forEach(function (item) {
    if (item.label) labels[item.label] = pc;
    else pc += opSize(item);
  });
  function target(tok) {
    if (tok != null && Object.prototype.hasOwnProperty.call(labels, tok)) return labels[tok];
    return parseNum(tok);
  }
  const bytes = [];
  parsed.forEach(function (item) {
    if (item.label) return;
    const a = item.args;
    const n = item.name;
    if (n === "HALT") bytes.push(OP.HALT);
    else if (n === "BTN") {
      const t = bytesOf(item.str || "Go");
      bytes.push(OP.BTN, parseNum(a[0]) & 255, t.length, ...t);
    } else if (n === "MBTN") bytes.push(OP.MBTN, parseNum(a[0]) & 255);
    else if (n === "KNOB") bytes.push(OP.KNOB, parseNum(a[0]) & 255);
    else if (n === "JMP") bytes.push(OP.JMP, ...u16(target(a[0])));
    else if (n === "JZ") bytes.push(OP.JZ, parseNum(a[0]) & 255, ...u16(target(a[1])));
    else if (n === "JNZ") bytes.push(OP.JNZ, parseNum(a[0]) & 255, ...u16(target(a[1])));
    else if (n === "SET") bytes.push(OP.SET, parseNum(a[0]) & 255, parseNum(a[1]) & 255);
    else if (n === "LIT") bytes.push(OP.LIT, parseNum(a[0]) & 255, ...i16(parseNum(a[1])));
    else if (n === "MOV") bytes.push(OP.MOV, parseNum(a[0]) & 255, parseNum(a[1]) & 255);
    else if (n === "ADD") bytes.push(OP.ADD, parseNum(a[0]) & 255, parseNum(a[1]) & 255, parseNum(a[2]) & 255);
    else if (n === "SUB") bytes.push(OP.SUB, parseNum(a[0]) & 255, parseNum(a[1]) & 255, parseNum(a[2]) & 255);
    else if (n === "MUL") bytes.push(OP.MUL, parseNum(a[0]) & 255, parseNum(a[1]) & 255, parseNum(a[2]) & 255);
    else if (n === "DIV") bytes.push(OP.DIV, parseNum(a[0]) & 255, parseNum(a[1]) & 255, parseNum(a[2]) & 255);
    else if (n === "CMP") bytes.push(OP.CMP, parseNum(a[0]) & 255, parseNum(a[1]) & 255, parseNum(a[2]) & 255, parseNum(a[3]) & 255);
    else if (n === "MTX") bytes.push(OP.MTX, parseNum(a[0]) & 255, parseNum(a[1]) & 255, parseNum(a[2]) & 1);
    else if (n === "FILL") bytes.push(OP.FILL, parseNum(a[0]) & 1);
    else if (n === "BEEP") bytes.push(OP.BEEP, ...u16(parseNum(a[0])), ...u16(parseNum(a[1])));
    else if (n === "PIX") bytes.push(OP.PIX, parseNum(a[0]) & 255, parseNum(a[1]) & 255, parseNum(a[2]) & 255);
    else if (n === "TEXT") {
      const t = bytesOf(item.str || "");
      bytes.push(OP.TEXT, t.length, speedUnits(parseNum(a[0])), ...t);
    } else if (n === "VIB") bytes.push(OP.VIB, ...u16(parseNum(a[0])), parseNum(a[1]) & 255);
    else if (n === "FRAME") bytes.push(OP.FRAME, ...frameBytes(a[0] || ""));
    else if (n === "SLEEP") bytes.push(OP.SLEEP, ...u16(parseNum(a[0])));
    else throw new Error("Unknown opcode " + n);
  });
  return bytes;
}

function allocVars(nextVar, n) {
  let v = nextVar.value;
  if (v < USER_VAR_BASE && v + n > USER_VAR_BASE) v = USER_VAR_BASE + 8;
  nextVar.value = v + n;
  return v;
}

function sourceOutputs(n, nextVar, decls, outputs) {
  if (n.type === "btn") {
    const v = allocVars(nextVar, 1);
    outputs[n.id] = { out: v };
    decls.push({ op: "BTN", var: v, label: n.label || "Go" });
  } else if (n.type === "mbtn") {
    const a = allocVars(nextVar, 3);
    outputs[n.id] = { a: a, b: a + 1, c: a + 2 };
    decls.push({ op: "MBTN", var: a });
  } else if (n.type === "knob") {
    const press = allocVars(nextVar, 3);
    outputs[n.id] = { press: press, turn: press + 1, value: press + 2 };
    decls.push({ op: "KNOB", var: press });
  } else if (n.type === "num" || n.type === "add" || n.type === "sub" || n.type === "mul" || n.type === "div" || n.type === "cmp" || n.type === "eq") {
    outputs[n.id] = { value: allocVars(nextVar, 1) };
  }
}

function resolveOrLit(connections, outputs, node, sock, bytes, nextVar, lits) {
  if (incoming(connections, node.id, sock)) return resolveValue(connections, outputs, node.id, sock);
  const key = node.id + ":" + sock;
  let v = lits[key];
  if (v == null) {
    v = allocVars(nextVar, 1);
    lits[key] = v;
  }
  emitOp(bytes, { op: "LIT", var: v, value: Number(node[sock]) || 0 });
  return v;
}

function emitDataflow(nodes, connections, outputs, bytes, nextVar, lits) {
  const kinds = { num: 1, add: 1, sub: 1, mul: 1, div: 1, cmp: 1, eq: 1 };
  const done = {};
  function emit(id) {
    if (done[id]) return;
    const node = nodes.find(function (n) { return n.id === id; });
    if (!node) { done[id] = true; return; }
    done[id] = true;
    ["a", "b", "value"].forEach(function (sock) {
      const c = incoming(connections, id, sock);
      if (c) emit(c.source);
    });
    const dest = outputs[id] && outputs[id].value;
    if (node.type === "num") emitOp(bytes, { op: "LIT", var: dest, value: node.value });
    else if (node.type === "add" || node.type === "sub" || node.type === "mul" || node.type === "div") {
      emitOp(bytes, {
        op: node.type.toUpperCase(),
        var: dest,
        a: resolveOrLit(connections, outputs, node, "a", bytes, nextVar, lits),
        b: resolveOrLit(connections, outputs, node, "b", bytes, nextVar, lits)
      });
    } else if (node.type === "cmp" || node.type === "eq") {
      emitOp(bytes, {
        op: "CMP",
        var: dest,
        a: resolveOrLit(connections, outputs, node, "a", bytes, nextVar, lits),
        b: resolveOrLit(connections, outputs, node, "b", bytes, nextVar, lits),
        cmp: node.type === "eq" ? 0 : cmpCode(node.op)
      });
    } else if (node.type === "set" && !incoming(connections, id, "in")) {
      emitSet(bytes, node, connections, outputs);
    }
  }
  nodes.forEach(function (n) {
    if (kinds[n.type] || (n.type === "set" && !incoming(connections, n.id, "in"))) emit(n.id);
  });
}

export function compileGraph(nodes, connections) {
  const outputs = {};
  const nextVar = { value: 1 };
  const decls = [];
  let varSlot = 0;
  nodes.forEach(function (n) {
    if (n.type === "var") {
      varSlot += 1;
      const v = slotVar(varSlot);
      outputs[n.id] = { slot: v, value: v };
    } else sourceOutputs(n, nextVar, decls, outputs);
  });

  const bytes = [];
  decls.forEach(function (d) {
    if (d.op === "BTN") {
      const label = bytesOf(d.label || "Go");
      bytes.push(OP.BTN, d.var & 255, label.length, ...label);
    } else if (d.op === "MBTN") bytes.push(OP.MBTN, d.var & 255);
    else if (d.op === "KNOB") bytes.push(OP.KNOB, d.var & 255);
  });
  const loop = bytes.length;
  const lits = {};
  emitDataflow(nodes, connections, outputs, bytes, nextVar, lits);
  const at = {};
  Object.keys(outputs).forEach(function (nodeId) {
    const outs = outputs[nodeId];
    Object.keys(outs).forEach(function (socket) {
      if (socket === "value" || socket === "slot") return;
      const varId = outs[socket];
      const edges = targets(connections, nodeId, socket);
      if (!edges.length) return;
      const skip = emitJz(bytes, varId);
      edges.forEach(function (c) {
        compileNode(c.target, nodes, connections, bytes, at, outputs, nextVar, lits);
      });
      patch16(bytes, skip, bytes.length);
    });
  });
  bytes.push(OP.JMP, ...u16(loop));
  return { bytes: bytes, decls: decls };
}
