// Reuse the original recording. Movie frame 49 is frame 44 of the 30 fps replay.
(() => {
    const box = document.getElementById("volley47");
    if (!box || box.closest("#history")) return;
    const video = box.querySelector("video");
    const marks = box.querySelector(".marks47");
    let slow = false;
    function mark() {
        slow = false;
        video.pause();
        video.playbackRate = 1;
        video.currentTime = 1.47;
    }
    function showMarks() {
        marks.hidden = !(video.paused && !video.seeking && video.currentTime >= 44/30 && video.currentTime < 45/30);
    }
    function play(short) {
        slow = short;
        marks.hidden = true;
        video.playbackRate = short ? .25 : 1;
        video.currentTime = short ? 1.05 : 0;
        video.play().catch(() => video.focus());
    }
    for (const event of ["play", "pause", "seeking", "seeked"]) video.addEventListener(event, showMarks);
    video.addEventListener("timeupdate", () => {
        if (slow && !video.seeking && video.currentTime >= 1.95) mark();
    });
    box.querySelector(".freeze47").onclick = mark;
    box.querySelector(".slow47").onclick = () => play(true);
    box.querySelector(".full47").onclick = () => play(false);
    if (video.readyState >= 1) mark();
    else video.addEventListener("loadedmetadata", mark, {once:true});
})();
