// Binder: show one section at a time, like Scrivener
var docs = document.querySelectorAll('.doc');
var links = document.querySelectorAll('.binder aside a');
var now = 0;
function show(n) {
  now = n;
  for (var i = 0; i < docs.length; i++) {
    docs[i].hidden = i !== n;
    links[i].classList.toggle('on', i === n);
  }
  document.getElementById('prev').disabled = n === 0;
  document.getElementById('next').disabled = n === docs.length - 1;
}
function go(n) {
  show(n);
  history.replaceState(null, '', '#s' + (n + 1));
  document.querySelector('.editor-pane').scrollIntoView({ behavior: 'smooth' });
}
links.forEach(function (link, i) {
  link.addEventListener('click', function (e) { e.preventDefault(); go(i); });
});
document.getElementById('prev').onclick = function () { go(now - 1); };
document.getElementById('next').onclick = function () { go(now + 1); };
var start = Number(location.hash.slice(2)) - 1;
show(start >= 0 && start < docs.length ? start : 0);

// Hold the button for 1.5 seconds to download
var hold = document.getElementById('hold');
var timer = null;
var ready = false;
function begin() {
  if (timer) return;
  hold.classList.add('filling');
  timer = setTimeout(function () { ready = true; hold.click(); }, 1500);
}
function stop() {
  clearTimeout(timer);
  timer = null;
  hold.classList.remove('filling');
}
hold.addEventListener('pointerdown', begin);
['pointerup', 'pointerleave', 'pointercancel'].forEach(function (n) { hold.addEventListener(n, stop); });
hold.addEventListener('keydown', function (e) {
  if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); begin(); }
});
hold.addEventListener('keyup', stop);
hold.addEventListener('contextmenu', function (e) { e.preventDefault(); });
hold.addEventListener('click', function (e) {
  if (!ready) e.preventDefault();   // a quick click does nothing
  ready = false;
});
