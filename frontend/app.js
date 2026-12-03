/* UPI ID Directory - visual demo.
   Hash table with separate chaining, written by hand (no Map / Object / Set). */
const INIT_CAP = 8, MAX_LOAD = 0.75;

class Node {
  constructor(upi, name, phone, balance) {
    this.upi = upi; this.name = name; this.phone = phone;
    this.balance = balance; this.next = null;
  }
}

class HashTable {
  constructor(cap) {
    this.cap = cap; this.size = 0;
    this.buckets = new Array(cap).fill(null);   // chain heads
  }
  // djb2 with 32-bit wraparound, same idea as the C version
  hash(key, cap) {
    let h = 5381;
    for (let i = 0; i < key.length; i++) h = ((h << 5) + h + key.charCodeAt(i)) >>> 0;
    return h % cap;
  }
  search(key) {
    const idx = this.hash(key, this.cap);
    let cur = this.buckets[idx], steps = 0;
    while (cur) { steps++; if (cur.upi === key) return { node: cur, idx, steps }; cur = cur.next; }
    return { node: null, idx, steps };
  }
  rehash() {
    const newCap = this.cap * 2, nb = new Array(newCap).fill(null);
    for (let i = 0; i < this.cap; i++) {
      let cur = this.buckets[i];
      while (cur) {
        const next = cur.next, idx = this.hash(cur.upi, newCap);
        cur.next = nb[idx]; nb[idx] = cur; cur = next;
      }
    }
    const old = this.cap; this.buckets = nb; this.cap = newCap;
    return old;
  }
  insert(upi, name, phone, balance) {           // returns {ok, rehashedFrom}
    if (this.search(upi).node) return { ok: false };
    let rehashedFrom = null;
    if ((this.size + 1) / this.cap > MAX_LOAD) rehashedFrom = this.rehash();
    const n = new Node(upi, name, phone, balance), idx = this.hash(upi, this.cap);
    n.next = this.buckets[idx]; this.buckets[idx] = n; this.size++;
    return { ok: true, idx, rehashedFrom };
  }
  remove(key) {
    const idx = this.hash(key, this.cap);
    let cur = this.buckets[idx], prev = null;
    while (cur) {
      if (cur.upi === key) {
        if (prev) prev.next = cur.next; else this.buckets[idx] = cur.next;
        this.size--; return true;
      }
      prev = cur; cur = cur.next;
    }
    return false;
  }
}

let table = new HashTable(INIT_CAP);
let highlight = null;
const $ = id => document.getElementById(id);

/* ---------- validation ---------- */
function validUpi(s) {
  if (s.length < 6 || s.length > 49) return "UPI ID must be 6-49 characters.";
  const parts = s.split("@");
  if (parts.length !== 2) return "UPI ID needs exactly one '@' (e.g. name@okaxis).";
  if (!/^[a-z0-9._-]{3,}$/.test(parts[0])) return "Before '@': 3+ letters, digits, '.', '_' or '-'.";
  if (!/^[a-z]{2,}$/.test(parts[1])) return "Bank handle after '@' must be 2+ letters.";
  return "";
}
const validPhone = s => /^[6-9][0-9]{9}$/.test(s);
const validName = s => /^[A-Za-z. ]+$/.test(s);
const key = id => $(id).value.trim().toLowerCase();

/* ---------- UI helpers ---------- */
function log(msg, err) {
  const li = document.createElement("li");
  li.textContent = msg; if (err) li.className = "err";
  $("log").prepend(li);
}
function render() {
  const wrap = $("table"); wrap.textContent = "";
  for (let i = 0; i < table.cap; i++) {
    const row = document.createElement("div"); row.className = "bucket";
    const idx = document.createElement("div"); idx.className = "idx"; idx.textContent = i;
    row.appendChild(idx);
    let cur = table.buckets[i];
    if (!cur) { const e = document.createElement("span"); e.className = "empty"; e.textContent = "empty"; row.appendChild(e); }
    while (cur) {
      const n = document.createElement("div");
      n.className = "node" + (cur.upi === highlight ? " hit" : "");
      n.textContent = cur.upi;
      row.appendChild(n);
      if (cur.next) { const a = document.createElement("span"); a.className = "arrow"; a.textContent = "\u2192"; row.appendChild(a); }
      cur = cur.next;
    }
    wrap.appendChild(row);
  }
  let longest = 0;
  for (let i = 0; i < table.cap; i++) { let l = 0; for (let c = table.buckets[i]; c; c = c.next) l++; if (l > longest) longest = l; }
  $("stats").textContent = `${table.size} accounts \u00b7 ${table.cap} buckets \u00b7 load ${(table.size / table.cap).toFixed(2)} \u00b7 longest chain ${longest}`;
}

/* ---------- actions ---------- */
function register() {
  const upi = key("r-upi"), name = $("r-name").value.trim(), phone = $("r-phone").value.trim();
  const bal = parseFloat($("r-bal").value);
  const e = validUpi(upi);
  if (e) return log("Invalid UPI ID: " + e, true);
  if (!validName(name)) return log("Invalid name (letters, spaces and '.' only).", true);
  if (!validPhone(phone)) return log("Invalid mobile (10 digits, starting 6-9).", true);
  if (isNaN(bal) || bal < 0) return log("Invalid opening balance.", true);
  const r = table.insert(upi, name, phone, bal);
  if (!r.ok) return log(`'${upi}' is already taken.`, true);
  highlight = upi;
  log(`Registered ${upi} in bucket ${r.idx}.`);
  if (r.rehashedFrom) log(`Table rehashed: ${r.rehashedFrom} -> ${table.cap} buckets.`);
  render();
}
function lookup() {
  const upi = key("l-upi"), e = validUpi(upi);
  if (e) return log("Invalid UPI ID: " + e, true);
  const r = table.search(upi);
  if (r.node) {
    highlight = upi;
    $("result").textContent = `${r.node.name}\nPhone: ${r.node.phone}\nBalance: Rs. ${r.node.balance.toFixed(2)}\nBucket ${r.idx}, found after ${r.steps} comparison(s)`;
    log(`Found ${upi} (bucket ${r.idx}, ${r.steps} comparison(s)).`);
  } else {
    highlight = null; $("result").textContent = "";
    log(`No account for '${upi}' (checked ${r.steps} node(s)).`, true);
  }
  render();
}
function del() {
  const upi = key("l-upi"), e = validUpi(upi);
  if (e) return log("Invalid UPI ID: " + e, true);
  if (!table.search(upi).node) return log(`'${upi}' not found.`, true);
  if (!confirm(`Delete ${upi}?`)) return;
  table.remove(upi); highlight = null; $("result").textContent = "";
  log(`Deleted ${upi}.`); render();
}
function pay() {
  const from = key("p-from"), to = key("p-to"), amt = parseFloat($("p-amt").value);
  for (const u of [from, to]) { const e = validUpi(u); if (e) return log("Invalid UPI ID: " + e, true); }
  if (from === to) return log("Cannot pay yourself.", true);
  const s = table.search(from).node, r = table.search(to).node;
  if (!s) return log(`Sender '${from}' not found.`, true);
  if (!r) return log(`Receiver '${to}' not found. Payment cancelled.`, true);
  if (isNaN(amt) || amt <= 0) return log("Invalid amount.", true);
  if (amt > s.balance) return log(`Insufficient balance (available Rs. ${s.balance.toFixed(2)}).`, true);
  s.balance -= amt; r.balance += amt;
  log(`Paid Rs. ${amt.toFixed(2)} from ${from} to ${to}. New balance: Rs. ${s.balance.toFixed(2)}.`);
}
function demo() {
  const d = [["aman@okaxis","Aman Kumar","9876543210"],["tanisha@oksbi","Tanisha","9123456780"],
    ["rahul.k@ybl","Rahul K","9988776655"],["priya_s@paytm","Priya S","8899001122"],
    ["kiran@okhdfcbank","Kiran","7000111222"],["meera-r@ibl","Meera R","9000011111"],
    ["vikram@axl","Vikram","6001234567"],["sneha@upi","Sneha","9345678901"]];
  let added = 0;
  d.forEach((x, i) => { const r = table.insert(x[0], x[1], x[2], 5000 + 1000 * i); if (r.ok) added++; if (r.rehashedFrom) log(`Table rehashed: ${r.rehashedFrom} -> ${table.cap} buckets.`); });
  log(`Loaded ${added} demo accounts.`); render();
}
function clearAll() { table = new HashTable(INIT_CAP); highlight = null; $("result").textContent = ""; log("Table cleared."); render(); }

$("b-register").onclick = register; $("b-lookup").onclick = lookup; $("b-delete").onclick = del;
$("b-pay").onclick = pay; $("b-demo").onclick = demo; $("b-clear").onclick = clearAll;
render();
