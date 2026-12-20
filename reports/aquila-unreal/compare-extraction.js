// Both local trips share chapter timestamps. Switching takes keeps the playhead.
(() => {
    for (const bar of document.querySelectorAll("[data-trip-compare]")) {
        const panel = bar.closest("figure");
        const video = panel?.querySelector("video");
        if (!video) continue;
        const versions = [...bar.querySelectorAll("[data-cut]")];
        const stills = [...bar.querySelectorAll("[data-pause-at]")];
        const cues = [...panel.querySelectorAll("[data-trip-at]")];
        const chapters = [...panel.querySelectorAll("[data-tour-mark]")];
        let pending = null;
        function sync() {
            const time = pending ?? video.currentTime;
            const current = cues.findLast(item => +item.dataset.tripAt <= time);
            const chapter = chapters.findLast(item => +item.dataset.tourMark <= time);
            for (const item of cues) item.hidden = item !== current;
            for (const item of chapters) {
                if (item === chapter) item.setAttribute("aria-current", "time");
                else item.removeAttribute("aria-current");
            }
        }
        function seek(time) {
            if (video.readyState >= 1) {
                pending = null;
                video.currentTime = Math.min(time, video.duration);
            } else {
                pending = time;
                if (video.networkState === 0 || video.preload === "none") {
                    video.preload = "auto";
                    video.load();
                }
            }
            sync();
        }
        video.addEventListener("loadedmetadata", () => {
            if (pending !== null) seek(pending);
            else sync();
        });
        for (const event of ["seeking", "timeupdate", "ended"]) video.addEventListener(event, sync);
        for (const button of versions) button.addEventListener("click", () => {
            if (button.getAttribute("aria-pressed") === "true") return;
            const time = pending ?? video.currentTime;
            const resume = !video.paused && !video.ended;
            const rate = video.playbackRate;
            for (const item of versions) item.setAttribute("aria-pressed", String(item === button));
            video.pause();
            video.poster = button.dataset.poster;
            video.preload = "auto";
            pending = time;
            video.defaultPlaybackRate = rate;
            video.src = button.dataset.cut;
            video.load();
            video.playbackRate = rate;
            if (resume) video.play().catch(() => video.focus());
            sync();
        });
        for (const button of stills) button.addEventListener("click", () => {
            video.pause();
            seek(+button.dataset.pauseAt);
        });
        bar.hidden = false;
        sync();
    }
})();
