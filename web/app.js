"use strict";
const paths = {
  dashboard: '<rect x="3" y="3" width="8" height="8" rx="2"/><rect x="13" y="3" width="8" height="5" rx="2"/><rect x="13" y="10" width="8" height="11" rx="2"/><rect x="3" y="13" width="8" height="8" rx="2"/>',
  list: '<path d="M9 6h12M9 12h12M9 18h12M3 6h2M3 12h2M3 18h2"/>',
  play: '<path d="m8 4 12 8-12 8z"/>',
  chart: '<path d="M3 20h18M5 16V9m5 7V4m5 12v-5m5 5V6"/>',
  pulse: '<path d="M2 12h5l3-8 4 16 3-8h5"/>',
  layers: '<path d="m12 3 9 5-9 5-9-5 9-5zm-9 9 9 5 9-5M3 16l9 5 9-5"/>',
  clock: '<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/>',
  cpu: '<rect x="6" y="6" width="12" height="12" rx="2"/><rect x="9" y="9" width="6" height="6" rx="1"/><path d="M9 2v4m6-4v4M9 18v4m6-4v4M2 9h4m-4 6h4m12-6h4m-4 6h4"/>',
  plus: '<path d="M12 5v14M5 12h14"/>',
  edit: '<path d="m4 20 4-1 12-12-3-3L5 16l-1 4zm11-14 3 3"/>',
  trash: '<path d="M4 7h16M9 7V4h6v3M7 7l1 13h8l1-13M10 10v7m4-7v7"/>',
  sort: '<path d="M4 6h16M4 12h11M4 18h6"/>',
  arrow: '<path d="M4 12h15m-6-6 6 6-6 6"/>',
  history: '<path d="M3 12a9 9 0 1 0 3-7L3 8m0-5v5h5M12 7v5l3 2"/>'
};
const icon = name => '<svg class="icon" viewBox="0 0 24 24" aria-hidden="true">' + (paths[name] || '') + '</svg>';
const pages = [
  ['dashboard','Dashboard','dashboard'], ['processes','Processes','list'],
  ['simulator','Simulator','play'], ['results','Results','chart'], ['performance','Performance','pulse']
];
const algorithms = [
  ['FCFS','First Come, First Served','Select the earliest arrived ready process.','clock'],
  ['SJF','Shortest Job First','Select the ready process with the smallest burst.','sort'],
  ['Priority','Priority Scheduling','Select the ready process with the highest priority.','layers'],
  ['RR','Round Robin','Rotate ready processes using a time quantum.','history']
];
const colors = ['#6658d3','#148b83','#427bc0','#aa5d91','#a46724','#5665ac','#437c63'];
const $ = id => document.getElementById(id);
const esc = value => String(value).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmt = n => Number(n || 0).toFixed(2);
const priorityLabel = n => ['','High','Medium','Low'][n] || 'Unknown';
const priorityPill = n => '<span class="pill ' + priorityLabel(n).toLowerCase() + '">' + priorityLabel(n) + '</span>';
let state = {processes:[],runs:[]}, comparison = [], page = 'dashboard', algorithm = 'FCFS', selectedRun = null;
let quantum = 2, rrError = '';
let toastTimer;
function toast(message) {
  $('toast').textContent = message; $('toast').classList.add('show');
  clearTimeout(toastTimer); toastTimer = setTimeout(() => $('toast').classList.remove('show'), 3500);
}
async function request(path, data) {
  const options = data === undefined ? {} : {method:'POST',body:new URLSearchParams(data)};
  const response = await fetch(path, options);
  const body = await response.json();
  if (!response.ok) throw new Error(body.error || 'Request failed.');
  return body;
}
async function refreshComparison() {
  const data = await request('/api/compare?quantum=' + quantum);
  comparison = data.schedules; rrError = data.rrError || '';
}
function quantumInput() {
  return '<label class="quantum-field">Time quantum (units)<input type="number" min="1" max="10000" step="1" value="' +
    quantum + '" data-action="quantum" aria-label="Round Robin time quantum"></label>';
}
async function updateState(data) {
  state = data || await request('/api/state');
  await refreshComparison();
  $('connection').textContent = 'Connected to C++';
  $('top-connection').textContent = 'Server online';
}
function currentSchedule() { return comparison.find(s => s.algorithm === algorithm) || null; }
function runSchedule() { return (state.runs.find(r => r.id === selectedRun) || state.runs[0] || {}).schedule || null; }
function head(kicker, title, description, actions='') {
  return '<div class="page-head"><div><div class="eyebrow">' + kicker + '</div><h1>' + title +
    '</h1><p>' + description + '</p></div><div class="actions">' + actions + '</div></div>';
}
function button(label, action, symbol, kind='primary', extra='') {
  return '<button class="button ' + kind + '" data-action="' + action + '" ' + extra + '>' +
    (symbol ? icon(symbol) : '') + label + '</button>';
}
function metric(label, value, note, symbol) {
  return '<div class="metric"><div class="metric-top"><span>' + label + '</span><span class="metric-icon">' +
    icon(symbol) + '</span></div><div class="metric-value">' + value +
    '</div><div class="metric-note">' + note + '</div></div>';
}
function timeline(s) {
  if (!s || !s.segments.length) return '<div class="empty">Add processes to generate a timeline.</div>';
  const shown = s.segments.slice(0,300);
  const cells = shown.map((t,i) => {
    const length = t.end - t.start;
    const color = colors[Math.max(0,t.id-1)%colors.length];
    return '<div class="gantt-cell" style="flex:' + length + ' 0 0"><div class="segment ' +
      (t.id === 0 ? 'idle' : '') + '" style="' + (t.id ? 'background:' + color : '') +
      '" title="' + esc(t.name) + ' · ' + t.start + '–' + t.end + '">' +
      esc(t.id ? 'P' + t.id : 'Idle') + '</div><span class="tick">' + t.start + '</span>' +
      (i === shown.length-1 ? '<span class="end-tick">' + t.end + '</span>' : '') + '</div>';
  }).join('');
  const legend = [...new Map(s.segments.map(t => [t.id,t])).values()].map(t => '<span><i class="swatch" style="background:' +
    (t.id ? colors[Math.max(0,t.id-1)%colors.length] : '#c5ccda') + '"></i>' + esc(t.name) + '</span>').join('');
  return '<div class="timeline-scroll"><div class="gantt-track" style="min-width:' +
    Math.max(360,shown.length*48) + 'px">' + cells + '</div></div>' +
    (shown.length < s.segments.length ? '<p class="subtle">Showing the first 300 timeline segments.</p>' : '') +
    '<div class="legend">' + legend + '</div>';
}
function processTable(list, editable) {
  if (!list.length) return '<div class="empty">No processes yet. Add a process or load the sample workload.</div>';
  return '<div class="table-wrap"><table><thead><tr><th>ID</th><th>Process</th><th>Arrival</th><th>Burst</th><th>Priority</th>' +
    (editable ? '<th>Actions</th>' : '') + '</tr></thead><tbody>' + list.map(p =>
      '<tr><td class="id-tag">P' + p.id + '</td><td><strong>' + esc(p.name) + '</strong></td><td>' +
      p.arrival + '</td><td>' + p.burst + '</td><td>' + priorityPill(p.priority) + '</td>' +
      (editable ? '<td><div class="actions"><button class="icon-button" data-action="edit" data-id="' + p.id +
        '" aria-label="Edit ' + esc(p.name) + '">' + icon('edit') + '</button><button class="icon-button danger" data-action="delete" data-id="' +
        p.id + '" aria-label="Delete ' + esc(p.name) + '">' + icon('trash') + '</button></div></td>' : '') + '</tr>'
    ).join('') + '</tbody></table></div>';
}
function dashboard() {
  const s = runSchedule() || comparison[0];
  const label = state.runs.length ? 'Latest saved run' : 'Current workload preview';
  return head('WORKSPACE OVERVIEW','System Dashboard','Explore CPU scheduling behavior in a single-processor simulation.') +
    '<section class="hero"><div class="hero-copy"><div class="eyebrow">SCHEDULING WORKSPACE</div>' +
    '<h2>CPU Scheduling Studio</h2><p>Build a workload, choose a scheduling policy, and inspect the execution timeline.</p>' +
    '<div class="actions" style="margin-top:15px">' + button('Open simulator','go','arrow','primary','data-page="simulator"') +
    '</div></div><div class="hero-art" aria-hidden="true"><div class="art-row"><i style="width:46%"></i><i style="width:32%"></i><i style="width:17%"></i></div>' +
    '<div class="art-row"><i style="width:22%"></i><i style="width:50%"></i><i style="width:23%"></i></div>' +
    '<div class="art-row"><i style="width:35%"></i><i style="width:20%"></i><i style="width:40%"></i></div></div></section>' +
    '<div class="metrics">' +
    metric('Processes',state.processes.length,'Current workload','layers') +
    metric('Avg. waiting',s ? fmt(s.averageWaiting) : '—','Time units · ' + label,'clock') +
    metric('Avg. turnaround',s ? fmt(s.averageTurnaround) : '—','Time units · ' + label,'history') +
    metric('CPU utilization',s ? fmt(s.utilization) + '%' : '—','Simulated · ' + label,'cpu') + '</div>' +
    '<section class="panel"><div class="panel-head"><div><h2>Execution timeline</h2><p class="subtle">' +
    label + (s ? ' · ' + s.algorithm : '') + '</p></div>' + button('View results','go','arrow','secondary','data-page="results"') +
    '</div>' + timeline(s) + '</section>' +
    '<section class="panel"><div class="panel-head"><div><h2>Current workload</h2><p class="subtle">Processes available for the next simulation.</p></div>' +
    button('Manage processes','go','list','secondary','data-page="processes"') + '</div>' + processTable(state.processes,false) + '</section>';
}
function processesPage() {
  return head('WORKLOAD INPUT','Process Management','Define the processes that will enter the simulated ready queue.',
    button('Add process','add','plus')) +
    '<section class="panel"><div class="panel-head"><div><h2>Process list</h2><p class="subtle">' +
    state.processes.length + ' processes · Priority 1 is highest.</p></div><div class="actions">' +
    button('Load sample','sample','layers','secondary') + button('Clear list','clear','trash','secondary') +
    '</div></div>' + processTable(state.processes,true) + '</section>' +
    '<div class="notice">Arrival and burst are simulated time units. Burst must be at least 1. Editing this list leaves saved results unchanged.</div>';
}
function simulatorPage() {
  return head('SCHEDULING ENGINE','Scheduling Simulator','Choose an algorithm and run it against the current workload.') +
    '<div class="algorithm-grid">' + algorithms.map(a =>
      '<button class="algorithm-card ' + (algorithm === a[0] ? 'selected' : '') + '" data-action="algorithm" data-value="' + a[0] +
      '" aria-pressed="' + (algorithm === a[0]) + '"><span class="algo-icon">' + icon(a[3]) + '</span><h3>' + a[0] +
      '</h3><p><strong>' + a[1] + '</strong><br>' + a[2] + '</p></button>').join('') + '</div>' +
    '<section class="panel"><div class="panel-head"><div><h2>Simulation input</h2><p class="subtle">The scheduler uses this workload for ' +
    algorithm + '.</p></div>' + button('Edit workload','go','edit','secondary','data-page="processes"') + '</div>' +
    (algorithm === 'RR' ? quantumInput() : '') + processTable(state.processes,false) + '<div class="actions" style="margin-top:18px">' +
    button('Run simulation','run','play','primary',state.processes.length ? '' : 'disabled') + '</div></section>' +
    '<div class="notice">' + (algorithm === 'RR'
      ? 'Round Robin runs each ready process for up to one quantum, then queues unfinished work at the back. Arrivals at the slice boundary enter before the preempted process.'
      : 'Once selected, a process runs to completion. A process can only be selected after its arrival. Ties use arrival time, then ID.') + '</div>';
}
function resultsPage() {
  const s = runSchedule();
  const chooser = state.runs.length ? '<select class="select-run" data-action="select-run" aria-label="Saved run">' +
    state.runs.map(r => '<option value="' + r.id + '" ' + ((selectedRun || state.runs[0].id) === r.id ? 'selected' : '') +
      '>Run #' + r.id + ' · ' + r.schedule.algorithm + ' · ' + esc(r.created.replace('T',' ').slice(0,16)) + '</option>').join('') + '</select>' : '';
  if (!s) return head('SAVED OUTPUT','Simulation Results','Review a saved execution timeline and process metrics.') +
    '<section class="panel"><div class="empty">No saved runs yet.</div><div class="actions">' +
    button('Open simulator','go','play','primary','data-page="simulator"') + '</div></section>';
  return head('SAVED OUTPUT','Simulation Results','Inspect the selected run and its calculated process metrics.',chooser) +
    '<div class="metrics">' + metric('Algorithm',esc(s.algorithm),s.algorithm === 'RR' ? 'Quantum · ' + (s.quantum || 2) : 'Non-preemptive','sort') +
    metric('Avg. waiting',fmt(s.averageWaiting),'Time units','clock') +
    metric('Avg. turnaround',fmt(s.averageTurnaround),'Time units','history') +
    metric('CPU utilization',fmt(s.utilization)+'%','Simulated','cpu') + '</div>' +
    '<section class="panel"><div class="panel-head"><div><h2>Gantt chart</h2><p class="subtle">Execution order with idle intervals.</p></div></div>' +
    timeline(s) + '</section><section class="panel"><div class="panel-head"><h2>Process results</h2></div><div class="table-wrap"><table>' +
    '<thead><tr><th>Process</th><th>AT</th><th>BT</th><th>Start</th><th>CT</th><th>WT</th><th>TAT</th></tr></thead><tbody>' +
    s.results.map(r => '<tr><td><strong>P' + r.id + ' · ' + esc(r.name) + '</strong></td><td>' + r.arrival +
      '</td><td>' + r.burst + '</td><td>' + r.start + '</td><td>' + r.completion + '</td><td>' + r.waiting +
      '</td><td>' + r.turnaround + '</td></tr>').join('') + '</tbody></table></div></section>';
}
function performancePage() {
  if (!state.processes.length) return head('WORKLOAD ANALYSIS','Performance Analysis','Compare scheduling policies on identical input.') +
    '<section class="panel"><div class="empty">Add a workload to compare algorithms.</div></section>';
  const best = Math.min(...comparison.map(s => s.averageWaiting));
  const max = Math.max(1,...comparison.map(s => s.averageWaiting));
  return head('WORKLOAD ANALYSIS','Performance Analysis','Compare scheduling policies using the current process list.') +
    '<div class="notice">This comparison is recalculated from the current workload. All times and CPU utilization are simulated.</div>' +
    quantumInput() + (rrError ? '<div class="notice">' + esc(rrError) + '</div>' : '') +
    '<section class="panel"><div class="panel-head"><div><h2>Average waiting time</h2><p class="subtle">Lower values indicate less waiting for this workload.</p></div></div>' +
    comparison.map(s => '<div class="bar-row"><strong>' + s.algorithm + '</strong><div class="bar-track"><div class="bar-fill" style="width:' +
      (100*s.averageWaiting/max) + '%"></div></div><span>' + fmt(s.averageWaiting) + '</span></div>').join('') +
    '</section><section class="panel"><div class="panel-head"><h2>Algorithm comparison</h2></div><div class="table-wrap"><table>' +
    '<thead><tr><th>Algorithm</th><th>Avg. waiting</th><th>Avg. turnaround</th><th>Utilization</th><th>Throughput</th></tr></thead><tbody>' +
    comparison.map(s => '<tr><td><strong>' + s.algorithm + '</strong> ' + (s.averageWaiting === best ? '<span class="pill algo-pill">Lowest wait</span>' : '') +
      '</td><td>' + fmt(s.averageWaiting) + '</td><td>' + fmt(s.averageTurnaround) + '</td><td>' + fmt(s.utilization) +
      '%</td><td>' + Number(s.throughput).toFixed(3) + '/unit</td></tr>').join('') + '</tbody></table></div></section>' +
    comparison.map(s => '<section class="panel"><div class="panel-head"><h2>' + s.algorithm + ' timeline</h2></div>' + timeline(s) + '</section>').join('');
}
function render() {
  const p = pages.find(x => x[0] === page) || pages[0];
  $('crumb').textContent = p[1];
  $('navigation').innerHTML = pages.map(x => '<button class="nav-item ' + (x[0] === page ? 'active' : '') +
    '" data-action="go" data-page="' + x[0] + '" ' + (x[0] === page ? 'aria-current="page"' : '') + '>' +
    icon(x[2]) + x[1] + '</button>').join('');
  const views = {dashboard,processes:processesPage,simulator:simulatorPage,results:resultsPage,performance:performancePage};
  $('content').innerHTML = views[page]();
}
function navigate(target) {
  if (!pages.some(p => p[0] === target)) return;
  page = target;
  if (location.hash !== '#' + target) location.hash = target;
  render(); window.scrollTo(0,0);
}
function editProcess(id) {
  const p = state.processes.find(x => x.id === id);
  const form = $('process-form');
  form.reset();
  form.elements.id.value = p ? p.id : 0;
  form.elements.name.value = p ? p.name : '';
  form.elements.arrival.value = p ? p.arrival : 0;
  form.elements.burst.value = p ? p.burst : 4;
  form.elements.priority.value = p ? p.priority : 2;
  $('dialog-title').textContent = p ? 'Edit process' : 'Add process';
  $('process-dialog').showModal();
}
document.addEventListener('click', async e => {
  const b = e.target.closest('[data-action]');
  if (!b || b.tagName === 'SELECT') return;
  const action = b.dataset.action, id = Number(b.dataset.id);
  try {
    if (action === 'go') navigate(b.dataset.page);
    else if (action === 'add' || action === 'edit') editProcess(id);
    else if (action === 'algorithm') { algorithm = b.dataset.value; render(); }
    else if (action === 'delete') {
      if (!confirm('Delete this process from the workload?')) return;
      await updateState(await request('/api/delete',{id})); render(); toast('Process deleted.');
    } else if (action === 'sample' || action === 'clear') {
      if (!confirm(action === 'sample' ? 'Replace the current workload with the sample?' : 'Clear the current workload?')) return;
      await updateState(await request('/api/' + action,{})); render(); toast(action === 'sample' ? 'Sample loaded.' : 'Workload cleared.');
    } else if (action === 'run') {
      b.disabled = true;
      if (algorithm === 'RR' && !validQuantum()) { toast('Enter a valid time quantum.'); b.disabled = false; return; }
      await updateState(await request('/api/run',{algorithm,quantum}));
      selectedRun = state.runs[0].id; navigate('results'); toast('Simulation saved.');
    }
  } catch (error) { toast(error.message); b.disabled = false; }
});
function validQuantum() {
  const input = document.querySelector('[data-action="quantum"]');
  if (!input) return true;
  if (!input.checkValidity() || !Number.isInteger(Number(input.value)) || !input.value) return false;
  quantum = Number(input.value); return true;
}
document.addEventListener('change', async e => {
  if (e.target.dataset.action === 'select-run') { selectedRun = Number(e.target.value); render(); }
  if (e.target.dataset.action === 'quantum') {
    if (!validQuantum()) { toast('Quantum must be an integer from 1 to 10000.'); e.target.value = quantum; return; }
    try { await refreshComparison(); if (page === 'performance') render(); }
    catch (error) { toast(error.message); }
  }
});
$('process-form').addEventListener('submit', async e => {
  e.preventDefault();
  try {
    const data = Object.fromEntries(new FormData(e.currentTarget));
    data.name = data.name.trim();
    await updateState(await request('/api/process',data));
    $('process-dialog').close(); render(); toast('Process saved.');
  } catch (error) { toast(error.message); }
});
['close-dialog','cancel-dialog'].forEach(id => $(id).addEventListener('click',() => $('process-dialog').close()));
window.addEventListener('hashchange',() => {
  const target = location.hash.slice(1);
  if (pages.some(p => p[0] === target)) { page = target; render(); window.scrollTo(0,0); }
});
async function start() {
  const target = location.hash.slice(1);
  if (pages.some(p => p[0] === target)) page = target;
  try { await updateState(); render(); }
  catch (error) {
    $('connection').textContent = 'Disconnected'; $('top-connection').textContent = 'Server unavailable';
    $('content').innerHTML = '<div class="notice">Could not connect to the C++ server. Check that it is running and refresh this page.</div>';
  }
}
start();
