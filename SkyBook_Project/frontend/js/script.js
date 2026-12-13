const $ = (id) => document.getElementById(id);
let allFlights = [];
let toastTimer;

function showToast(message) {
  const el = $("toast");
  el.textContent = message;
  el.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove("show"), 3200);
}
async function api(path, options = {}) {
  const res = await fetch(path, {
    headers: { "Content-Type": "application/json" },
    ...options
  });
  const data = await res.json();
  if (!res.ok) throw new Error(data.message || "Something went wrong.");
  return data;
}
function money(amount) {
  return "₹" + Number(amount).toLocaleString("en-IN");
}
function durationMinutes(f) {
  const [h1,m1] = f.depart.split(":").map(Number);
  const [h2,m2] = f.arrive.split(":").map(Number);
  let n = h2*60+m2-(h1*60+m1);
  return n < 0 ? n+1440 : n;
}
function durationLabel(f) {
  const n = durationMinutes(f);
  return `${Math.floor(n/60)}h ${n%60}m`;
}
function populateCities() {
  const cities = [...new Set(allFlights.flatMap(f => [f.from, f.to]))].sort();
  for (const id of ["fromCity", "toCity"]) {
    const select = $(id);
    const old = select.value;
    select.innerHTML = `<option value="">${id === "fromCity" ? "Any departure" : "Any destination"}</option>`;
    cities.forEach(city => select.add(new Option(city, city)));
    select.value = old;
  }
}
function renderFlights(list = allFlights) {
  $("resultCount").textContent = `${list.length} flight${list.length===1?"":"s"} available`;
  const root = $("flightList");
  if (!list.length) {
    root.innerHTML = `<div class="empty-state">No flights match those filters. Try a different route or date.</div>`;
    return;
  }
  root.innerHTML = list.map(f => `
    <article class="flight-card">
      <div><span class="flight-id">${f.id} · SKYBOOK AIR</span><div class="muted">${f.date}</div></div>
      <div class="route">
        <div class="route-city"><strong>${f.depart}</strong><small>${f.from}</small></div>
        <div class="route-line"><span>✈ ${durationLabel(f)}</span></div>
        <div class="route-city"><strong>${f.arrive}</strong><small>${f.to}</small></div>
      </div>
      <div class="flight-price"><strong>${money(f.price)}</strong><small>per passenger</small><span class="seats">${f.seats > 0 ? `${f.seats} seats left` : "Waitlist available"}</span></div>
      <button class="button button-primary book-flight" data-flight="${f.id}">${f.seats > 0 ? "Book flight" : "Join waitlist"} →</button>
    </article>`).join("");
  root.querySelectorAll(".book-flight").forEach(btn => btn.addEventListener("click", () => openBooking(btn.dataset.flight)));
}
function applyFilters() {
  const from = $("fromCity").value, to = $("toCity").value, date = $("travelDate").value;
  let list = allFlights.filter(f => (!from || f.from===from) && (!to || f.to===to) && (!date || f.date===date));
  const sort = $("sortBy").value;
  if (sort==="price") list.sort((a,b)=>a.price-b.price);
  if (sort==="duration") list.sort((a,b)=>durationMinutes(a)-durationMinutes(b));
  renderFlights(list);
}
function openBooking(id) {
  const f = allFlights.find(x=>x.id===id);
  if (!f) return;
  $("selectedFlightId").value=id;
  $("selectedFlightSummary").textContent=`${f.from} → ${f.to} · ${f.date} · ${money(f.price)} · ${f.id}`;
  $("bookingDate").value=f.date;
  $("bookingMessage").textContent="";
  $("bookingMessage").className="inline-result";
  $("bookingDialog").showModal();
}
async function refresh() {
  try {
    allFlights = await api("/api/flights");
    populateCities();
    applyFilters();
    await renderBookings();
  } catch (err) {
    $("flightList").innerHTML=`<div class="empty-state">Could not connect to SkyBook. Please close and restart run.bat.</div>`;
    showToast(err.message);
  }
}
async function renderBookings() {
  const bookings = await api("/api/bookings");
  const root=$("recentBookings");
  if (!bookings.length) {
    root.innerHTML=`<span class="muted">No active bookings yet. Your confirmed trips will appear here.</span>`;
    return;
  }
  root.innerHTML=bookings.slice(-6).reverse().map(b=>`
    <div class="recent-item">
      <div><strong>${b.name} · ${b.flightId}</strong><small>${b.pnr} · Seat ${b.seat} · ${b.date}${b.waitlisted?" · Waiting list":""}</small></div>
      <button class="cancel-button" data-cancel="${b.pnr}">Cancel</button>
    </div>`).join("");
  root.querySelectorAll("[data-cancel]").forEach(btn=>btn.addEventListener("click",()=>cancelBooking(btn.dataset.cancel)));
}
$("searchForm").addEventListener("submit", e=>{e.preventDefault();applyFilters();$("flightList").scrollIntoView({behavior:"smooth",block:"start"});});
$("sortBy").addEventListener("change",applyFilters);
$("closeDialog").addEventListener("click",()=>$("bookingDialog").close());
$("bookingForm").addEventListener("submit",async e=>{
  e.preventDefault();
  const payload={flightId:$("selectedFlightId").value,name:$("passengerName").value.trim(),email:$("passengerEmail").value.trim(),seat:$("seatNumber").value,date:$("bookingDate").value};
  try {
    const data=await api("/api/book",{method:"POST",body:JSON.stringify(payload)});
    $("bookingMessage").className="inline-result result-success";
    $("bookingMessage").innerHTML=`${data.message}<div class="booking-result">Your PNR: <strong>${data.booking.pnr}</strong><br>Keep this number to look up or cancel your booking.</div>`;
    $("bookingMessage").insertAdjacentHTML("beforeend",`<button type="button" id="bookingDone" class="button button-primary" style="margin-top:12px">Done</button>`);
    $("bookingDone").addEventListener("click",()=>{$("bookingDialog").close();refresh();});
    showToast(data.message);
    allFlights=data.flights; populateCities(); applyFilters(); await renderBookings();
  } catch(err) {
    $("bookingMessage").className="inline-result result-error";
    $("bookingMessage").textContent=err.message;
  }
});
async function cancelBooking(pnr) {
  if (!confirm(`Cancel booking ${pnr}?`)) return;
  try {
    const data=await api("/api/cancel",{method:"POST",body:JSON.stringify({pnr})});
    allFlights=data.flights; applyFilters(); await renderBookings(); showToast(data.message);
  } catch(err) { showToast(err.message); }
}
$("lookupForm").addEventListener("submit",async e=>{
  e.preventDefault();
  const pnr=$("lookupPnr").value.trim().toUpperCase();
  const root=$("lookupResult"); root.textContent="Looking up…"; root.className="inline-result";
  try {
    const data=await api(`/api/lookup?pnr=${encodeURIComponent(pnr)}`);
    const b=data.booking;
    root.className="inline-result result-success";
    root.innerHTML=`<div class="booking-result"><strong>Booking found · ${b.pnr}</strong><br>${b.name}<br>${b.flightId} · Seat ${b.seat} · ${b.date}<br>${b.waitlisted?"Status: Waiting list":"Status: Confirmed"}<br><button type="button" class="cancel-button" id="lookupCancel" style="margin-top:9px">Cancel this booking</button></div>`;
    $("lookupCancel").addEventListener("click",()=>cancelBooking(b.pnr));
  } catch(err) {root.className="inline-result result-error";root.textContent=err.message;}
});
refresh();
