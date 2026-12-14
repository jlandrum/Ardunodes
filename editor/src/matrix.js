export const MATRIX_COLS = 12;
export const MATRIX_ROWS = 8;
export const DEFAULT_FRAME = "30c70effffff7fe3fc0f0060";

export function unpackBits(hex) {
  const bits = [];
  const s = String(hex || "").replace(/[^0-9a-fA-F]/g, "").padEnd(24, "0").slice(0, 24);
  for (let i = 0; i < s.length; i++) {
    const n = parseInt(s[i], 16) || 0;
    bits.push((n >> 3) & 1, (n >> 2) & 1, (n >> 1) & 1, n & 1);
  }
  while (bits.length < 96) bits.push(0);
  return bits.slice(0, 96);
}

export function packBits(bits) {
  let hex = "";
  let acc = 0;
  let n = 0;
  for (let i = 0; i < 96; i++) {
    acc = (acc << 1) | (bits[i] ? 1 : 0);
    if (++n === 4) {
      hex += acc.toString(16);
      acc = 0;
      n = 0;
    }
  }
  return hex;
}

export function frameBytes(hex) {
  const s = String(hex || "").replace(/[^0-9a-fA-F]/g, "").padEnd(24, "0").slice(0, 24).toLowerCase();
  const out = [];
  for (let i = 0; i < 24; i += 2) out.push(parseInt(s.slice(i, i + 2), 16) || 0);
  return out;
}

export function drawMatrix(canvas, hex, opts) {
  if (!canvas) return;
  const ctx = canvas.getContext("2d");
  const step = (opts && opts.step) || 7;
  const ledW = (opts && opts.ledW) || 5.2;
  const ledH = (opts && opts.ledH) || 2.1;
  const ox = (opts && opts.ox) || 6;
  const oy = (opts && opts.oy) || 6;
  ctx.fillStyle = "#141814";
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  const bits = unpackBits(hex);
  for (let r = 0; r < MATRIX_ROWS; r++) {
    for (let c = 0; c < MATRIX_COLS; c++) {
      ctx.save();
      ctx.translate(ox + c * step, oy + r * step);
      ctx.rotate(-Math.PI / 4);
      ctx.fillStyle = bits[r * MATRIX_COLS + c] ? "#ff3b24" : "#2a2018";
      ctx.fillRect(-ledW / 2, -ledH / 2, ledW, ledH);
      ctx.restore();
    }
  }
}

export function hitLed(x, y, opts) {
  const step = (opts && opts.step) || 7;
  const ledW = (opts && opts.ledW) || 5.2;
  const ledH = (opts && opts.ledH) || 2.1;
  const ox = (opts && opts.ox) || 6;
  const oy = (opts && opts.oy) || 6;
  const s = Math.SQRT1_2;
  let best = -1;
  let bestD = 1e9;
  for (let r = 0; r < MATRIX_ROWS; r++) {
    for (let c = 0; c < MATRIX_COLS; c++) {
      const dx = x - (ox + c * step);
      const dy = y - (oy + r * step);
      const lx = s * (dx - dy);
      const ly = s * (dx + dy);
      if (Math.abs(lx) <= ledW / 2 + 0.4 && Math.abs(ly) <= ledH / 2 + 0.6) {
        const d = lx * lx + ly * ly;
        if (d < bestD) {
          bestD = d;
          best = r * MATRIX_COLS + c;
        }
      }
    }
  }
  return best;
}
