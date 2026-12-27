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
