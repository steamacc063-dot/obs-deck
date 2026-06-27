"use strict";

// Action types shown in the dropdown, with the fields each one needs.
const ACTIONS = {
	scene:         { label: "Switch scene",        fields: ["scene"] },
	toggle_source: { label: "Show / hide source",  fields: ["source"] },
	mute:          { label: "Mute / unmute audio", fields: ["source"] },
	stream:        { label: "Start / stop stream", fields: ["value"] },
	record:        { label: "Start / stop record", fields: ["value"] },
	shell:         { label: "Run a command",       fields: ["command"] },
	http:          { label: "Send a webhook",      fields: ["method", "url", "body"] },
};

const statusEl = document.getElementById("status");
const buttonsEl = document.getElementById("buttons");
const titleEl = document.getElementById("title");
const columnsEl = document.getElementById("columns");

let state = { title: "OBS Deck", columns: 3, buttons: [] };
let obs = { scenes: [], sources: [] };

function setStatus(text, ok) {
	statusEl.textContent = text;
	statusEl.style.color = ok === false ? "#d1675a" : ok ? "#5ad17a" : "var(--muted)";
}

// --- small DOM helpers -----------------------------------------------------
function el(tag, props = {}, children = []) {
	const node = Object.assign(document.createElement(tag), props);
	for (const c of [].concat(children)) if (c) node.append(c);
	return node;
}

function select(value, options, onChange) {
	const s = el("select");
	const opts = options.includes(value) || !value ? options : [value, ...options];
	for (const o of opts) {
		s.append(el("option", { value: o, textContent: o, selected: o === value }));
	}
	s.addEventListener("change", () => onChange(s.value));
	return s;
}

function labeled(text, control) {
	return el("label", { className: "field" }, [el("span", { textContent: text }), control]);
}

// --- per-button card -------------------------------------------------------
function renderField(btn, name) {
	const a = btn.action;
	if (name === "scene")
		return labeled("Scene", select(a.name || "", obs.scenes, (v) => (a.name = v)));
	if (name === "source")
		return labeled("Source", select(a.name || "", obs.sources, (v) => (a.name = v)));
	if (name === "value")
		return labeled("When pressed", select(a.value || "toggle", ["toggle", "start", "stop"], (v) => (a.value = v)));
	if (name === "command") {
		const i = el("input", { type: "text", value: a.command || "", placeholder: "open -a Notes" });
		i.addEventListener("input", () => (a.command = i.value));
		return labeled("Command", i);
	}
	if (name === "method")
		return labeled("Method", select(a.method || "POST", ["POST", "GET"], (v) => (a.method = v)));
	if (name === "url") {
		const i = el("input", { type: "text", value: a.url || "", placeholder: "https://…" });
		i.addEventListener("input", () => (a.url = i.value));
		return labeled("URL", i);
	}
	if (name === "body") {
		const t = el("textarea", { value: a.body || "", placeholder: '{"hello":"world"}', rows: 2 });
		t.addEventListener("input", () => (a.body = t.value));
		return labeled("Body (optional)", t);
	}
	return null;
}

function renderCard(btn, index) {
	const card = el("div", { className: "card" });

	// label + color row
	const labelInput = el("input", { type: "text", value: btn.label || "", placeholder: "Button label" });
	labelInput.addEventListener("input", () => (btn.label = labelInput.value));

	const colorInput = el("input", { type: "color", value: btn.color || "#3a4250" });
	colorInput.addEventListener("input", () => (btn.color = colorInput.value));

	card.append(el("div", { className: "card-top" }, [
		labeled("Label", labelInput),
		labeled("Color", colorInput),
	]));

	// action type
	const typeSel = select(
		ACTIONS[btn.action.type] ? btn.action.type : "scene",
		Object.keys(ACTIONS),
		(v) => { btn.action = { type: v }; renderAll(); }
	);
	// show friendly labels in the type dropdown
	[...typeSel.options].forEach((o) => (o.textContent = ACTIONS[o.value]?.label || o.value));
	card.append(labeled("Action", typeSel));

	// dynamic fields for this action type
	const fieldsWrap = el("div", { className: "fields" });
	for (const f of ACTIONS[btn.action.type]?.fields || []) fieldsWrap.append(renderField(btn, f));
	card.append(fieldsWrap);

	// row controls
	card.append(el("div", { className: "card-controls" }, [
		el("button", { className: "ghost", textContent: "↑", onclick: () => move(index, -1) }),
		el("button", { className: "ghost", textContent: "↓", onclick: () => move(index, 1) }),
		el("button", { className: "danger", textContent: "Delete", onclick: () => { state.buttons.splice(index, 1); renderAll(); } }),
	]));

	return card;
}

function move(index, dir) {
	const j = index + dir;
	if (j < 0 || j >= state.buttons.length) return;
	const b = state.buttons;
	[b[index], b[j]] = [b[j], b[index]];
	renderAll();
}

function renderAll() {
	buttonsEl.innerHTML = "";
	state.buttons.forEach((btn, i) => {
		if (!btn.action) btn.action = { type: "scene" };
		buttonsEl.append(renderCard(btn, i));
	});
}

// --- save ------------------------------------------------------------------
function slug(s) {
	return (s || "btn").toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "") || "btn";
}

function withIds(buttons) {
	const seen = new Set();
	return buttons.map((b, i) => {
		let id = b.id || slug(b.label);
		while (seen.has(id)) id = `${id}-${i}`;
		seen.add(id);
		return { id, label: b.label || "", color: b.color || "#3a4250", action: b.action };
	});
}

async function save() {
	const payload = {
		title: titleEl.value || "OBS Deck",
		columns: Number(columnsEl.value) || 3,
		buttons: withIds(state.buttons),
	};
	setStatus("saving…");
	try {
		const res = await fetch("/api/config", {
			method: "POST",
			headers: { "Content-Type": "application/json" },
			body: JSON.stringify(payload),
		});
		const out = await res.json();
		if (out.ok) { state.buttons = payload.buttons; setStatus("saved ✓ — refresh the deck", true); }
		else setStatus("save failed: " + (out.error || "?"), false);
	} catch (e) {
		setStatus("save failed", false);
	}
}

// --- boot ------------------------------------------------------------------
async function boot() {
	try {
		[state, obs] = await Promise.all([
			fetch("/api/config").then((r) => r.json()),
			fetch("/api/obs/lists").then((r) => r.json()).catch(() => ({ scenes: [], sources: [] })),
		]);
	} catch (e) {
		setStatus("can't reach OBS", false);
		state = { title: "OBS Deck", columns: 3, buttons: [] };
	}
	if (!Array.isArray(state.buttons)) state.buttons = [];
	titleEl.value = state.title || "OBS Deck";
	columnsEl.value = String(state.columns || 3);
	renderAll();
}

document.getElementById("add").addEventListener("click", () => {
	state.buttons.push({ label: "New button", color: "#3a4250", action: { type: "scene" } });
	renderAll();
});
document.getElementById("save").addEventListener("click", save);
boot();
