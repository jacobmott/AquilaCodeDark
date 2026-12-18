// Keep each slow replay inside the same uncut recording.
document.querySelectorAll("[data-effects]").forEach(controls => {
    const video = controls.closest("figure")?.querySelector("video");
    if (!video) return;
    const cue = controls.querySelector("[data-cue]");
    const opening = cue.textContent;
    // Timings from the matching standard Windows run. Keep the video unobstructed.
    const describe = () => {
        const t = video.currentTime;
        const text = t < 2.3 ? opening :
            t < 12.9 ? "Blue bursts mark shield hits. Orange fire marks damage beneath the shield." :
            t < 13.4 ? "Watch Glacier’s nose on the lower right." :
            t < 14.9 ? "Glacier’s front turret went offline at 13.4 seconds." :
            t < 15.4 ? "Watch Delta’s right wing at the top." :
            t < 17 ? "Delta’s right turret went offline at 15.4 seconds." :
            t < 68.225 ? "Delta has its left turret. Glacier has its rear turret." :
            "Delta wins. Glacier breaks apart.";
        if (cue.textContent !== text) cue.textContent = text;
    };
    video.addEventListener("seeked", describe);
    let stop = 0;
    const reset = () => {
        stop = 0;
        video.playbackRate = 1;
    };
    video.addEventListener("timeupdate", () => {
        describe();
        if (stop && video.currentTime >= stop) {
            video.pause();
            reset();
        }
    });
    controls.addEventListener("click", event => {
        const button = event.target.closest("button[data-at]");
        if (!button) return;
        document.querySelectorAll("video").forEach(other => {
            if (other !== video && !other.paused) other.pause();
        });
        reset();
        video.currentTime = Number(button.dataset.at);
        if (button.dataset.until) {
            stop = Number(button.dataset.until);
            video.playbackRate = .25;
        }
        video.play().catch(() => video.focus());
    });
});
