// Put the latest recordings within reach when the report opens.
document.querySelector("#turn .ship-dialogue-library")?.closest("details.row")?.setAttribute("open", "");

// A private listening shortlist. Only the report's numbered pick buttons cast a voice.
for (const review of document.querySelectorAll("article.q .voice-review")) {
  const storageKey = "aquila-voice-shortlist-r365-" + review.dataset.ship;
  const cards = [...review.querySelectorAll("[data-candidate]")];
  const groups = [...review.querySelectorAll(".voice-group")];
  const filter = review.querySelector("[data-shortlist-filter]");
  const count = review.querySelector("[data-shortlist-count]");
  const empty = review.querySelector("[data-shortlist-empty]");
  if (!filter || !count || !empty) continue;
  let saved = [];
  try {
    const value = JSON.parse(localStorage.getItem(storageKey) || "[]");
    if (Array.isArray(value)) saved = value;
  } catch {
    // Marks still work in the open page when storage is unavailable.
  }
  for (const card of cards) {
    const mark = card.querySelector("[data-shortlist-mark]");
    if (mark) mark.checked = saved.includes(card.dataset.candidate);
  }
  function showVoices() {
    const marked = [];
    for (const card of cards) {
      const checked = card.querySelector("[data-shortlist-mark]")?.checked;
      if (checked) marked.push(card.dataset.candidate);
      card.hidden = filter.checked && !checked;
      if (card.hidden) card.querySelector("audio")?.pause();
    }
    for (const group of groups) {
      group.hidden = !group.querySelector("[data-candidate]:not([hidden])");
    }
    count.textContent = String(marked.length);
    empty.hidden = !filter.checked || marked.length > 0;
    return marked;
  }
  for (const control of review.querySelectorAll("[data-shortlist-control]")) control.hidden = false;
  showVoices();
  review.addEventListener("change", event => {
    if (event.target === filter) {
      showVoices();
    } else if (event.target.matches("[data-shortlist-mark]")) {
      const marked = showVoices();
      try {
        localStorage.setItem(storageKey, JSON.stringify(marked));
      } catch {
        // The current marks remain available without persistence.
      }
    }
  });
}
