// more.js - 3D effects and extras. Each part is separate, so you can delete one.
// (magic.js already made the variable "calm".)

// ---------- 1. Progress bar ----------
var bar = document.createElement('div');
bar.id = 'progress';
document.body.appendChild(bar);
window.addEventListener('scroll', function () {
	var room = document.documentElement.scrollHeight - window.innerHeight;
	if (room > 0) bar.style.width = (window.scrollY / room * 100) + '%';
});

// ---------- 2. Quick jump: Ctrl + K (Cmd + K on Mac) ----------
var pages = [['index.html', 'Home'], ['about.html', 'About'], ['books.html', 'Books'], ['projects.html', 'Projects'],
	['portfolio.html', 'Portfolio'], ['photography.html', 'Photography'], ['platformer.html', 'Platformer'], ['lucid-dreaming.html', 'Lucid Dreaming']];
var jump = document.createElement('dialog');
jump.id = 'jump';
var list = '';
for (var p = 0; p < pages.length; p++) {
	list += '<a href="' + pages[p][0] + '">' + pages[p][1] + '</a>';
}
jump.innerHTML = '<input type="text" placeholder="Type a page name, press Enter" aria-label="Page name">' + list;
document.body.appendChild(jump);

var jumpInput = jump.querySelector('input');
var jumpLinks = jump.querySelectorAll('a');

document.addEventListener('keydown', function (e) {
	if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k') {
		e.preventDefault();
		if (!jump.open) jump.showModal();
		jumpInput.focus();
	}
});
jumpInput.addEventListener('input', function () {
	for (var i = 0; i < jumpLinks.length; i++) {
		var match = jumpLinks[i].textContent.toLowerCase().indexOf(jumpInput.value.toLowerCase()) !== -1;
		jumpLinks[i].style.display = match ? 'block' : 'none';
	}
});
jumpInput.addEventListener('keydown', function (e) {
	if (e.key !== 'Enter') return;
	for (var i = 0; i < jumpLinks.length; i++) {
		if (jumpLinks[i].style.display !== 'none') {
			window.location.href = jumpLinks[i].href;
			return;
		}
	}
});

// ---------- 3. 3D tilt and glow ----------
var tiltThings = document.querySelectorAll('.posts > article > .image, .post .image.fit, .page-sheet, .editor');

function addTilt(thing) {
	thing.classList.add('tilt3d');
	thing.addEventListener('pointermove', function (e) {
		if (calm || e.pointerType !== 'mouse') return;
		var box = thing.getBoundingClientRect();
		var across = (e.clientX - box.left) / box.width - 0.5;
		var down = (e.clientY - box.top) / box.height - 0.5;
		thing.style.transform = 'perspective(700px) rotateY(' + (across * 16) + 'deg) rotateX(' + (-down * 16) + 'deg) scale(1.03)';
	});
	thing.addEventListener('pointerleave', function () { thing.style.transform = ''; });
}
for (var t = 0; t < tiltThings.length; t++) addTilt(tiltThings[t]);

var glowThings = document.querySelectorAll('#main .posts > article, #main > .post');

function addGlow(thing) {
	thing.classList.add('glow');
	thing.addEventListener('pointermove', function (e) {
		var box = thing.getBoundingClientRect();
		thing.style.setProperty('--x', (e.clientX - box.left) + 'px');
		thing.style.setProperty('--y', (e.clientY - box.top) + 'px');
	});
}
for (var g = 0; g < glowThings.length; g++) addGlow(glowThings[g]);

// ---------- 4. 3D photo ring: it spins, and you can drag it ----------
var stage = document.querySelector('.ring-stage');
if (stage) {
	var ring = stage.querySelector('.photo-ring');
	var photos = ring.querySelectorAll('img');
	var turn = 0;
	var dragging = false;
	var lastX = 0;

	function arrange() {
		var step = 360 / photos.length;
		// how far each picture must sit from the middle so they do not overlap
		var radius = (ring.offsetWidth / 2 + 12) / Math.tan(Math.PI / photos.length);
		for (var i = 0; i < photos.length; i++) {
			photos[i].style.transform = 'rotateY(' + (i * step) + 'deg) translateZ(' + radius + 'px)';
		}
		ring.dataset.radius = radius;
	}
	function spin() {
		if (!dragging && !calm) turn += 0.15;
		ring.style.transform = 'translateZ(-' + ring.dataset.radius + 'px) rotateY(' + turn + 'deg)';
		requestAnimationFrame(spin);
	}
	stage.addEventListener('pointerdown', function (e) {
		dragging = true;
		lastX = e.clientX;
		stage.setPointerCapture(e.pointerId);
		e.preventDefault();
	});
	stage.addEventListener('pointermove', function (e) {
		if (!dragging) return;
		turn += (e.clientX - lastX) * 0.3;
		lastX = e.clientX;
	});
	stage.addEventListener('pointerup', function () { dragging = false; });
	stage.addEventListener('pointercancel', function () { dragging = false; });
	window.addEventListener('resize', arrange);
	arrange();
	spin();
}

// ---------- 5. 3D skill sphere ----------
var sphere = document.querySelector('.sphere');
if (sphere) {
	var words = sphere.querySelectorAll('span');
	var points = [];
	var speedX = 0.002;
	var speedY = 0.004;

	// spread the words evenly over a ball
	for (var w = 0; w < words.length; w++) {
		var y = 1 - (w + 0.5) * 2 / words.length;
		var r = Math.sqrt(1 - y * y);
		var angle = w * 2.4;
		points.push({ x: Math.cos(angle) * r, y: y, z: Math.sin(angle) * r });
	}
	function roll() {
		var size = Math.min(sphere.offsetWidth * 0.34, sphere.offsetHeight * 0.42);
		for (var i = 0; i < points.length; i++) {
			var pt = points[i];
			// turn around the up-down axis, then the left-right axis
			var x1 = pt.x * Math.cos(speedY) - pt.z * Math.sin(speedY);
			var z1 = pt.x * Math.sin(speedY) + pt.z * Math.cos(speedY);
			var y1 = pt.y * Math.cos(speedX) - z1 * Math.sin(speedX);
			var z2 = pt.y * Math.sin(speedX) + z1 * Math.cos(speedX);
			pt.x = x1; pt.y = y1; pt.z = z2;
			var near = 0.8 + pt.z * 0.25;     // bigger and brighter at the front
			words[i].style.transform = 'translate(-50%, -50%) translate(' + (pt.x * size) + 'px,' + (pt.y * size) + 'px) scale(' + near + ')';
			words[i].style.opacity = Math.min(1, near);
		}
		if (!calm) requestAnimationFrame(roll);
	}
	sphere.addEventListener('pointermove', function (e) {
		var box = sphere.getBoundingClientRect();
		speedY = ((e.clientX - box.left) / box.width - 0.5) * 0.03;
		speedX = -((e.clientY - box.top) / box.height - 0.5) * 0.03;
	});
	roll();
}

// ---------- 6. Project filters ----------
var filterButtons = document.querySelectorAll('[data-filter]');

function setUpFilter(button) {
	button.addEventListener('click', function () {
		for (var i = 0; i < filterButtons.length; i++) {
			filterButtons[i].setAttribute('aria-pressed', filterButtons[i] === button);
		}
		var projects = document.querySelectorAll('[data-kind]');
		for (var k = 0; k < projects.length; k++) {
			var wanted = button.dataset.filter;
			projects[k].hidden = wanted !== 'all' && projects[k].dataset.kind !== wanted;
		}
	});
}
for (var f2 = 0; f2 < filterButtons.length; f2++) setUpFilter(filterButtons[f2]);

// ---------- 7. Swipe in the photo viewer ----------
var viewer = document.getElementById('lightbox');
if (viewer) {
	var startX = 0;
	viewer.addEventListener('touchstart', function (e) { startX = e.changedTouches[0].clientX; }, { passive: true });
	viewer.addEventListener('touchend', function (e) {
		var moved = e.changedTouches[0].clientX - startX;
		if (moved > 50) document.getElementById('lightbox-prev').click();
		if (moved < -50) document.getElementById('lightbox-next').click();
	});
}
