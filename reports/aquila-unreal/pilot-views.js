// Round 22. Only the report changes. Every state is an existing Blender still.
(() => {
  const viewer = document.getElementById("r22-views");
  if (!viewer) return;
  const choices = viewer.querySelectorAll("select");
  const [fighter, view] = choices;
  const flip = viewer.querySelector("button");
  const frames = Array.from(viewer.querySelectorAll("[data-shot]"));
  const status = viewer.querySelector("[role=status]");
  let alternate = false;
  function show() {
    const atSeat = ["gallery", "detail"].includes(view.value);
    const atHull = ["whole", "plan"].includes(view.value);
    flip.hidden = !(atSeat || atHull);
    flip.textContent = atSeat
      ? (alternate ? "Show pilot" : "Show empty seat")
      : (alternate ? "Show new canopy" : "Show original hull");
    const prefix = !alternate ? "" : atSeat ? "empty-" : atHull ? "prior-" : "";
    const key = fighter.value + "-" + prefix + view.value;
    for (const frame of frames) {
      frame.hidden = frame.dataset.shot !== key;
      if (frame.hidden) continue;
      status.textContent = frame.dataset.description;
      const img = frame.querySelector("img");
      if (img) img.loading = "eager";
    }
  }
  fighter.addEventListener("change", show);
  view.addEventListener("change", () => { alternate = false; show(); });
  flip.addEventListener("click", () => { alternate = !alternate; show(); });
  show();
  viewer.querySelector("[data-controls]").hidden = false;
})();
