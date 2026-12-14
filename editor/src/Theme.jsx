import { Presets } from "rete-react-plugin";

const ClassicNode = Presets.classic.Node;
const ClassicConnection = Presets.classic.Connection;

function accentFor(type) {
  if (type === "btn" || type === "mbtn" || type === "knob") return "#3dcf8e";
  if (type === "set" || type === "if" || type === "sleep" || type === "var") return "#5b9dff";
  if (type === "num" || type === "add" || type === "sub" || type === "mul" || type === "div" || type === "cmp" || type === "eq") return "#5b9dff";
  return "#b57bff";
}

function socketKind(socket) {
  const name = socket && socket.name;
  if (name === "number" || name === "value") return "number";
  if (name === "boolean") return "boolean";
  if (name === "slot") return "slot";
  if (name === "pulses") return "pulses";
  return "pulse";
}

const STROKE = { pulse: "#ffc43d", pulses: "#ff7a2e", number: "#5ec8ff", boolean: "#7dffb3", slot: "#d4a5ff" };

const SOCKET_TITLE = { pulse: "tick", pulses: "many ticks", number: "number", boolean: "yes/no", slot: "var" };

export function StudioNode(props) {
  const accent = accentFor(props.data && props.data.type);
  return (
    <ClassicNode
      {...props}
      styles={(p) => `
        background: #1b1c1f;
        border: 1px solid ${p.selected ? accent : "#2f2f36"};
        border-radius: 16px;
        overflow: visible;
        box-shadow: 0 12px 28px #0008;
        .title {
          color: #f4f4f6;
          font-size: 16px;
          font-weight: 650;
          text-align: center;
          padding: 12px 8px 10px;
          border-radius: 14px 14px 0 0;
          background: linear-gradient(180deg, ${accent} 0%, ${accent}66 38%, transparent 100%);
        }
        .input-title, .output-title {
          color: #d2d2d6;
          font-size: 12px;
          font-weight: 600;
        }
        .input-control {
          width: auto;
          max-width: 180px;
        }
      `}
    />
  );
}

export function StudioSocket(props) {
  const kind = socketKind(props.data);
  return (
    <div className={"sock-hit sock-" + kind} title={SOCKET_TITLE[kind] || kind}>
      <span className="sock-shape" />
    </div>
  );
}

export function StudioConnection(props) {
  const kind = (props.data && props.data.kind) || "pulse";
  const stroke = STROKE[kind] || STROKE.pulse;
  const dash = kind === "pulse" || kind === "pulses" ? "7 8" : "none";
  return (
    <ClassicConnection
      {...props}
      styles={() => "stroke:" + stroke + ";stroke-width:3px;stroke-dasharray:" + dash + ";"}
    />
  );
}
