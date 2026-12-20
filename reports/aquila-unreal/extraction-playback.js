// Keep the guide under the picture so it never hides a ship or a control.
(() => {
    const guide = document.querySelector("[data-extraction-guide]");
    const figure = guide?.closest("figure");
    const video = figure?.querySelector("video");
    if (!video) return;
    const cues = [...guide.children];
    const chapters = [...figure.querySelectorAll("[data-tour-mark]")];
    const sync = () => {
        const current = video.currentTime;
        const line = cues.findLast(item => Number(item.dataset.at) <= current);
        const chapter = chapters.findLast(item => Number(item.dataset.tourMark) <= current);
        for (const item of cues) item.hidden = item !== line;
        for (const button of chapters) {
            if (button === chapter) button.setAttribute("aria-current", "time");
            else button.removeAttribute("aria-current");
        }
    };
    for (const event of ["loadedmetadata", "timeupdate", "seeking", "ended"])
        video.addEventListener(event, sync);
    sync();
})();
