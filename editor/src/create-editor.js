import { NodeEditor } from "rete";
import { AreaPlugin, AreaExtensions } from "rete-area-plugin";
import { ConnectionPlugin, Presets as ConnectionPresets } from "rete-connection-plugin";
import { ReactPlugin, Presets } from "rete-react-plugin";
import { createRoot } from "react-dom/client";
import { compileGraph, toHex, disassemble } from "./asm.js";
import { ButtonNode, MatrixNode, makeNode, controlValue, inputControlValue, TypedConnection, socketsCompatible } from "./nodes.js";
import { LabeledControl, LabeledControlView, MatrixControl, MatrixControlView } from "./Control.jsx";
import { StudioNode, StudioConnection, StudioSocket } from "./Theme.jsx";
import { DEFAULT_FRAME } from "./matrix.js";

function snapshot(editor, area) {
  const idMap = {};
  let n = 0;
  const nodes = editor.getNodes().map(function (node) {
    n += 1;
    const id = "n" + n;
    idMap[node.id] = id;
    const view = area.nodeViews.get(node.id);
    const item = {
      id: id,
      type: node.type,
      x: Math.round(view ? view.position.x : 0),
      y: Math.round(view ? view.position.y : 0)
    };
    if (node.type === "btn") item.label = controlValue(node, "label", "Go");
    if (node.type === "txt") {
      item.text = controlValue(node, "text", "HELLO");
      item.speed = controlValue(node, "speed", 100);
    }
    if (node.type === "mtx") item.frame = controlValue(node, "frame", DEFAULT_FRAME);
    if (node.type === "buz") {
      item.freq = controlValue(node, "freq", 440);
      item.ms = controlValue(node, "ms", 200);
    }
    if (node.type === "vib") {
      item.ms = controlValue(node, "ms", 200);
      item.power = controlValue(node, "power", 50);
    }
    if (node.type === "var") item.label = node.label;
    if (node.type === "set" || node.type === "if") item.var = controlValue(node, "var", 1);
    if (node.type === "set") item.imm = inputControlValue(node, "value", controlValue(node, "imm", 1));
    if (node.type === "num") item.value = controlValue(node, "value", 0);
    if (node.type === "add" || node.type === "sub" || node.type === "mul" || node.type === "div" || node.type === "cmp" || node.type === "eq") {
      item.a = inputControlValue(node, "a", 0);
      item.b = inputControlValue(node, "b", 0);
    }
    if (node.type === "cmp") item.op = controlValue(node, "op", "=");
    if (node.type === "sleep") item.ms = controlValue(node, "ms", 500);
    return item;
  });
  return {
    nodes: nodes,
    connections: editor.getConnections().map(function (c) {
      return {
        source: idMap[c.source],
        sourceOutput: c.sourceOutput,
        target: idMap[c.target],
        targetInput: c.targetInput
      };
    }).filter(function (c) { return c.source && c.target; })
  };
}

async function loadGraph(editor, area, graph) {
  for (const n of [...editor.getNodes()]) await editor.removeNode(n.id);
  for (const n of graph.nodes || []) {
    const node = makeNode(n.type, n);
    await editor.addNode(node);
    await area.translate(node.id, { x: n.x || 40, y: n.y || 40 });
  }
  for (const c of graph.connections || []) {
    const s = editor.getNode(c.source);
    const t = editor.getNode(c.target);
    const out = c.sourceOutput || c.so || "out";
    const inn = c.targetInput || c.ti || "in";
    if (s && t && s.outputs[out] && t.inputs[inn] && socketsCompatible(s.outputs[out].socket, t.inputs[inn].socket)) {
      await editor.addConnection(new TypedConnection(s, out, t, inn));
    }
  }
}

function typingInField(target) {
  if (!target) return false;
  const tag = String(target.tagName || "").toLowerCase();
  return tag === "input" || tag === "textarea" || tag === "select" || target.isContentEditable;
}

export async function createEditor(container, graph) {
  const editor = new NodeEditor();
  const area = new AreaPlugin(container);
  const connection = new ConnectionPlugin();
  const render = new ReactPlugin({ createRoot });
  const selector = AreaExtensions.selector();
  render.addPreset(Presets.classic.setup({
    customize: {
      node() { return StudioNode; },
      connection() { return StudioConnection; },
      socket() { return StudioSocket; },
      control(data) {
        if (data.payload instanceof MatrixControl) return MatrixControlView;
        if (data.payload instanceof LabeledControl) return LabeledControlView;
      }
    }
  }));
  connection.addPreset(ConnectionPresets.classic.setup());
  editor.use(area);
  area.use(connection);
  area.use(render);
  AreaExtensions.selectableNodes(area, selector, {
    accumulating: AreaExtensions.accumulateOnCtrl()
  });
  AreaExtensions.simpleNodesOrder(area);

  function syncInputControl(conn, show) {
    const node = editor.getNode(conn.target);
    if (!node) return;
    const input = node.inputs[conn.targetInput];
    if (!input || !input.control) return;
    input.showControl = show;
    area.update("node", node.id);
  }
  editor.addPipe(function (ctx) {
    if (ctx.type === "connectioncreate") {
      const src = editor.getNode(ctx.data.source);
      const dst = editor.getNode(ctx.data.target);
      const out = src && src.outputs[ctx.data.sourceOutput];
      const inn = dst && dst.inputs[ctx.data.targetInput];
      if (!out || !inn || !socketsCompatible(out.socket, inn.socket)) return;
    }
    if (ctx.type === "connectioncreated") syncInputControl(ctx.data, false);
    if (ctx.type === "connectionremoved") syncInputControl(ctx.data, true);
    return ctx;
  });

  if (graph && graph.nodes && graph.nodes.length) {
    await loadGraph(editor, area, graph);
  } else {
    const button = new ButtonNode({ label: "Go" });
    const lights = new MatrixNode();
    await editor.addNode(button);
    await editor.addNode(lights);
    await area.translate(button.id, { x: 40, y: 60 });
    await area.translate(lights.id, { x: 300, y: 40 });
    await editor.addConnection(new TypedConnection(button, "out", lights, "in"));
  }
  await AreaExtensions.zoomAt(area, editor.getNodes());

  async function removeSelected() {
    const ids = [];
    selector.entities.forEach(function (entity) {
      if (entity.label === "node") ids.push(entity.id);
    });
    if (!ids.length) return 0;
    for (const id of ids) {
      const conns = editor.getConnections().filter(function (c) {
        return c.source === id || c.target === id;
      });
      for (const c of conns) await editor.removeConnection(c.id);
      if (editor.getNode(id)) await editor.removeNode(id);
    }
    await selector.unselectAll();
    return ids.length;
  }

  function onKey(e) {
    if (e.key !== "Backspace" && e.key !== "Delete") return;
    if (typingInField(e.target)) return;
    e.preventDefault();
    removeSelected();
  }
  window.addEventListener("keydown", onKey);

  let added = editor.getNodes().length;
  return {
    async add(type) {
      const extra = {};
      if (type === "var") extra.label = "Var " + (editor.getNodes().filter(function (n) { return n.type === "var"; }).length + 1);
      const node = makeNode(type, extra);
      await editor.addNode(node);
      added += 1;
      await area.translate(node.id, { x: 60 + (added % 4) * 28, y: 40 + added * 16 });
    },
    removeSelected,
    compile() {
      const graphSnap = snapshot(editor, area);
      const built = compileGraph(graphSnap.nodes, graphSnap.connections);
      const hex = toHex(built.bytes);
      return {
        hex: hex,
        listing: disassemble(hex),
        graph: graphSnap,
        nodes: graphSnap.nodes.length,
        links: graphSnap.connections.length
      };
    },
    destroy() {
      window.removeEventListener("keydown", onKey);
      area.destroy();
    }
  };
}
