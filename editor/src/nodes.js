import { ClassicPreset } from "rete";
import { LabeledControl, MatrixControl } from "./Control.jsx";
import { DEFAULT_FRAME } from "./matrix.js";

export const pulse = new ClassicPreset.Socket("pulse");
export const pulses = new ClassicPreset.Socket("pulses");
export const number = new ClassicPreset.Socket("number");
export const boolean = new ClassicPreset.Socket("boolean");
export const slot = new ClassicPreset.Socket("slot");
export const value = number;

export function isTickSocket(socket) {
  const name = socket && socket.name;
  return name === "pulse" || name === "pulses";
}

export function socketsCompatible(a, b) {
  if (!a || !b) return false;
  if (a === b) return true;
  return isTickSocket(a) && isTickSocket(b);
}

export class TypedConnection extends ClassicPreset.Connection {
  constructor(source, sourceOutput, target, targetInput) {
    super(source, sourceOutput, target, targetInput);
    const out = source.outputs[sourceOutput];
    const inn = target.inputs[targetInput];
    const outName = out && out.socket && out.socket.name;
    const inName = inn && inn.socket && inn.socket.name;
    this.kind = inName === "pulses" ? "pulses" : (outName || "pulse");
    if (this.kind === "value") this.kind = "number";
  }
}

function numberInput(label, initial) {
  const input = new ClassicPreset.Input(number, label);
  input.addControl(new LabeledControl("number", { name: "", initial: initial }));
  return input;
}

function tickIn(label) {
  return new ClassicPreset.Input(pulses, label, true);
}

export const CMP_OPS = [
  { value: "=", label: "Equal" },
  { value: "!=", label: "Not Equal" },
  { value: "<", label: "Less Than" },
  { value: ">", label: "Greater Than" },
  { value: "<=", label: "Less Than or Equal" },
  { value: ">=", label: "Greater Than or Equal" }
];

export const NODE_MENU = [
  { group: "UI", items: [{ type: "btn", title: "Button" }] },
  {
    group: "Logic",
    items: [
      { type: "var", title: "Var" },
      { type: "set", title: "Set" },
      { type: "if", title: "If" },
      { type: "sleep", title: "Sleep" }
    ]
  },
  {
    group: "Math",
    items: [
      { type: "num", title: "Number" },
      { type: "add", title: "Add" },
      { type: "sub", title: "Subtract" },
      { type: "mul", title: "Multiply" },
      { type: "div", title: "Divide" },
      { type: "cmp", title: "Compare" }
    ]
  },
  {
    group: "Modulino",
    items: [
      { type: "mbtn", title: "Buttons" },
      { type: "knob", title: "Knob" },
      { type: "buz", title: "Buzzer" },
      { type: "pix", title: "Pixels" },
      { type: "vib", title: "Vibrator" }
    ]
  },
  {
    group: "Board",
    items: [
      { type: "mtx", title: "Matrix" },
      { type: "txt", title: "Text" }
    ]
  }
];

function num(data, key, fallback) {
  const v = data && data[key];
  return typeof v === "number" ? v : fallback;
}

export class ButtonNode extends ClassicPreset.Node {
  constructor(data) {
    super("Button");
    this.type = "btn";
    this.width = 190;
    this.addControl("label", new LabeledControl("text", { name: "label", initial: (data && data.label) || "Go" }));
    this.addOutput("out", new ClassicPreset.Output(pulse, "press"));
  }
}

export class ModulinoButtonsNode extends ClassicPreset.Node {
  constructor() {
    super("Buttons");
    this.type = "mbtn";
    this.width = 190;
    this.addOutput("a", new ClassicPreset.Output(pulse, "A"));
    this.addOutput("b", new ClassicPreset.Output(pulse, "B"));
    this.addOutput("c", new ClassicPreset.Output(pulse, "C"));
  }
}

export class KnobNode extends ClassicPreset.Node {
  constructor() {
    super("Knob");
    this.type = "knob";
    this.width = 190;
    this.addOutput("press", new ClassicPreset.Output(pulse, "press"));
    this.addOutput("turn", new ClassicPreset.Output(pulse, "turn"));
    this.addOutput("value", new ClassicPreset.Output(number, "value"));
  }
}

function MathNode(title, type) {
  return class extends ClassicPreset.Node {
    constructor(data) {
      super(title);
      this.type = type;
      this.width = 200;
      this.addInput("a", numberInput("a", num(data, "a", 0)));
      this.addInput("b", numberInput("b", num(data, "b", 0)));
      this.addOutput("value", new ClassicPreset.Output(number, "value"));
    }
  };
}

export const AddNode = MathNode("Add", "add");
export const SubNode = MathNode("Subtract", "sub");
export const MulNode = MathNode("Multiply", "mul");
export const DivNode = MathNode("Divide", "div");

export class NumberNode extends ClassicPreset.Node {
  constructor(data) {
    super("Number");
    this.type = "num";
    this.width = 190;
    this.addControl("value", new LabeledControl("number", { name: "value", initial: num(data, "value", 0) }));
    this.addOutput("value", new ClassicPreset.Output(number, "value"));
  }
}

export class EqualsNode extends ClassicPreset.Node {
  constructor(data) {
    super("Equals");
    this.type = "eq";
    this.width = 200;
    this.addInput("a", numberInput("a", num(data, "a", 0)));
    this.addInput("b", numberInput("b", num(data, "b", 0)));
    this.addOutput("value", new ClassicPreset.Output(boolean, "bool"));
  }
}

export class CompareNode extends ClassicPreset.Node {
  constructor(data) {
    super("Compare");
    this.type = "cmp";
    this.width = 230;
    this.addInput("a", numberInput("a", num(data, "a", 0)));
    this.addInput("b", numberInput("b", num(data, "b", 0)));
    this.addControl("op", new LabeledControl("select", {
      name: "if a is",
      initial: (data && data.op) || "=",
      options: CMP_OPS
    }));
    this.addOutput("value", new ClassicPreset.Output(boolean, "bool"));
  }
}

export class MatrixNode extends ClassicPreset.Node {
  constructor(data) {
    super("Matrix");
    this.type = "mtx";
    this.width = 220;
    this.addInput("in", tickIn("on"));
    this.addControl("frame", new MatrixControl({ initial: (data && data.frame) || DEFAULT_FRAME }));
    this.addOutput("out", new ClassicPreset.Output(pulse, "then"));
  }
}

export class BuzzerNode extends ClassicPreset.Node {
  constructor(data) {
    super("Buzzer");
    this.type = "buz";
    this.width = 190;
    this.addInput("in", tickIn("beep"));
    this.addControl("freq", new LabeledControl("number", { name: "Hz", initial: num(data, "freq", 440) }));
    this.addControl("ms", new LabeledControl("number", { name: "ms", initial: num(data, "ms", 200) }));
    this.addOutput("out", new ClassicPreset.Output(pulse, "then"));
  }
}

export class PixelsNode extends ClassicPreset.Node {
  constructor() {
    super("Pixels");
    this.type = "pix";
    this.width = 190;
    this.addInput("in", tickIn("glow"));
    this.addOutput("out", new ClassicPreset.Output(pulse, "then"));
  }
}

export class VibratorNode extends ClassicPreset.Node {
  constructor(data) {
    super("Vibrator");
    this.type = "vib";
    this.width = 190;
    this.addInput("in", tickIn("buzz"));
    this.addControl("ms", new LabeledControl("number", { name: "ms", initial: num(data, "ms", 200) }));
    this.addControl("power", new LabeledControl("number", { name: "power", initial: num(data, "power", 50) }));
    this.addOutput("out", new ClassicPreset.Output(pulse, "then"));
  }
}

export class TextNode extends ClassicPreset.Node {
  constructor(data) {
    super("Text");
    this.type = "txt";
    this.width = 190;
    this.addInput("in", tickIn("say"));
    this.addControl("text", new LabeledControl("text", { name: "text", initial: (data && data.text) || "HELLO" }));
    this.addControl("speed", new LabeledControl("number", { name: "ms/step", initial: num(data, "speed", 100) }));
    this.addOutput("out", new ClassicPreset.Output(pulse, "then"));
  }
}

export class VarNode extends ClassicPreset.Node {
  constructor(data) {
    super((data && data.label) || "Var");
    this.type = "var";
    this.width = 160;
    this.addOutput("slot", new ClassicPreset.Output(slot, "var"));
    this.addOutput("value", new ClassicPreset.Output(number, "value"));
  }
}

export class SetNode extends ClassicPreset.Node {
  constructor(data) {
    super("Set");
    this.type = "set";
    this.width = 190;
    this.addInput("in", tickIn("tick"));
    this.addInput("slot", new ClassicPreset.Input(slot, "var"));
    this.addInput("value", numberInput("value", num(data, "imm", num(data, "value", 1))));
    this.addOutput("out", new ClassicPreset.Output(pulse, "then"));
  }
}

export class SleepNode extends ClassicPreset.Node {
  constructor(data) {
    super("Sleep");
    this.type = "sleep";
    this.width = 190;
    this.addInput("in", tickIn("tick"));
    this.addControl("ms", new LabeledControl("number", { name: "ms", initial: num(data, "ms", 500) }));
    this.addOutput("out", new ClassicPreset.Output(pulse, "then"));
  }
}

export class IfNode extends ClassicPreset.Node {
  constructor(data) {
    super("If");
    this.type = "if";
    this.width = 190;
    this.addInput("in", tickIn("tick"));
    this.addInput("slot", new ClassicPreset.Input(slot, "var"));
    this.addInput("value", new ClassicPreset.Input(boolean, "if"));
    this.addOutput("true", new ClassicPreset.Output(pulse, "true"));
    this.addOutput("false", new ClassicPreset.Output(pulse, "false"));
  }
}

export function makeNode(type, data) {
  let node;
  if (type === "btn") node = new ButtonNode(data);
  else if (type === "mbtn") node = new ModulinoButtonsNode();
  else if (type === "knob") node = new KnobNode();
  else if (type === "mtx") node = new MatrixNode(data);
  else if (type === "buz") node = new BuzzerNode(data);
  else if (type === "pix") node = new PixelsNode();
  else if (type === "vib") node = new VibratorNode(data);
  else if (type === "var") node = new VarNode(data);
  else if (type === "set") node = new SetNode(data);
  else if (type === "sleep") node = new SleepNode(data);
  else if (type === "if") node = new IfNode(data);
  else if (type === "num") node = new NumberNode(data);
  else if (type === "add") node = new AddNode(data);
  else if (type === "sub") node = new SubNode(data);
  else if (type === "mul") node = new MulNode(data);
  else if (type === "div") node = new DivNode(data);
  else if (type === "eq") node = new EqualsNode(data);
  else if (type === "cmp") node = new CompareNode(data);
  else node = new TextNode(data);
  if (data && data.id) node.id = data.id;
  return node;
}

export function controlValue(node, key, fallback) {
  const c = node.controls && node.controls[key];
  if (!c || c.value == null || c.value === "") return fallback;
  return c.value;
}

export function inputControlValue(node, key, fallback) {
  const input = node.inputs && node.inputs[key];
  const c = input && input.control;
  if (!c || c.value == null || c.value === "") return fallback;
  return c.value;
}
