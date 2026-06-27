"use strict";

// Deck page — kept deliberately old-Safari friendly (iOS 9 / Safari 9):
// ES5 only, XMLHttpRequest instead of fetch, no arrow functions, no
// template literals, no async/await, flexbox layout (no CSS grid).

var grid = document.getElementById("grid");
var statusEl = document.getElementById("status");
var titleEl = document.getElementById("title");
var columns = 3;

function setStatus(text, ok) {
	statusEl.textContent = text;
	statusEl.style.color = ok ? "#5ad17a" : "#d1675a";
}

// Minimal XHR helper. onOk gets the response text; onErr gets nothing.
function request(method, url, body, onOk, onErr) {
	var xhr = new XMLHttpRequest();
	xhr.open(method, url, true);
	if (body) {
		xhr.setRequestHeader("Content-Type", "application/json");
	}
	xhr.onreadystatechange = function () {
		if (xhr.readyState !== 4) {
			return;
		}
		if (xhr.status >= 200 && xhr.status < 300) {
			onOk(xhr.responseText);
		} else {
			onErr();
		}
	};
	xhr.onerror = onErr;
	xhr.send(body || null);
}

function press(id, el) {
	el.className = "btn flash";
	request(
		"POST",
		"/api/action",
		JSON.stringify({ id: id }),
		function () {
			el.className = "btn";
			setStatus("ok", true);
		},
		function () {
			el.className = "btn";
			setStatus("action failed", false);
		}
	);
}

function makeButton(b) {
	var el = document.createElement("button");
	el.className = "btn";
	// Width is set here (not in CSS) so we don't depend on CSS grid.
	el.style.width = "calc(" + 100 / columns + "% - 10px)";
	el.appendChild(document.createTextNode(b.label || b.id || "?"));
	if (b.color) {
		el.style.background = b.color;
	}
	el.onclick = function () {
		press(b.id, el);
	};
	return el;
}

function render(cfg) {
	titleEl.textContent = cfg.title || "OBS Deck";
	columns = cfg.columns || 3;
	grid.innerHTML = "";

	var buttons = cfg.buttons || [];
	if (!buttons.length) {
		grid.innerHTML =
			'<div class="empty">No buttons yet. Configure on your computer, then reload.</div>';
		return;
	}
	for (var i = 0; i < buttons.length; i++) {
		grid.appendChild(makeButton(buttons[i]));
	}
}

function load() {
	request(
		"GET",
		"/api/config",
		null,
		function (text) {
			try {
				render(JSON.parse(text));
				setStatus("ready", true);
			} catch (e) {
				setStatus("bad config", false);
			}
		},
		function () {
			setStatus("can't reach OBS", false);
		}
	);
}

load();
// Reload the layout when the tab is refocused, so edits show up.
document.addEventListener("visibilitychange", function () {
	if (!document.hidden) {
		load();
	}
});
