// Static report preview. No connection to the game.
(() => {
  const panel = document.getElementById("r25-rooms");
  if (!panel) return;
  const views = Array.from(panel.querySelectorAll("[data-room]"));
  const buttons = Array.from(panel.querySelectorAll("button[data-go]"));
  const hold = panel.querySelector("[data-hold]");
  let stop = "hangar";
  function show(key) {
    views.forEach(view => { view.hidden = view.dataset.room !== key; });
    buttons.forEach(button => {
      const active = button.dataset.go === key;
      button.setAttribute("aria-pressed", String(active));
      button.style.background = active ? "#155d82" : "transparent";
      button.style.color = active ? "white" : "inherit";
    });
    hold.hidden = stop !== "berth";
    hold.setAttribute("aria-pressed", String(stop === "berth" && key === "pilot"));
    if (stop === "berth") {
      panel.querySelectorAll('[data-room="pilot"] img').forEach(img => { img.loading = "eager"; });
    }
  }
  function closer() {
    if (stop === "berth") show("pilot");
  }
  function restore() {
    if (hold.getAttribute("aria-pressed") === "true") show(stop);
  }
  buttons.forEach(button => button.addEventListener("click", () => {
    stop = button.dataset.go;
    show(stop);
  }));
  hold.addEventListener("pointerdown", e => {
    if (!e.isPrimary || e.button !== 0) return;
    hold.setPointerCapture(e.pointerId);
    closer();
  });
  for (const event of ["pointerup", "pointercancel", "lostpointercapture", "blur"]) {
    hold.addEventListener(event, restore);
  }
  hold.addEventListener("contextmenu", e => e.preventDefault());
  for (const event of ["keydown", "keyup"]) {
    hold.addEventListener(event, e => {
      if (e.key !== " " && e.key !== "Enter") return;
      e.preventDefault();
      if (!e.repeat) event === "keydown" ? closer() : restore();
    });
  }
  window.addEventListener("blur", restore);
  document.addEventListener("visibilitychange", restore);
  show(stop);
  panel.querySelector("[data-controls]").hidden = false;
})();
