// Round 19. Project the two archived fitted hulls at one scale, without loading textures.
(() => {
  const panel = document.getElementById("r19-plans");
  if (!panel) return;
  const tilt = panel.querySelector("[type=range]");
  const marks = panel.querySelector("[type=checkbox]");
  const status = panel.querySelector("[role=status]");

  async function load(canvas) {
    const response = await fetch(canvas.dataset.model);
    if (!response.ok) throw Error(response.status);
    const file = await response.arrayBuffer();
    const header = new DataView(file);
    const length = header.getUint32(12, true);
    const gltf = JSON.parse(new TextDecoder().decode(new Uint8Array(file, 20, length)));
    const mesh = gltf.meshes.find(m => m.name === "FighterHull").primitives[0];

    // These two pinned exports have identity transforms and tightly packed buffers.
    function values(key, type, width, ArrayType) {
      const a = gltf.accessors[key], v = gltf.bufferViews[a.bufferView];
      if (v.byteStride || a.componentType !== type || a.sparse) throw Error("Unexpected layout");
      const offset = 28 + length + (v.byteOffset || 0) + (a.byteOffset || 0);
      return new ArrayType(file, offset, width * a.count);
    }
    const points = values(mesh.attributes.POSITION, 5126, 3, Float32Array);
    const indices = values(mesh.indices, 5123, 1, Uint16Array);
    const [x, y, z] = JSON.parse(canvas.dataset.flash);
    const ctx = canvas.getContext("2d");

    return angle => {
      const c = Math.cos(angle), s = Math.sin(angle);
      ctx.setTransform(20, 0, 0, 20, canvas.width / 2, canvas.height / 2);
      ctx.fillStyle = "#0b1521";
      ctx.fillRect(-24, -22, 48, 44);
      ctx.strokeStyle = "#253545";
      ctx.lineWidth = 0.065;
      ctx.beginPath();
      for (let k = -20; k <= 20; k += 5) {
        ctx.moveTo(-24, k); ctx.lineTo(24, k);
        ctx.moveTo(k, -22); ctx.lineTo(k, 22);
      }
      ctx.stroke();

      // +X is forward, +Y up and +Z across the exported hull.
      const path = new Path2D();
      for (let i = 0; i < indices.length; i += 3) {
        const a = indices[i] * 3, b = indices[i + 1] * 3, d = indices[i + 2] * 3;
        const ya = c * points[a+2] - s * points[a+1];
        const yb = c * points[b+2] - s * points[b+1];
        const yd = c * points[d+2] - s * points[d+1];
        // Use one winding so front and back faces cannot cancel each other.
        path.moveTo(points[a], ya);
        if ((points[b] - points[a]) * (yd - ya) < (points[d] - points[a]) * (yb - ya)) {
          path.lineTo(points[d], yd); path.lineTo(points[b], yb);
        } else {
          path.lineTo(points[b], yb); path.lineTo(points[d], yd);
        }
        path.closePath();
      }
      ctx.fillStyle = "#d5e4ec";
      ctx.fill(path);
      if (marks.checked) {
        for (const side of [-1, 1]) {
          ctx.beginPath();
          ctx.arc(x, side * y * c - z * s, 0.64, 0, Math.PI * 2);
          ctx.lineWidth = 0.26;
          ctx.strokeStyle = "#121b26";
          ctx.stroke();
          ctx.fillStyle = "#ffad49";
          ctx.fill();
        }
      }
    };
  }

  Promise.all(Array.from(panel.querySelectorAll("canvas"), load)).then(draws => {
    let pending;
    function update() {
      cancelAnimationFrame(pending);
      pending = requestAnimationFrame(() => {
        for (const draw of draws) draw(Number(tilt.value) * Math.PI / 180);
        status.textContent = tilt.value + "°";
      });
    }
    tilt.disabled = marks.disabled = false;
    tilt.addEventListener("input", update);
    marks.addEventListener("change", update);
    update();
  }).catch(() => { status.textContent = "Local models unavailable."; });
})();
