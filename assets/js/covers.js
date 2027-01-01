// Looks in the covers folder for each book, e.g. covers/shadow-of-war-front.jpg
var types = ['jpg', 'png', 'webp', 'jpeg'];
function findCover(name, done, i) {
  i = i || 0;
  if (i >= types.length) return;          // no picture: keep the plain design
  var img = new Image();
  img.alt = '';
  img.onload = function () { done(img); };
  img.onerror = function () { findCover(name, done, i + 1); };
  img.src = 'covers/' + name + '.' + types[i];
}
document.querySelectorAll('.shelf .book').forEach(function (book) {
  var spine = book.querySelector('.spine');
  var front = book.querySelector('.cover');
  var name = spine.textContent.trim().toLowerCase().replace(/[^a-z0-9]+/g, '-');
  findCover(name + '-front', function (img) { front.replaceChildren(img); });
  findCover(name + '-spine', function (img) { spine.replaceChildren(img); });
});
