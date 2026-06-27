"use strict";

const grid = document.getElementById("grid");
const statusEl = document.getElementById("status");
const titleEl = document.getElementById("title");

function setStatus(text, ok) {
	statusEl.textContent = text;
	statusEl.style.color = ok ? "#5ad17a" : "#d1675a";
}

async function press(id, el) {
	el.classList.add("flash");
	try {
		await fetch("/api/action", {
			method: "POST",
			headers: { "Content-Type": "application/json" },
			body: JSON.stringify({ id }),
		});
		setStatus("ok", true);
	} catch (e) {
		setStatus("action failed", false);
	}
	setTimeout(() => el.classList.remove("flash"), 150);
}

function render(cfg) {
	titleEl.textContent = cfg.title || "OBS Deck";
	grid.style.setProperty("--cols", cfg.columns || 3);
	grid.innerHTML = "";

	const buttons = cfg.buttons || [];
	if (buttons.length === 0) {
		grid.innerHTML =
			'<div class="empty">No buttons. Edit buttons.json and pull to refresh.</div>';
		return;
	}

	for (const b of buttons) {
		const el = document.createElement("button");
		el.className = "btn";
		el.textContent = b.label || b.id || "?";
		if (b.color) el.style.background = b.color;
		el.addEventListener("click", () => press(b.id, el));
		grid.appendChild(el);
	}
}

async function load() {
	try {
		const res = await fetch("/api/config");
		render(await res.json());
		setStatus("ready", true);
	} catch (e) {
		setStatus("can't reach OBS", false);
	}
}

load();
// Re-fetch layout when the phone wakes / tab refocuses, so edits show up.
document.addEventListener("visibilitychange", () => {
	if (!document.hidden) load();
});
