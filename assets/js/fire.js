// fire.js - the classic Doom fire, the same idea as my Ignite project.
// The screen is a grid of "heat" numbers. The bottom row is the hottest.
// Every frame each cell copies the heat below it, loses a little, and drifts.

var canvas = document.getElementById('fire');
var paint = canvas.getContext('2d');

// 37 colours from cold (black) to hot (white)
var colours = ['070707','1f0707','2f0f07','470f07','571707','671f07','771f07','8f2707','9f2f07','af3f07',
	'bf4707','c74707','df4f07','df5707','df5707','d75f07','d7670f','cf6f0f','cf770f','cf7f0f',
	'cf8717','c78717','c78f17','c7971f','bf9f1f','bf9f1f','bfa727','bfa727','bfaf2f','b7af2f',
	'b7b72f','b7b737','cfcf6f','dfdf9f','efefc7','ffffff','ffffff'];
var hottest = colours.length - 1;

var wide, tall, heat, picture;
var mouseX = -100;
var running = true;

function setup() {
	wide = Math.ceil(canvas.clientWidth / 5);    // one fire pixel = 5 screen pixels
	tall = 90;
	canvas.width = wide;
	canvas.height = tall;
	heat = new Array(wide * tall).fill(0);
	picture = paint.createImageData(wide, tall);
}

function spread() {
	var x, y;

	// bottom row: the fire source, hotter near the mouse
	for (x = 0; x < wide; x++) {
		var strength = 22 + Math.floor(Math.random() * 6);
		if (Math.abs(x - mouseX) < 14) strength = hottest;
		heat[(tall - 1) * wide + x] = strength;
	}

	// every other cell takes heat from the cell below it
	for (y = 1; y < tall; y++) {
		for (x = 0; x < wide; x++) {
			var from = y * wide + x;
			var drift = Math.floor(Math.random() * 3);
			var newX = (x - drift + 1 + wide) % wide;
			var cooled = heat[from] - (Math.random() < 0.68 ? 1 : 0);
			if (cooled < 0) cooled = 0;
			heat[(y - 1) * wide + newX] = cooled;
		}
	}
}

function draw() {
	for (var p = 0; p < heat.length; p++) {
		var level = heat[p];
		var hex = colours[level];
		picture.data[p * 4] = parseInt(hex.substring(0, 2), 16);
		picture.data[p * 4 + 1] = parseInt(hex.substring(2, 4), 16);
		picture.data[p * 4 + 2] = parseInt(hex.substring(4, 6), 16);
		picture.data[p * 4 + 3] = level === 0 ? 0 : 255;   // cold cells are see-through
	}
	paint.putImageData(picture, 0, 0);
}

var lastTime = 0;
function loop(time) {
	if (running && time - lastTime > 40) {       // about 25 frames a second
		spread();
		draw();
		lastTime = time;
	}
	requestAnimationFrame(loop);
}

function start() {
	setup();
	if (window.matchMedia('(prefers-reduced-motion: reduce)').matches) {
		for (var n = 0; n < 120; n++) spread();  // one still picture, no animation
		draw();
		return false;
	}
	return true;
}

canvas.parentElement.addEventListener('pointermove', function (e) {
	mouseX = Math.floor((e.clientX - canvas.getBoundingClientRect().left) / 5);
});
canvas.parentElement.addEventListener('pointerleave', function () { mouseX = -100; });

var oldWidth = window.innerWidth;
window.addEventListener('resize', function () {
	if (window.innerWidth !== oldWidth) {        // ignore phone address-bar resizes
		oldWidth = window.innerWidth;
		start();
	}
});

// stop working when the fire is scrolled out of view
new IntersectionObserver(function (entries) {
	running = entries[0].isIntersecting;
}).observe(canvas);

if (start()) requestAnimationFrame(loop);
