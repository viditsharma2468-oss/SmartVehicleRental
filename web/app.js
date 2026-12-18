const state = {
  vehicles: [],
  customers: [],
  rentals: [],
  summary: {},
  adminToken: localStorage.getItem("svr_admin_token") || "",
  historyFilter: "all",
  currentInvoiceId: null,
  currentInvoiceText: ""
};

const el = (id) => document.getElementById(id);

function showToast(message, type = "info") {
  const container = el("toastContainer");
  const node = document.createElement("div");
  node.className = `toast ${type}`;
  node.textContent = message;
  container.appendChild(node);
  setTimeout(() => node.remove(), 3800);
}

async function apiRequest(url, options = {}) {
  const headers = { "Content-Type": "application/json", ...(options.headers || {}) };
  if (state.adminToken) {
    headers["X-Admin-Token"] = state.adminToken;
  }
  const res = await fetch(url, { ...options, headers });
  const data = await res.json().catch(() => ({}));
  if (!res.ok) {
    throw new Error(data.error || `Request failed (${res.status})`);
  }
  return data;
}

function escapeHtml(value) {
  return String(value)
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function formatRs(value) {
  return `Rs. ${Number(value || 0).toFixed(2)}`;
}

function applyState(payload) {
  state.vehicles = payload.vehicles || [];
  state.customers = payload.customers || [];
  state.rentals = payload.rentals || [];
  state.summary = payload.summary || {};
  renderAll();
}

async function loadState() {
  try {
    const payload = await apiRequest("/api/state");
    applyState(payload);
  } catch (err) {
    showToast(err.message, "error");
  }
}

function switchTab(tabName) {
  document.querySelectorAll(".tab-btn").forEach((btn) => {
    btn.classList.toggle("active", btn.dataset.tab === tabName);
  });
  document.querySelectorAll(".panel").forEach((panel) => {
    panel.classList.toggle("active", panel.id === `tab-${tabName}`);
  });
}

function renderKPIs() {
  const s = state.summary;
  el("kpiTotalVehicles").textContent = s.totalVehicles ?? 0;
  el("kpiAvailableVehicles").textContent = s.availableVehicles ?? 0;
  el("kpiActiveRentals").textContent = s.activeRentals ?? 0;
  el("kpiRevenue").textContent = formatRs(s.totalRevenue);
  el("kpiLateFeesSub").textContent = `Includes ${formatRs(s.lateFeeRevenue)} late fees`;
}

function renderFleet() {
  const kw = el("searchModel").value.trim().toLowerCase();
  const typeFilter = el("filterType").value;
  const maxRentRaw = el("filterMaxRent").value.trim();
  const maxRent = maxRentRaw ? Number(maxRentRaw) : null;
  const onlyAvail = el("filterAvailable").checked;

  const filtered = state.vehicles.filter((v) => {
    if (onlyAvail && !v.available) return false;
    if (typeFilter !== "All" && v.type !== typeFilter) return false;
    if (kw && !v.model.toLowerCase().includes(kw)) return false;
    if (maxRent !== null && !Number.isNaN(maxRent) && v.rentPerDay > maxRent) return false;
    return true;
  });

  const grid = el("vehicleGrid");
  if (!filtered.length) {
    grid.innerHTML = `<div class="card empty-state">No vehicles match your filter criteria.</div>`;
    return;
  }

  grid.innerHTML = filtered
    .map(
      (v) => `
      <article class="vehicle-card">
        <div class="vehicle-card-top">
          <span class="badge ${v.type === "Car" ? "badge-car" : "badge-bike"}">${escapeHtml(v.type)} #${v.id}</span>
          <span class="badge ${v.available ? "badge-available" : "badge-rented"}">
            ${v.available ? "Available" : "Rented"}
          </span>
        </div>
        <div class="vehicle-title">${escapeHtml(v.model)}</div>
        <div class="vehicle-meta">
          <span>Spec: ${escapeHtml(v.details)}</span>
        </div>
        <div class="vehicle-price">${formatRs(v.rentPerDay)} <span>/ day</span></div>
        <button class="btn ${v.available ? "btn-primary" : "btn-secondary"}"
                type="button"
                ${v.available ? "" : "disabled"}
                onclick="quickBookVehicle(${v.id})">
          ${v.available ? "Rent This Vehicle" : "Currently Rented"}
        </button>
      </article>`
    )
    .join("");
}

window.quickBookVehicle = function quickBookVehicle(vehicleId) {
  switchTab("rentals");
  el("rentVehicle").value = String(vehicleId);
  updateRentEstimate();
};

function renderRentFormSelectors() {
  const custSelect = el("rentCustomer");
  const prevCust = custSelect.value;
  if (!state.customers.length) {
    custSelect.innerHTML = `<option value="">No customers yet (register in Customers tab)</option>`;
  } else {
    custSelect.innerHTML = state.customers
      .map((c) => `<option value="${c.id}">#${c.id} - ${escapeHtml(c.name)} (${escapeHtml(c.phone)})</option>`)
      .join("");
    if (prevCust && state.customers.some((c) => String(c.id) === prevCust)) {
      custSelect.value = prevCust;
    }
  }

  const vehSelect = el("rentVehicle");
  const prevVeh = vehSelect.value;
  const availVehicles = state.vehicles.filter((v) => v.available);
  if (!availVehicles.length) {
    vehSelect.innerHTML = `<option value="">All vehicles are currently rented</option>`;
  } else {
    vehSelect.innerHTML = availVehicles
      .map((v) => `<option value="${v.id}">#${v.id} [${escapeHtml(v.type)}] ${escapeHtml(v.model)} - ${formatRs(v.rentPerDay)}/day</option>`)
      .join("");
    if (prevVeh && availVehicles.some((v) => String(v.id) === prevVeh)) {
      vehSelect.value = prevVeh;
    }
  }
  updateRentEstimate();
}

function updateRentEstimate() {
  const vehId = Number(el("rentVehicle").value);
  const days = Math.max(0, Number(el("rentDays").value) || 0);
  const veh = state.vehicles.find((v) => v.id === vehId);
  const total = veh ? veh.rentPerDay * days : 0;
  el("rentEstimateAmount").textContent = formatRs(total);
}

function renderActiveRentals() {
  const container = el("activeRentalsList");
  const active = state.rentals.filter((r) => !r.returned);
  if (!active.length) {
    container.innerHTML = `<div class="empty-state">No active rentals right now.</div>`;
    return;
  }

  container.innerHTML = active
    .map(
      (r) => `
      <div class="active-item">
        <div>
          <strong>Rental #${r.rentalId}: ${escapeHtml(r.vehicleModel)}</strong>
          <div class="muted" style="margin:0;">
            ${escapeHtml(r.customerName)} &bull; Planned: ${r.plannedDays} day(s) &bull; Base: ${formatRs(r.baseTotal)}
          </div>
        </div>
        <button class="btn btn-primary" type="button" onclick="openReturnModal(${r.rentalId})">
          Return &amp; Invoice
        </button>
      </div>`
    )
    .join("");
}

function renderCustomers() {
  const kw = el("searchCustomer").value.trim().toLowerCase();
  const filtered = state.customers.filter((c) => {
    if (!kw) return true;
    return (
      String(c.id) === kw ||
      c.name.toLowerCase().includes(kw) ||
      c.phone.includes(kw)
    );
  });

  const tbody = el("customersTableBody");
  if (!filtered.length) {
    tbody.innerHTML = `<tr><td colspan="3" class="empty-state">No customers found.</td></tr>`;
    return;
  }
  tbody.innerHTML = filtered
    .map(
      (c) => `
      <tr>
        <td>#${c.id}</td>
        <td>${escapeHtml(c.name)}</td>
        <td>${escapeHtml(c.phone)}</td>
      </tr>`
    )
    .join("");
}

function renderHistory() {
  const filtered = state.rentals.filter((r) => {
    if (state.historyFilter === "active") return !r.returned;
    if (state.historyFilter === "returned") return r.returned;
    return true;
  });

  const tbody = el("historyTableBody");
  if (!filtered.length) {
    tbody.innerHTML = `<tr><td colspan="10" class="empty-state">No rental records found.</td></tr>`;
    return;
  }

  tbody.innerHTML = filtered
    .slice()
    .reverse()
    .map(
      (r) => `
      <tr>
        <td>#${r.rentalId}</td>
        <td>${escapeHtml(r.customerName)}</td>
        <td>[${escapeHtml(r.vehicleType)}] ${escapeHtml(r.vehicleModel)}</td>
        <td>${r.plannedDays}</td>
        <td>${r.returned ? r.actualDays : "-"}</td>
        <td>${formatRs(r.baseTotal)}</td>
        <td>${formatRs(r.lateFee)}</td>
        <td><strong>${formatRs(r.finalTotal)}</strong></td>
        <td>
          <span class="badge ${r.returned ? "badge-returned" : "badge-rented"}">
            ${r.returned ? "Returned" : "Active"}
          </span>
        </td>
        <td>
          <button class="btn btn-secondary" type="button" onclick="viewInvoice(${r.rentalId})">
            View Invoice
          </button>
        </td>
      </tr>`
    )
    .join("");
}

function renderAdmin() {
  const loggedIn = Boolean(state.adminToken);
  el("adminLoginCard").classList.toggle("hidden", loggedIn);
  el("adminWorkspace").classList.toggle("hidden", !loggedIn);
  if (!loggedIn) return;

  const s = state.summary;
  el("adminRevenueSummary").innerHTML = `
    <div class="summary-row"><span>Total Fleet Vehicles</span><strong>${s.totalVehicles ?? 0}</strong></div>
    <div class="summary-row"><span>Registered Customers</span><strong>${s.totalCustomers ?? 0}</strong></div>
    <div class="summary-row"><span>Active Rentals</span><strong>${s.activeRentals ?? 0}</strong></div>
    <div class="summary-row"><span>Completed Rentals</span><strong>${s.returnedRentals ?? 0}</strong></div>
    <div class="summary-row"><span>Completed Base Rent</span><strong>${formatRs(s.baseRevenue)}</strong></div>
    <div class="summary-row"><span>Collected Late Fees (1.5x)</span><strong>${formatRs(s.lateFeeRevenue)}</strong></div>
    <div class="summary-row"><span>Total Realized Revenue</span><strong>${formatRs(s.totalRevenue)}</strong></div>
  `;

  el("adminFleetBody").innerHTML = state.vehicles
    .map(
      (v) => `
      <tr>
        <td>#${v.id}</td>
        <td>${escapeHtml(v.type)}</td>
        <td>${escapeHtml(v.model)}</td>
        <td>${formatRs(v.rentPerDay)}</td>
        <td>${escapeHtml(v.details)}</td>
        <td>
          <span class="badge ${v.available ? "badge-available" : "badge-rented"}">
            ${v.available ? "Available" : "Rented"}
          </span>
        </td>
        <td>
          <button class="btn btn-danger" type="button"
                  ${v.available ? "" : "disabled title='Cannot remove rented vehicle'"}
                  onclick="deleteVehicle(${v.id})">
            Remove
          </button>
        </td>
      </tr>`
    )
    .join("");
}

function renderAll() {
  renderKPIs();
  renderFleet();
  renderRentFormSelectors();
  renderActiveRentals();
  renderCustomers();
  renderHistory();
  renderAdmin();
}

window.openReturnModal = function openReturnModal(rentalId) {
  const r = state.rentals.find((item) => item.rentalId === rentalId);
  if (!r) return;
  el("returnRentalId").value = String(r.rentalId);
  el("returnActualDays").value = String(r.plannedDays);
  el("returnModalInfo").textContent =
    `Rental #${r.rentalId} — ${r.vehicleModel} (${r.customerName}). Planned: ${r.plannedDays} day(s) at ${formatRs(r.rentPerDay)}/day.`;
  updateReturnPreview();
  el("returnModal").classList.remove("hidden");
};

function updateReturnPreview() {
  const rentalId = Number(el("returnRentalId").value);
  const actualDays = Math.max(1, Number(el("returnActualDays").value) || 1);
  const r = state.rentals.find((item) => item.rentalId === rentalId);
  if (!r) return;

  const extraDays = Math.max(0, actualDays - r.plannedDays);
  const lateFee = extraDays * r.rentPerDay * 1.5;
  const total = r.baseTotal + lateFee;
  el("returnPreviewBox").innerHTML = `
    <div>
      <div>Extra Days: <strong>${extraDays}</strong> &bull; Late Fee: <strong>${formatRs(lateFee)}</strong></div>
      <div style="margin-top:4px;">Final Invoice Total: <strong>${formatRs(total)}</strong></div>
    </div>
  `;
}

function showInvoiceModal(rentalId, invoiceText, title = "Printable Invoice") {
  state.currentInvoiceId = rentalId;
  state.currentInvoiceText = invoiceText;
  el("invoiceModalTitle").textContent = `${title} (#${rentalId})`;
  el("invoiceTextContent").textContent = invoiceText.trim();
  el("invoiceModal").classList.remove("hidden");
}

window.viewInvoice = async function viewInvoice(rentalId) {
  try {
    const data = await apiRequest(`/api/invoices/${rentalId}`);
    const title = data.rental.returned ? "Final Invoice" : "Booking Receipt";
    showInvoiceModal(rentalId, data.invoiceText, title);
  } catch (err) {
    showToast(err.message, "error");
  }
};

window.deleteVehicle = async function deleteVehicle(vehicleId) {
  try {
    const data = await apiRequest(`/api/vehicles/${vehicleId}`, { method: "DELETE" });
    applyState(data.state);
    showToast(`Vehicle #${vehicleId} removed.`, "success");
  } catch (err) {
    if (err.message.toLowerCase().includes("admin")) {
      state.adminToken = "";
      localStorage.removeItem("svr_admin_token");
      renderAdmin();
    }
    showToast(err.message, "error");
  }
};

function bindEvents() {
  document.querySelectorAll(".tab-btn").forEach((btn) => {
    btn.addEventListener("click", () => switchTab(btn.dataset.tab));
  });

  el("refreshBtn").addEventListener("click", () => {
    loadState();
    showToast("Data refreshed from Data/", "info");
  });

  ["searchModel", "filterType", "filterMaxRent", "filterAvailable"].forEach((id) => {
    el(id).addEventListener("input", renderFleet);
    el(id).addEventListener("change", renderFleet);
  });

  el("clearFiltersBtn").addEventListener("click", () => {
    el("searchModel").value = "";
    el("filterType").value = "All";
    el("filterMaxRent").value = "";
    el("filterAvailable").checked = false;
    renderFleet();
  });

  el("rentVehicle").addEventListener("change", updateRentEstimate);
  el("rentDays").addEventListener("input", updateRentEstimate);

  el("rentForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const customerId = Number(el("rentCustomer").value);
    const vehicleId = Number(el("rentVehicle").value);
    const plannedDays = Number(el("rentDays").value);
    if (!customerId || !vehicleId) {
      showToast("Please select both a customer and an available vehicle.", "error");
      return;
    }
    try {
      const data = await apiRequest("/api/rentals", {
        method: "POST",
        body: JSON.stringify({ customerId, vehicleId, plannedDays })
      });
      applyState(data.state);
      showToast(`Rental #${data.rental.rentalId} booked!`, "success");
      showInvoiceModal(data.rental.rentalId, data.receiptText, "Booking Receipt");
    } catch (err) {
      showToast(err.message, "error");
    }
  });

  el("returnActualDays").addEventListener("input", updateReturnPreview);
  el("closeReturnModal").addEventListener("click", () => el("returnModal").classList.add("hidden"));

  el("returnForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const rentalId = Number(el("returnRentalId").value);
    const actualDays = Number(el("returnActualDays").value);
    try {
      const data = await apiRequest(`/api/rentals/${rentalId}/return`, {
        method: "POST",
        body: JSON.stringify({ actualDays })
      });
      el("returnModal").classList.add("hidden");
      applyState(data.state);
      showToast(`Rental #${rentalId} returned. Invoice saved to Data/Invoices/.`, "success");
      showInvoiceModal(rentalId, data.invoiceText, "Final Invoice");
    } catch (err) {
      showToast(err.message, "error");
    }
  });

  el("customerForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    try {
      const data = await apiRequest("/api/customers", {
        method: "POST",
        body: JSON.stringify({
          name: el("custName").value,
          phone: el("custPhone").value
        })
      });
      el("customerForm").reset();
      applyState(data.state);
      showToast(`Registered ${data.customer.name} (ID #${data.customer.id})`, "success");
    } catch (err) {
      showToast(err.message, "error");
    }
  });

  el("searchCustomer").addEventListener("input", renderCustomers);

  document.querySelectorAll("#historyFilterGroup .pill").forEach((pill) => {
    pill.addEventListener("click", () => {
      document.querySelectorAll("#historyFilterGroup .pill").forEach((p) => p.classList.remove("active"));
      pill.classList.add("active");
      state.historyFilter = pill.dataset.status;
      renderHistory();
    });
  });

  el("fillDemoAdminBtn").addEventListener("click", () => {
    el("adminUser").value = "admin";
    el("adminPass").value = "admin123";
  });

  el("adminLoginForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    try {
      const data = await apiRequest("/api/admin/login", {
        method: "POST",
        body: JSON.stringify({
          username: el("adminUser").value,
          password: el("adminPass").value
        })
      });
      state.adminToken = data.token;
      localStorage.setItem("svr_admin_token", data.token);
      el("adminLoginForm").reset();
      renderAdmin();
      showToast("Admin signed in.", "success");
    } catch (err) {
      showToast(err.message, "error");
    }
  });

  el("adminLogoutBtn").addEventListener("click", () => {
    state.adminToken = "";
    localStorage.removeItem("svr_admin_token");
    renderAdmin();
    showToast("Signed out of Admin Panel.", "info");
  });

  el("vehType").addEventListener("change", () => {
    const isCar = el("vehType").value === "Car";
    el("vehExtraLabel").textContent = isCar ? "Number of Seats (1 - 60)" : "Engine Capacity in CC (50 - 2500)";
    el("vehExtra").placeholder = isCar ? "5" : "150";
  });

  el("addVehicleForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    try {
      const data = await apiRequest("/api/vehicles", {
        method: "POST",
        body: JSON.stringify({
          type: el("vehType").value,
          model: el("vehModel").value,
          rentPerDay: Number(el("vehRent").value),
          extra: Number(el("vehExtra").value)
        })
      });
      el("addVehicleForm").reset();
      el("vehType").dispatchEvent(new Event("change"));
      applyState(data.state);
      showToast(`Added ${data.vehicle.model} (#${data.vehicle.id})`, "success");
    } catch (err) {
      if (err.message.toLowerCase().includes("admin")) {
        state.adminToken = "";
        localStorage.removeItem("svr_admin_token");
        renderAdmin();
      }
      showToast(err.message, "error");
    }
  });

  el("closeInvoiceModal").addEventListener("click", () => el("invoiceModal").classList.add("hidden"));
  el("printInvoiceBtn").addEventListener("click", () => window.print());
  el("downloadInvoiceBtn").addEventListener("click", () => {
    if (!state.currentInvoiceText) return;
    const blob = new Blob([state.currentInvoiceText], { type: "text/plain;charset=utf-8" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = `invoice_${state.currentInvoiceId || "rental"}.txt`;
    a.click();
    URL.revokeObjectURL(a.href);
  });
}

bindEvents();
loadState();
