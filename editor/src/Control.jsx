import { useEffect, useRef, useState } from "react";
import { ClassicPreset } from "rete";
import { DEFAULT_FRAME, drawMatrix, hitLed, packBits, unpackBits } from "./matrix.js";

const EDIT = { step: 9, ledW: 6.6, ledH: 2.6, ox: 10, oy: 10 };

export class LabeledControl extends ClassicPreset.InputControl {
  constructor(type, options) {
    super(type, options || {});
    this.name = (options && options.name) || "";
    this.options = (options && options.options) || [];
  }
}

export class MatrixControl extends ClassicPreset.InputControl {
  constructor(options) {
    super("text", options || {});
    this.name = (options && options.name) || "lights";
  }
}

export function LabeledControlView(props) {
  const [value, setValue] = useState(props.data.value ?? "");
  const number = props.data.type === "number" || props.data.type === "integer";
  const select = props.data.type === "select";
  return (
    <label className={props.data.name ? "ctrl" : "ctrl compact"} onPointerDown={(e) => e.stopPropagation()} onDoubleClick={(e) => e.stopPropagation()}>
      {props.data.name ? <span>{props.data.name}</span> : null}
      {select ? (
        <select
          value={value}
          onChange={(e) => {
            setValue(e.target.value);
            props.data.setValue(e.target.value);
          }}
        >
          {(props.data.options || []).map((opt) => (
            <option key={opt.value} value={opt.value}>{opt.label}</option>
          ))}
        </select>
      ) : (
        <input
          type={number ? "number" : "text"}
          value={value}
          onChange={(e) => {
            const next = number ? Number(e.target.value) : e.target.value;
            setValue(number && Number.isNaN(next) ? 0 : next);
            props.data.setValue(number && Number.isNaN(next) ? 0 : next);
          }}
        />
      )}
    </label>
  );
}

export function MatrixControlView(props) {
  const canvasRef = useRef(null);
  const [hex, setHex] = useState(props.data.value || DEFAULT_FRAME);

  useEffect(() => {
    drawMatrix(canvasRef.current, hex, EDIT);
  }, [hex]);

  function commit(next) {
    setHex(next);
    props.data.setValue(next);
  }

  function toggleAt(e) {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const rect = canvas.getBoundingClientRect();
    const x = (e.clientX - rect.left) * (canvas.width / rect.width);
    const y = (e.clientY - rect.top) * (canvas.height / rect.height);
    const i = hitLed(x, y, EDIT);
    if (i < 0) return;
    const bits = unpackBits(hex);
    bits[i] = bits[i] ? 0 : 1;
    commit(packBits(bits));
  }

  return (
    <div className="matrix-ctrl" onPointerDown={(e) => e.stopPropagation()} onDoubleClick={(e) => e.stopPropagation()}>
      <span>lights</span>
      <canvas
        ref={canvasRef}
        className="matrix-edit"
        width="128"
        height="90"
        onClick={toggleAt}
      />
      <div className="matrix-tools">
        <button type="button" onClick={() => commit("0".repeat(24))}>Clear</button>
        <button type="button" onClick={() => commit("f".repeat(24))}>Fill</button>
      </div>
    </div>
  );
}
