// Ghazal book opens a page on top of the site
var poem = document.getElementById('ghazal');
document.getElementById('ghazalBook').addEventListener('click', function (e) {
  var firstTap = e.defaultPrevented;   // on phones the first tap only opens the cover
  e.preventDefault();
  if (!firstTap) poem.showModal();
});
// Phones: keep the fire at the bottom of the screen until the footer arrives
var flame = document.getElementById('fire');
if (flame && window.matchMedia('(max-width: 736px)').matches) {
  document.body.appendChild(flame);
  flame.classList.add('stuck');
  var check = function () {
    var top = document.getElementById('footer').getBoundingClientRect().top;
    if (top < window.innerHeight) flame.classList.add('gone');
    else flame.classList.remove('gone');
  };
  window.addEventListener('scroll', check);
  check();
}
