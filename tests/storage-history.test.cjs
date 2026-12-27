const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');

const html = fs.readFileSync('index.html', 'utf8');
const start = html.indexOf('const NEXUS_SCHEMA_VERSION=');
const end = html.indexOf('function nexusRecoverStartup()', start);
assert.ok(start >= 0 && end > start, 'Storage helpers must be present in index.html');

const values = new Map();
const localStorage = {
  getItem: key => values.has(key) ? values.get(key) : null,
  setItem: (key, value) => values.set(key, String(value)),
  removeItem: key => values.delete(key)
};
const context = {
  localStorage, key: 'nexus.web.v1',
  $: () => null,
  Date, JSON, Array, Object, console
};
vm.createContext(context);
vm.runInContext(html.slice(start, end), context);

for (let i = 1; i <= 6; i++) {
  localStorage.setItem('nexus.web.v1', JSON.stringify({
    diary: [{ id: 'entry-' + i, body: 'version ' + i }],
    tasks: [], events: [], notes: [], reminders: [], money: [], projects: []
  }));
  vm.runInContext('nexusSaveSnapshot()', context);
}
const history = JSON.parse(localStorage.getItem('nexus.web.history.v1'));
assert.equal(history.length, 4, 'History must keep only four versions');
assert.equal(history[0].data.diary[0].id, 'entry-6', 'Newest snapshot must be first');
assert.equal(history[3].data.diary[0].id, 'entry-3', 'Oldest retained snapshot must be the fourth');
assert.ok(history.every(item => item.app === 'Nexus' && Array.isArray(item.data.diary)));
assert.ok(localStorage.getItem('nexus.web.snapshot.v1'), 'Legacy single-snapshot key must remain populated');

localStorage.setItem('nexus.web.history.v1', JSON.stringify([{ broken: true }, ...history]));
const filtered = vm.runInContext('nexusReadHistory()', context);
assert.equal(filtered.length, 4, 'Invalid history entries must be ignored');
console.log('Nexus local backup history tests passed');


const trashStart = html.indexOf('function nexusTrashLabel');
const trashEnd = html.indexOf('function globalSearchClose()', trashStart);
assert.ok(trashStart >= 0 && trashEnd > trashStart, 'Trash functions must exist');
const trashContext = {
  db: {
    diary: [], tasks: [], events: [], notes: [], reminders: [], money: [],
    projects: [{ id: 'project-1', title: 'Project One' }],
    trash: []
  },
  uid: (() => { let n = 0; return () => 'trash-' + (++n); })(),
  nexusTrashLabel(k, item) { return k + ' · ' + (item.title || item.text || 'entry'); },
  save() { return true; },
  lastToast: '',
  refreshTaskProjectOptions() {},
  renderTrash() {},
  confirm() { return true; },
  Date, JSON, Array, Object, String, Number, Math,
};
trashContext.arr = k => trashContext.db[k] || (trashContext.db[k] = []);
trashContext.toast = message => { trashContext.lastToast = message; };
vm.createContext(trashContext);
vm.runInContext(html.slice(trashStart, trashEnd), trashContext);
trashContext.db.tasks.push({ id: 'task-1', title: 'Linked task', projectId: 'project-1' });
vm.runInContext("removeItem('projects', 'project-1')", trashContext);
assert.equal(trashContext.db.projects.length, 0, 'Deleted project must leave active list');
assert.equal(trashContext.db.tasks[0].projectId, '', 'Linked tasks must be detached while project is in trash');
assert.equal(trashContext.db.trash.length, 1, 'Deleted project must enter trash');
const trashId = trashContext.db.trash[0].trashId;
vm.runInContext("restoreTrashItem('" + trashId + "')", trashContext);
assert.equal(trashContext.db.projects.length, 1, 'Project must be restored');
assert.equal(trashContext.db.tasks[0].projectId, 'project-1', 'Project-task link must be restored');
assert.equal(trashContext.db.trash.length, 0, 'Restored item must leave trash');

trashContext.db.notes.push({ id: 'note-1', title: 'Keep me' });
vm.runInContext("removeItem('notes', 'note-1')", trashContext);
assert.equal(trashContext.db.trash.length, 1, 'Ordinary records must enter trash');
trashContext.db.notes.push({ id: 'note-1', title: 'New conflicting note' });
const noteTrashId = trashContext.db.trash[0].trashId;
vm.runInContext("restoreTrashItem('" + noteTrashId + "')", trashContext);
assert.equal(trashContext.db.trash.length, 1, 'ID collision must not destroy trashed record');
assert.match(trashContext.lastToast, /ID/);
console.log('Nexus trash/restore tests passed');
