"use strict";
const film = document.getElementById("film");
const jumps = document.querySelectorAll("button[data-time]");
function active() {
  const chapter = Math.floor(film.currentTime / 4) * 4;
  for (const button of jumps) {
    if (+button.dataset.time === chapter)
      button.setAttribute("aria-current", "true");
    else button.removeAttribute("aria-current");
  }
}
for (const button of jumps) {
  button.addEventListener("click", () => {
    film.currentTime = +button.dataset.time;
    film.play().catch(() => film.focus());
    active();
  });
}
film.addEventListener("timeupdate", active);

const descriptions = {
  normal:
    "Each flat triangle has a single normal. Red, green and blue encode its X, Y and Z components.",
  distance:
    "Nearby surfaces appear bright. The intensity falls to half at the focus distance. Rays that miss are black.",
  albedo:
    "The same paint covers the whole knot. Removing lights and reflections makes its crossings hard to read.",
  point:
    "Both emitters shrink to points. Look under the bottom loop for the two hard-edged shadows. This view uses 16 samples.",
  local:
    "The mirror recursion stops immediately. The highlights from the two lights remain on the bronze.",
  one: "Look at the penumbra beneath the knot. A single light sample can either hit the emitter or be blocked.",
};
const menu = document.getElementById("pass");
const overlay = document.getElementById("overlay");
const detail = document.getElementById("detail");
const wipe = document.getElementById("wipe");
function compare() {
  const name = menu.value;
  overlay.src = "media/" + name + ".png";
  overlay.alt = menu.selectedOptions[0].textContent;
  detail.textContent = descriptions[name];
}
function move() {
  wipe.parentElement.style.setProperty("--position", wipe.value + "%");
}
menu.addEventListener("change", compare);
wipe.addEventListener("input", move);
compare();
move();
