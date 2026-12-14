// Jump within the local video. The report can move its first figure above the folded thread.
(() => {
    const install = () => {
        document.querySelectorAll("[data-tour-mark]").forEach(button => {
            const video = button.closest("figure")?.querySelector("video");
            if (!video) return;
            button.addEventListener("click", () => {
                const seek = () => {
                    document.querySelectorAll("video").forEach(other => {
                        if (other !== video && !other.paused) other.pause();
                    });
                    video.currentTime = Number(button.dataset.tourMark);
                    video.play().catch(() => video.focus());
                };
                if (video.readyState >= 1) seek();
                else {
                    video.addEventListener("loadedmetadata", seek, {once: true});
                    if (video.networkState === 0) video.load();
                }
            });
        });
    };
    if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", install, {once: true});
    else install();
})();
