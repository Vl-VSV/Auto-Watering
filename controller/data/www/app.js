"use strict";

const state = {
  nodes: { nodes: [], nodeCount: 0 },
  calibration: { secondsPer100ml: 0, profiles: [], profileCount: 0 },
};

// --- tabs ---------------------------------------------------------------

document.querySelectorAll(".tabs__btn").forEach((btn) => {
  btn.addEventListener("click", () => {
    document
      .querySelectorAll(".tabs__btn")
      .forEach((b) => (b.classList.toggle("is-active", b === btn), b.setAttribute("aria-selected", b === btn)));
    const target = btn.dataset.tab;
    document
      .querySelectorAll(".tab-panel")
      .forEach((p) => p.classList.toggle("is-active", p.id === `tab-${target}`));
  });
});

// --- toast ----------------------------------------------------------------

let toastTimer = null;
function toast(message, isError = false) {
  const el = document.getElementById("toast");
  el.textContent = message;
  el.classList.toggle("is-error", isError);
  el.classList.add("is-visible");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove("is-visible"), 2500);
}

// --- api ------------------------------------------------------------------

async function apiGet(path) {
  const res = await fetch(path);
  if (!res.ok) throw new Error(`${path}: ${res.status}`);
  return res.json();
}

async function apiPost(path, body) {
  const res = await fetch(path, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(body),
  });
  if (!res.ok) throw new Error(`${path}: ${res.status}`);
}

// --- nodes tab --------------------------------------------------------------

function profileOptionsHtml(selectedIndex) {
  if (state.calibration.profiles.length === 0) {
    return '<option value="0">Нет растений — добавьте в Калибровке</option>';
  }
  return state.calibration.profiles
    .map((p, i) => `<option value="${i}" ${i === selectedIndex ? "selected" : ""}>${escapeHtml(p.name || `Растение ${i + 1}`)}</option>`)
    .join("");
}

function renderNodes() {
  const list = document.getElementById("nodes-list");
  list.innerHTML = "";

  state.nodes.nodes.forEach((node, index) => {
    const isController = index === 0;
    const card = document.createElement("div");
    card.className = "card";
    card.innerHTML = `
      <div class="card__header">
        <span class="card__title">${isController ? "Насос контроллера" : `Узел ${index}`}</span>
        <span class="badge">${isController ? "встроенный" : "цепочка"}</span>
        ${isController ? "" : '<button class="card__remove" title="Удалить узел">✕</button>'}
      </div>
      <label class="field">
        <span>Растение</span>
        <select data-field="plantProfileIndex">${profileOptionsHtml(node.plantProfileIndex)}</select>
      </label>
      <label class="field">
        <span>Количество цветов на узле</span>
        <input data-field="plantCount" type="number" min="1" step="1" value="${node.plantCount}" />
      </label>
    `;

    card.querySelector('[data-field="plantProfileIndex"]').addEventListener("change", (e) => {
      node.plantProfileIndex = Number(e.target.value);
    });
    card.querySelector('[data-field="plantCount"]').addEventListener("input", (e) => {
      node.plantCount = Math.max(1, Number(e.target.value) || 1);
    });
    const removeBtn = card.querySelector(".card__remove");
    if (removeBtn) {
      removeBtn.addEventListener("click", () => {
        state.nodes.nodes.splice(index, 1);
        state.nodes.nodeCount = state.nodes.nodes.length;
        renderNodes();
      });
    }

    list.appendChild(card);
  });
}

document.getElementById("add-node").addEventListener("click", () => {
  state.nodes.nodes.push({ plantCount: 1, plantProfileIndex: 0, secondsUntilNextWatering: 0 });
  state.nodes.nodeCount = state.nodes.nodes.length;
  renderNodes();
});

document.getElementById("save-nodes").addEventListener("click", async () => {
  try {
    await apiPost("/api/nodes", state.nodes);
    toast("Узлы сохранены");
  } catch (err) {
    toast("Не удалось сохранить узлы", true);
  }
});

document.getElementById("test-watering").addEventListener("click", async (e) => {
  const btn = e.currentTarget;
  btn.disabled = true;
  try {
    const res = await fetch("/api/test-watering", { method: "POST" });
    if (res.status === 409) {
      toast("Тестовый полив уже идёт", true);
    } else if (!res.ok) {
      throw new Error(`test-watering: ${res.status}`);
    } else {
      toast("Полив запущен — проверьте узлы");
    }
  } catch (err) {
    toast("Не удалось запустить тестовый полив", true);
  } finally {
    setTimeout(() => (btn.disabled = false), 2000);
  }
});

// --- calibration tab --------------------------------------------------------

// waterEveryHours is the only value on the wire/in C++ — hours vs. days is
// purely a display choice, picked automatically from the stored value so a
// profile watered every 72h still reads as "3 days", not "72 hours".
function intervalToDisplay(hours) {
  if (hours > 0 && hours % 24 === 0) {
    return { amount: hours / 24, unit: "days" };
  }
  return { amount: hours, unit: "hours" };
}

function intervalToHours(amount, unit) {
  const n = Math.max(1, Number(amount) || 1);
  return unit === "days" ? n * 24 : n;
}

function renderCalibration() {
  document.getElementById("seconds-per-100ml").value = state.calibration.secondsPer100ml;

  const list = document.getElementById("profiles-list");
  list.innerHTML = "";

  state.calibration.profiles.forEach((profile, index) => {
    const card = document.createElement("div");
    card.className = "card";
    const interval = intervalToDisplay(profile.waterEveryHours);
    card.innerHTML = `
      <div class="card__header">
        <span class="card__title">${escapeHtml(profile.name || `Растение ${index + 1}`)}</span>
        <button class="card__remove" title="Удалить растение">✕</button>
      </div>
      <label class="field">
        <span>Название</span>
        <input data-field="name" type="text" maxlength="23" value="${escapeHtml(profile.name)}" />
      </label>
      <label class="field">
        <span>Мл за полив</span>
        <input data-field="mlPerWatering" type="number" min="0" step="1" value="${profile.mlPerWatering}" />
      </label>
      <div class="field-row">
        <label class="field">
          <span>Поливать раз в</span>
          <input data-field="intervalAmount" type="number" min="1" step="1" value="${interval.amount}" />
        </label>
        <label class="field">
          <span>&nbsp;</span>
          <select data-field="intervalUnit">
            <option value="hours" ${interval.unit === "hours" ? "selected" : ""}>часов</option>
            <option value="days" ${interval.unit === "days" ? "selected" : ""}>дней</option>
          </select>
        </label>
      </div>
    `;

    card.querySelector('[data-field="name"]').addEventListener("input", (e) => {
      profile.name = e.target.value;
      renderNodes(); // keep the node-tab dropdown labels in sync live
    });
    card.querySelector('[data-field="mlPerWatering"]').addEventListener("input", (e) => {
      profile.mlPerWatering = Math.max(0, Number(e.target.value) || 0);
    });
    const amountInput = card.querySelector('[data-field="intervalAmount"]');
    const unitSelect = card.querySelector('[data-field="intervalUnit"]');
    const updateInterval = () => {
      profile.waterEveryHours = intervalToHours(amountInput.value, unitSelect.value);
    };
    amountInput.addEventListener("input", updateInterval);
    unitSelect.addEventListener("change", updateInterval);
    card.querySelector(".card__remove").addEventListener("click", () => {
      state.calibration.profiles.splice(index, 1);
      state.calibration.profileCount = state.calibration.profiles.length;
      renderCalibration();
      renderNodes(); // profile indices shifted — re-render node dropdowns too
    });

    list.appendChild(card);
  });
}

document.getElementById("seconds-per-100ml").addEventListener("input", (e) => {
  state.calibration.secondsPer100ml = Math.max(0, Number(e.target.value) || 0);
});

document.getElementById("add-profile").addEventListener("click", () => {
  state.calibration.profiles.push({ name: "", mlPerWatering: 100, waterEveryHours: 72 });
  state.calibration.profileCount = state.calibration.profiles.length;
  renderCalibration();
  renderNodes(); // new profile should show up in node dropdowns immediately
});

document.getElementById("save-calibration").addEventListener("click", async () => {
  try {
    await apiPost("/api/calibration", state.calibration);
    toast("Калибровка сохранена");
  } catch (err) {
    toast("Не удалось сохранить калибровку", true);
  }
});

// --- helpers ----------------------------------------------------------------

function escapeHtml(str) {
  const div = document.createElement("div");
  div.textContent = str ?? "";
  return div.innerHTML;
}

// --- init ---------------------------------------------------------------

async function init() {
  try {
    const [nodes, calibration] = await Promise.all([
      apiGet("/api/nodes"),
      apiGet("/api/calibration"),
    ]);
    state.nodes = { nodes: nodes.nodes ?? [], nodeCount: (nodes.nodes ?? []).length };
    state.calibration = {
      secondsPer100ml: calibration.secondsPer100ml ?? 0,
      profiles: calibration.profiles ?? [],
      profileCount: (calibration.profiles ?? []).length,
    };
    renderNodes();
    renderCalibration();
  } catch (err) {
    toast("Не удалось загрузить настройки", true);
  }
}

init();
