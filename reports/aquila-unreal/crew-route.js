// Match stops on the two earlier crew walks, whose routes have different lengths.
(() => {
  const panel = document.getElementById("r24-route");
  if (!panel) return;
  const stops = Array.from(panel.querySelectorAll("[data-stop]"));
  const buttons = Array.from(panel.querySelectorAll("button[data-index]"));
  const clips = Array.from(panel.querySelectorAll("video[data-marks]"));
  const walks = panel.querySelector("details");
  let current = 0;
  function position(clip) {
    clip.pause();
    if (walks.open && clip.readyState > 0) {
      clip.currentTime = JSON.parse(clip.dataset.marks)[current];
    }
  }
  function select(index) {
    current = index;
    stops.forEach((stop, i) => { stop.hidden = i !== index; });
    buttons.forEach((button, i) => {
      button.setAttribute("aria-pressed", String(i === index));
      button.style.background = i === index ? "#155d82" : "transparent";
      button.style.color = i === index ? "white" : "inherit";
    });
    clips.forEach(position);
  }
  clips.forEach(clip => clip.addEventListener("loadedmetadata", () => position(clip)));
  walks.addEventListener("toggle", () => clips.forEach(position));
  buttons.forEach((button, i) => button.addEventListener("click", () => select(i)));
  select(0);
  panel.querySelector("[data-buttons]").hidden = false;
})();
