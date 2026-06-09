const wsUrl = `ws${location.protocol === "https:" ? "s" : ""}://${location.host}`;
let ws;
let reconnectTimer;

function connect() {
  ws = new WebSocket(wsUrl);

  ws.onopen = () => {
    document.getElementById("connDot").classList.add("online");
    document.getElementById("connText").textContent = "متصل";
  };

  ws.onclose = () => {
    document.getElementById("connDot").classList.remove("online");
    document.getElementById("connText").textContent = "غير متصل";
    reconnectTimer = setTimeout(connect, 3000);
  };

  ws.onerror = () => ws.close();

  ws.onmessage = (e) => {
    const data = JSON.parse(e.data);
    if (data.type === "init" || data.type !== "command") {
      updateDashboard(data);
    }
  };
}

function updateDashboard(d) {
  const statusEl = document.getElementById("bridgeStatus");
  const bridgeIcon = document.getElementById("bridgeIcon");

  if (d.bridgeStatus === "open") {
    statusEl.innerHTML = '<span class="status-dot"></span>مفتوح';
    statusEl.className = "status-pill open";
    bridgeIcon.classList.remove("closed");
  } else {
    statusEl.innerHTML = '<span class="status-dot"></span>مغلق';
    statusEl.className = "status-pill closed";
    bridgeIcon.classList.add("closed");
  }

  document.getElementById("lightValue").textContent = d.light;
  document.getElementById("lightBar").style.width = Math.min((d.light / 4095) * 100, 100) + "%";

  const vibCircle = document.getElementById("vibIcon");
  const vibBox = document.getElementById("vibBox");
  const vibText = document.getElementById("vibText");
  const vibSub = document.getElementById("vibSub");
  const vibSvg = document.getElementById("vibSvg");

  if (d.vibration) {
    vibCircle.classList.add("alert");
    vibBox.classList.add("alert");
    vibSvg.innerHTML = '<path d="M1 21h22L12 2 1 21zm12-3h-2v-2h2v2zm0-4h-2v-4h2v4z"/>';
    vibText.textContent = "تنبيه اهتزاز!";
    vibText.style.color = "var(--danger)";
    vibSub.textContent = "تم اكتشاف اهتزاز غير طبيعي";
    addAlert("تنبيه: اهتزاز مكتشف!");
  } else {
    vibCircle.classList.remove("alert");
    vibBox.classList.remove("alert");
    vibSvg.innerHTML = '<path d="M12 2C6.48 2 2 6.48 2 12s4.48 10 10 10 10-4.48 10-10S17.52 2 12 2zm-2 15l-5-5 1.41-1.41L10 14.17l7.59-7.59L19 8l-9 9z"/>';
    vibText.textContent = "طبيعي";
    vibText.style.color = "var(--text)";
    vibSub.textContent = "لا يوجد اهتزاز مكتشف";
  }

  document.getElementById("irEntryDot").classList.toggle("active", !!d.irEntry);
  document.getElementById("irExitDot").classList.toggle("active", !!d.irExit);

  const crowdedBadge = document.getElementById("crowdedBadge");
  crowdedBadge.classList.toggle("show", !!d.crowded);
}

function setMode(mode) {
  document.querySelectorAll(".pill-btn").forEach((b) => b.classList.remove("active"));

  let body;
  if (mode === "auto") {
    document.getElementById("btnAuto").classList.add("active");
    body = { override: false, angle: 90 };
  } else if (mode === "open") {
    document.getElementById("btnOpen").classList.add("active");
    body = { override: true, angle: 90 };
  } else {
    document.getElementById("btnClose").classList.add("active");
    body = { override: true, angle: 0 };
  }

  fetch("/api/override", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(body),
  });

  addAlert(mode === "auto" ? "تم التحويل للوضع التلقائي" : mode === "open" ? "تم فتح الجسر يدوياً" : "تم إغلاق الجسر يدوياً");
}

function addAlert(msg) {
  const list = document.getElementById("alertsList");
  const empty = document.getElementById("emptyAlerts");
  if (empty) empty.remove();

  const now = new Date().toLocaleTimeString("ar-EG");
  const item = document.createElement("div");
  item.className = "alert-item";
  item.innerHTML = `<span class="alert-msg">${msg}</span><span class="alert-time">${now}</span>`;
  list.prepend(item);
  if (list.children.length > 50) list.removeChild(list.lastChild);
}

connect();
