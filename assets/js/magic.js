// magic.js - splash, typed intro, bookshelf and folders.
// Only for loops and if-else, one effect at a time.

var calm = window.matchMedia('(prefers-reduced-motion: reduce)').matches;

// ---------- 1. Splash ----------
function splash(x, y) {
	var ring = document.createElement('span');
	ring.className = 'ring';
	ring.style.left = x + 'px';
	ring.style.top = y + 'px';
	document.body.appendChild(ring);
	setTimeout(function () { ring.remove(); }, 700);

	for (var i = 0; i < 22; i++) {
		var drop = document.createElement('span');
		var size = 4 + Math.random() * 9;
		drop.className = 'drop';
		drop.style.width = size + 'px';
		drop.style.height = size + 'px';
		drop.style.left = x + 'px';
		drop.style.top = y + 'px';
		drop.style.setProperty('--dx', (Math.random() * 180 - 90) + 'px');   // left or right
		drop.style.setProperty('--up', (-20 - Math.random() * 80) + 'px');   // how high
		document.body.appendChild(drop);
		removeLater(drop);
	}
}
function removeLater(thing) {
	setTimeout(function () { thing.remove(); }, 700);
}

document.addEventListener('click', function (e) {
	var button = e.target.closest('.button, input[type="submit"]');
	if (!button || calm) return;

	var x = e.clientX;
	var y = e.clientY;
	if (x === 0 && y === 0) {                  // pressed with the keyboard
		var box = button.getBoundingClientRect();
		x = box.left + box.width / 2;
		y = box.top + box.height / 2;
	}
	splash(x, y);

	// A link would leave the page before you see the splash, so wait a moment.
	var href = button.getAttribute('href');
	var normalClick = !e.ctrlKey && !e.metaKey && !e.shiftKey && !button.target;
	if (href && href.charAt(0) !== '#' && normalClick) {
		e.preventDefault();
		setTimeout(function () { window.location.href = button.href; }, 400);
	}
});

// ---------- 2. Typed line on the home page ----------
var typed = document.getElementById('typed');
if (typed) {
	var lines = ['std::cout << "I build software.";', 'Chapter One: I write dark fantasy.',
		'git commit -m "new adventure"', 'The Huntsman is out now.'];
	var line = 0;
	var letter = 0;

	function type() {
		letter++;
		typed.textContent = lines[line].substring(0, letter);
		if (letter < lines[line].length) {
			setTimeout(type, 60);
		} else {
			setTimeout(nextLine, 2200);
		}
	}
	function nextLine() {
		line = (line + 1) % lines.length;
		letter = 0;
		type();
	}
	if (calm) typed.textContent = lines[1];
	else type();
}

// ---------- 3. Bookshelf ----------
var books = document.querySelectorAll('.book');
var openNumber = 0;
var userIsLooking = false;

function openBook(number) {
	for (var i = 0; i < books.length; i++) {
		if (i === number) books[i].classList.add('is-open');
		else books[i].classList.remove('is-open');
	}
	openNumber = number;
}

function setUpBook(number) {
	var book = books[number];
	book.addEventListener('mouseenter', function () { userIsLooking = true; openBook(number); });
	book.addEventListener('mouseleave', function () { userIsLooking = false; });
	book.addEventListener('focus', function () { userIsLooking = true; openBook(number); });
	// on phones: first tap opens the book, second tap follows the link
	var wasOpen = false;
	book.addEventListener('pointerdown', function () { wasOpen = book.classList.contains('is-open'); });
	book.addEventListener('click', function (e) {
		if (window.matchMedia('(hover: none)').matches && !wasOpen) {
			e.preventDefault();
			openBook(number);
			userIsLooking = true;
		}
	});
}

for (var b = 0; b < books.length; b++) setUpBook(b);

if (books.length > 0) {
	openBook(0);
	if (!calm) {
		setInterval(function () {             // turn through the books by itself
			if (!userIsLooking) openBook((openNumber + 1) % books.length);
		}, 3000);
	}
}

// ---------- 4. Folders ----------
var folders = document.querySelectorAll('.folder');

function setUpFolder(folder) {
	var flap = folder.querySelector('.flap');
	var papers = folder.querySelectorAll('.paper');

	function setOpen(open) {
		if (open) folder.classList.add('is-open');
		else folder.classList.remove('is-open');
		flap.setAttribute('aria-expanded', open);
		for (var i = 0; i < papers.length; i++) {
			papers[i].tabIndex = open ? 0 : -1;   // hidden papers cannot be tabbed to
		}
	}
	setOpen(false);

	flap.addEventListener('click', function () {
		setOpen(!folder.classList.contains('is-open'));
	});

	// each paper leans toward the mouse
	for (var i = 0; i < papers.length; i++) {
		papers[i].addEventListener('mousemove', function (e) {
			var box = this.getBoundingClientRect();
			this.style.setProperty('--mx', (e.clientX - box.left - box.width / 2) * 0.15 + 'px');
			this.style.setProperty('--my', (e.clientY - box.top - box.height / 2) * 0.15 + 'px');
		});
		papers[i].addEventListener('mouseleave', function () {
			this.style.setProperty('--mx', '0px');
			this.style.setProperty('--my', '0px');
		});
	}
}

for (var f = 0; f < folders.length; f++) setUpFolder(folders[f]);
