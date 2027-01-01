const $ = selector => document.querySelector(selector);
const tiles = [...document.querySelectorAll('.tile')], modal = $('dialog');
let active, stopClip;
function select(index) {
  active = (index + tiles.length) % tiles.length;
  const tile = tiles[active];
  $('#large').src = tile.href;
  $('#large').alt = tile.textContent + ' dual-screen capture';
  $('#title').textContent = tile.textContent;
  $('#copy').textContent = tile.dataset.description;
  $('#number').textContent = 'Screen ' + (active + 1) + ' / ' + tiles.length;
}
if (modal.showModal) {
  $('#keys').hidden = false;
  tiles.forEach((tile, i) => {
    tile.setAttribute('aria-haspopup', 'dialog');
    tile.onclick = event => {
      if (event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
      event.preventDefault();
      if (stopClip) stopClip();
      select(i);
      modal.showModal();
    };
  });
}
$('.close').onclick = () => modal.close();
modal.onclick = event => { if (event.target === modal) modal.close(); };
$('.pager button').onclick = () => select(active - 1);
$('.pager button:last-child').onclick = () => select(active + 1);
modal.onkeydown = event => {
  if (event.altKey || event.ctrlKey || event.metaKey || event.shiftKey) return;
  switch (event.key) {
    case 'ArrowLeft': select(active - 1); break;
    case 'ArrowRight': select(active + 1); break;
    case 'Home': select(0); break;
    case 'End': select(tiles.length - 1); break;
    default: return;
  }
  event.preventDefault();
};

// Load a GIF only on request. Keep the direct link usable without JavaScript.
const clips = [...document.querySelectorAll('.clip')];
for (const clip of clips) {
  const image = clip.querySelector('img');
  const still = image.src;
  const label = clip.querySelector('strong');
  function stop() {
    stopClip = undefined;
    clip.classList.remove('playing');
    image.src = still;
    label.textContent = 'Play';
  }
  image.onerror = () => { if (clip.classList.contains('playing')) stop(); };
  clip.onclick = event => {
    if (event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
    event.preventDefault();
    if (clip.classList.contains('playing')) return stop();
    if (stopClip) stopClip();
    stopClip = stop;
    clip.classList.add('playing');
    image.src = clip.href;
    label.textContent = 'Stop';
  };
}
