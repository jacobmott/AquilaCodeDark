// Round 21. Measure a transverse section of each existing fitted hull in metres.
(() => {
  const panel = document.getElementById("r21-pilots");
  if (!panel) return;
  const lens = panel.querySelector("input[type=range]");
  const readout = panel.querySelector("[role=status]");
  const cards = Array.from(panel.querySelectorAll("[data-station]"));
  const specs = cards.map(card => JSON.parse(card.dataset.station));
  const size = JSON.parse(panel.dataset.sizes);
  const gallery = JSON.parse(panel.dataset.gallery);

  function update() {
    const f = size.screenWidth / (2 * Math.tan(Number(lens.value) * Math.PI / 360));
    readout.textContent = lens.value + "°";
    cards.forEach((card, i) => {
      const diameter = f * size.helmetDiameter / specs[i].range;
      const disk = card.querySelector("[data-disk]");
      disk.style.width = disk.style.height = diameter + "px";
      card.querySelector("[data-width]").textContent = diameter.toFixed(1) + " px";
    });
  }
  update();
  lens.disabled = false;
  lens.addEventListener("input", update);

  async function section(card, spec) {
    const canvas = card.querySelector("canvas");
    const response = await fetch(canvas.dataset.model);
    if (!response.ok) throw Error("Model unavailable");
    const data = await response.arrayBuffer();
    const n = new DataView(data).getUint32(12, true);
    const gltf = JSON.parse(new TextDecoder().decode(new Uint8Array(data, 20, n)));
    const mesh = gltf.meshes.find(m => m.name === "FighterHull").primitives[0];
    // Same two tightly packed, identity-transform exports as round 19.
    function read(index, type, width, ArrayType) {
      const acc = gltf.accessors[index], view = gltf.bufferViews[acc.bufferView];
      if (acc.componentType !== type || view.byteStride || acc.sparse) throw Error("Unexpected layout");
      return new ArrayType(data, 28 + n + (view.byteOffset || 0) + (acc.byteOffset || 0), width * acc.count);
    }
    const p = read(mesh.attributes.POSITION, 5126, 3, Float32Array);
    const indices = read(mesh.indices, 5123, 1, Uint16Array);
    const [station, lateral, up] = spec.helmetCenter;
    const ctx = canvas.getContext("2d");
    ctx.setTransform(160, 0, 0, -160, 480, 224 + up * 160);
    ctx.fillStyle = "#091624";
    ctx.fillRect(-3, up-2, 6, 3.4);
    ctx.beginPath();
    for (let i = -6; i <= 6; i++) {
      ctx.moveTo(i/2, up-2); ctx.lineTo(i/2, up+1.4);
      ctx.moveTo(-3, up+i/2); ctx.lineTo(3, up+i/2);
    }
    ctx.strokeStyle = "#203649"; ctx.lineWidth = 0.009; ctx.stroke();

    // Crossing two edges yields one section segment. In this GLB, X is forward, Y up, Z right.
    ctx.beginPath();
    for (let t = 0; t < indices.length; t += 3) {
      let first = true;
      for (let j = 0; j < 3; j++) {
        const a = 3 * indices[t+j], b = 3 * indices[t+(j+1)%3];
        if ((p[a] < station) === (p[b] < station)) continue;
        const u = (station - p[a]) / (p[b] - p[a]);
        const right = p[a+2] + u*(p[b+2]-p[a+2]);
        const height = p[a+1] + u*(p[b+1]-p[a+1]);
        if (first) ctx.moveTo(right, height);
        else ctx.lineTo(right, height);
        first = false;
      }
    }
    ctx.lineCap = "round";
    ctx.strokeStyle = "#c3d8e6"; ctx.lineWidth = 0.034; ctx.stroke();

    const eye = gallery.floor + gallery.eyeAboveFloor - spec.lift;
    const shoulder = up - size.shoulderDropFromCenter;
    const half = size.shoulderWidth / 2;
    function dot(x, y, radius, color) {
      ctx.fillStyle = color;
      ctx.beginPath(); ctx.arc(x, y, radius, 0, 2*Math.PI); ctx.fill();
    }
    for (const [x, z, hits] of [[lateral, up, spec.crossings.helmet], [lateral-half, shoulder, spec.crossings.nearShoulder]]) {
      ctx.beginPath();
      ctx.moveTo(gallery.lateral, eye); ctx.lineTo(x, z);
      ctx.strokeStyle = "#57cbd8"; ctx.lineWidth = 0.022; ctx.stroke();
      for (const hit of hits) dot(...hit, 0.049, "#ff7d78");
    }
    dot(lateral, up, size.helmetDiameter/2, "#ffc565");
    ctx.beginPath(); ctx.moveTo(lateral-half, shoulder); ctx.lineTo(lateral+half, shoulder);
    ctx.lineWidth = 0.064; ctx.strokeStyle = "#ffc565"; ctx.stroke();
  }
  cards.forEach((card, i) => section(card, specs[i]).catch(() => {
    card.querySelector("canvas").replaceWith("Local section unavailable.");
  }));
})();
