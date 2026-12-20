// Without scripting the reader still gets all six pictures.
(() => {
    const panel = document.getElementById("charts69");
    if (!panel) return;
    const buttons = panel.querySelectorAll("[data-chart-view]");
    const frames = panel.querySelectorAll("[data-chart-frame]");
    function show(key) {
        for (const frame of frames) frame.hidden = frame.dataset.chartFrame !== key;
        for (const button of buttons) button.setAttribute("aria-pressed", String(button.dataset.chartView === key));
    }
    for (const button of buttons) button.addEventListener("click", () => show(button.dataset.chartView));
    show("1");
})();
