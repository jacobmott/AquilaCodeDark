// The film is linear until the viewer opts into the recorded branches.
(() => {
    const setup = () => {
        const panel = document.getElementById("crew129");
        const movie = panel?.closest("figure")?.querySelector("video");
        if (!movie) return;
        const at = key => Number(panel.dataset[key]);
        const prompt = panel.querySelector("output");
        const [start, recall, stay] = panel.querySelectorAll("button");
        let frame = 0;
        const idle = text => {
            cancelAnimationFrame(frame);
            frame = 0;
            prompt.textContent = text;
            recall.hidden = stay.hidden = true;
            start.textContent = "Try the decision";
        };
        const jump = (from, to, done) => {
            cancelAnimationFrame(frame);
            recall.hidden = stay.hidden = true;
            start.textContent = "Exit trial";
            movie.currentTime = at(from);
            const stop = at(to) - 1 / 30;
            const update = () => {
                if (!movie.seeking && (movie.currentTime >= stop || movie.ended)) {
                    movie.pause();
                    movie.currentTime = stop;
                    frame = 0;
                    done();
                } else frame = requestAnimationFrame(update);
            };
            frame = requestAnimationFrame(update);
            movie.play().catch(() => { if (frame) idle("Use the player to watch the outcomes."); });
        };
        function decide(second) {
            prompt.textContent = second ? "Twelve logs aboard. Call it back or risk a third load?" :
                "Six logs aboard. Call it back or risk another trip?";
            recall.hidden = stay.hidden = false;
            recall.onclick = () => {
                prompt.textContent = "Lifting off…";
                jump(second ? "second" : "leave", second ? "final" : "stay", () =>
                    idle(second ? "Dropship escaped with twelve logs." : "Dropship escaped with six logs."));
            };
            stay.onclick = () => {
                prompt.textContent = second ? "Holding the road for a third load…" : "Sending all three machines back out…";
                if (second) jump("final", "end", () => idle("Dropship destroyed. All cargo lost."));
                else jump("stay", "second", () => decide(true));
            };
        }
        start.onclick = () => {
            if (frame || !recall.hidden) {
                movie.pause();
                idle("Trial stopped. Use the player to continue.");
                return;
            }
            prompt.textContent = "Watch the first unload. The film will pause for your order.";
            jump("unload", "leave", () => decide(false));
        };
        movie.closest("figure").addEventListener("click", e => {
            if (e.target.closest("[data-tour-mark]")) idle("Watching a chapter.");
        }, true);
        movie.addEventListener("play", () => {
            if (!frame && !recall.hidden) idle("Watching the full film.");
        });
        panel.hidden = false;
    };
    if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", setup, {once:true});
    else setup();
})();
