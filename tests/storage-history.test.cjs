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

const activityStart = html.indexOf('function nexusActivityLabel');
const activityEnd = html.indexOf('function renderTrash()', activityStart);
assert.ok(activityStart >= 0 && activityEnd > activityStart, 'Activity helpers must exist');
const activityContext = {
  nexusValidData(value) { return !!value && typeof value === 'object' && !Array.isArray(value) && ['diary','tasks','events','notes','reminders','money','projects','trash','activity'].every(k => value[k] === undefined || Array.isArray(value[k])); },
  Date, JSON, Array, Object, Map, Set, String
};
vm.createContext(activityContext);
vm.runInContext(html.slice(activityStart, activityEnd), activityContext);
const base = {diary:[],tasks:[{id:'t1',title:'Old'}],events:[],notes:[],reminders:[],money:[],projects:[],trash:[],activity:[]};
const next = {diary:[{id:'d1',title:'New diary'}],tasks:[{id:'t1',title:'Changed'}],events:[],notes:[],reminders:[],money:[],projects:[],trash:[{trashId:'tr1',kind:'projects',label:'Project · P',item:{id:'p1',title:'P'}}],activity:[]};
const events = activityContext.nexusBuildActivityEvents(base,next);
assert.ok(events.some(x=>x.action==='created'&&x.entityId==='d1'), 'New records must be logged');
assert.ok(events.some(x=>x.action==='updated'&&x.entityId==='t1'), 'Edited records must be logged');
assert.ok(events.some(x=>x.action==='deleted'&&x.entityId==='t1')===false, 'Existing records must not be logged as deleted');
const restoreBefore = {...next, trash:[{trashId:'tr2',kind:'notes',label:'Note',item:{id:'n1',title:'N'}}]};
const restoreAfter = {...next, trash:[], notes:[{id:'n1',title:'N'}]};
const restoreEvents = activityContext.nexusBuildActivityEvents(restoreBefore,restoreAfter);
assert.ok(restoreEvents.some(x=>x.action==='restored'&&x.entityId==='n1'), 'Restores must be logged');
const permanentEvents = activityContext.nexusBuildActivityEvents(restoreBefore,{...restoreBefore,trash:[]});
assert.ok(permanentEvents.some(x=>x.action==='permanently_deleted'), 'Permanent deletion must be logged');
const projectBefore = {diary:[],tasks:[],events:[],notes:[],reminders:[],money:[],projects:[{id:'p1',title:'Project'}],trash:[],activity:[]};
const projectAfter = {...projectBefore,tasks:[{id:'t2',title:'Task',projectId:'p1'}],events:[{id:'e2',title:'Event',projectId:'p1',taskId:'t2'}],money:[{id:'m2',title:'Cost',projectId:'p1'}]};
const projectEvents = activityContext.nexusBuildActivityEvents(projectBefore,projectAfter);
for (const id of ['t2','e2','m2']) {
  assert.ok(projectEvents.some(x=>x.entityId===id&&x.projectId==='p1'), 'Activity must retain project relation for '+id);
}
console.log('Nexus project relationship tests passed');


const importStart = html.indexOf('function importData(e)');
const importEnd = html.indexOf('function clearData()', importStart);
assert.ok(importStart >= 0 && importEnd > importStart, 'Backup import handler must exist');
const importStorage = new Map([['nexus.web.v1', JSON.stringify({ diary: [{ id: 'keep' }], tasks: [], events: [], notes: [], reminders: [], money: [], projects: [], studySchedule: [], studyLessons: [] })]]);
const importLocalStorage = {
  getItem: k => importStorage.has(k) ? importStorage.get(k) : null,
  setItem: (k, v) => importStorage.set(k, String(v)),
  removeItem: k => importStorage.delete(k)
};
const importContext = {
  db: { diary: [{ id: 'keep' }], tasks: [], events: [], notes: [], reminders: [], money: [], projects: [] },
  key: 'nexus.web.v1',
  localStorage: importLocalStorage,
  nexusDataFromBackup: parsed => {
    if (!parsed || typeof parsed !== 'object' || Array.isArray(parsed)) throw new Error('Файл должен содержать объект JSON');
    const data = parsed.app === 'Nexus' && parsed.data ? parsed.data : parsed;
    if (!['diary','tasks','events','notes','reminders','money','projects','trash','activity','studySchedule','studyLessons'].every(k => data[k] === undefined || Array.isArray(data[k]))) throw new Error('Структура файла не похожа на резервную копию Nexus');
    return data;
  },
  nexusSaveSnapshot() { importContext.snapshotCalls = (importContext.snapshotCalls || 0) + 1; },
  save() { if (importContext.failSave) return false; importLocalStorage.setItem('nexus.web.v1', JSON.stringify(importContext.db)); return true; },
  renderAll() {},
  toast(message) { importContext.lastToast = message; },
  FileReader: class { readAsText(file) { this.result = file.content; this.onload(); } },
  JSON, Array, Object, String, Date, console
};
vm.createContext(importContext);
vm.runInContext(html.slice(importStart, importEnd), importContext);
const inputFor = content => ({ target: { files: [{ content, size: Buffer.byteLength(content), name: 'backup.json' }], value: 'backup.json' } });
vm.runInContext("importData(" + JSON.stringify(inputFor(JSON.stringify({ diary: [{ id: 'imported' }], tasks: [], events: [], notes: [], reminders: [], money: [], projects: [], studySchedule: [{ id: 'lesson1' }], studyLessons: [{ id: 'log1' }] }))) + ")", importContext);
assert.equal(importContext.db.diary[0].id, 'imported', 'Valid backup must be imported');
assert.equal(importContext.snapshotCalls, 1, 'Current data must be snapshotted before import');
assert.match(importContext.lastToast, /импортирована/);

const stableBeforeInvalid = importContext.db;
vm.runInContext("importData(" + JSON.stringify(inputFor(JSON.stringify({ diary: 'not-an-array' }))) + ")", importContext);
assert.equal(importContext.db, stableBeforeInvalid, 'Malformed backup must not replace current data');
assert.match(importContext.lastToast, /Структура файла/);

const stableBeforeBadJson = importContext.db;
vm.runInContext("importData(" + JSON.stringify(inputFor('{broken json')) + ")", importContext);
assert.equal(importContext.db, stableBeforeBadJson, 'Invalid JSON must not replace current data');

const stableBeforeFailedSave = importContext.db;
const rawBeforeFailedSave = importLocalStorage.getItem('nexus.web.v1');
importContext.failSave = true;
importContext.importData(inputFor(JSON.stringify({ diary: [{ id: 'not-saved' }], tasks: [], events: [], notes: [], reminders: [], money: [], projects: [] })));
assert.equal(importContext.db, stableBeforeFailedSave, 'Failed storage write must restore the in-memory workspace');
assert.equal(importLocalStorage.getItem('nexus.web.v1'), rawBeforeFailedSave, 'Failed storage write must preserve the previous stored workspace');
importContext.failSave = false;

importContext.importData({ target: { files: [{ content: '', size: 5 * 1024 * 1024 + 1 }], value: 'large.json' } });
assert.equal(importContext.db, stableBeforeFailedSave, 'Oversized backup must not replace current data');
assert.match(importContext.lastToast, /5 МБ/, 'Oversized backup must show a clear size warning');
console.log('Nexus backup import validation tests passed');

const webEntry = fs.readFileSync('web/index.html', 'utf8');
assert.ok(webEntry.includes("location.replace('../')"), 'Legacy web path must redirect to the canonical app');

// Student diary acceptance checks
const studyHtml = html;
for (const id of ['studyDate','studyLessonNo','studySubject','studyTopic','studyAttendanceStatus','studyAbsenceReason','studyGrade','studyGradeType','studyHomework','studyHomeworkDue','studyHomeworkStatus','studyWorkTitle','studyWorkStatus','studyNotes','studyScheduleDay','studyScheduleSubject','studyScheduleStart','studyScheduleEnd','studyLessonList','studyOpenHomework','studyOpenWorks']) {
  assert.ok(studyHtml.includes('id="'+id+'"'), 'Student diary control must exist: '+id);
}
for (const fn of ['studySaveLesson','studySaveSchedule','studyStats','studyOpenWorkItems','studyRender','studyEditLesson','studySetHomework','studySetWork']) {
  assert.ok(studyHtml.includes('function '+fn+'('), 'Student diary function must exist: '+fn);
}
assert.ok(studyHtml.includes("'studySchedule','studyLessons'"), 'Student diary arrays must be validated and preserved in backups');
const extractFunction = name => {
  const match = studyHtml.match(new RegExp('function '+name+'\\([^)]*\\)\\s*\\{([\\s\\S]*?)\\n\\}'));
  assert.ok(match, 'Could not extract '+name);
  return 'function '+name+'('+ (name==='studyStats'?'lessons':name==='studyOpenWorkItems'?'lessons':'item') +'){'+match[1]+'\n}';
};
const studyContext = {Array, Number, String, Math};
vm.createContext(studyContext);
const statsSource = studyHtml.match(/function studyStats\\(lessons\\)\\s*\\{[\\s\\S]*?\\n\\}/);
const openSource = studyHtml.match(/function studyOpenWorkItems\\(lessons\\)\\s*\\{[\\s\\S]*?\\n\\}/);
assert.ok(statsSource && openSource, 'Study statistics helpers must be available');
vm.runInContext(statsSource[0]+';'+openSource[0], studyContext);
const stats = studyContext.studyStats([
 {grade:'5',attendance:'present',homework:'Read',homeworkStatus:'assigned',workTitle:'Lab',workStatus:'new'},
 {grade:'4',attendance:'late',homework:'Essay',homeworkStatus:'submitted'},
 {grade:'3',attendance:'absent',absenceReason:'illness'},
 {grade:'5',attendance:'excused',absenceReason:'official'}
]);
assert.equal(stats.total,4);
assert.equal(stats.average,4.25);
assert.equal(stats.attendance,67, 'Excused absences must not count against attendance');
assert.equal(stats.openHomework,1);
assert.equal(stats.openWorks,1);
assert.equal(studyContext.studyOpenWorkItems([
 {homework:'Read',homeworkStatus:'assigned'},
 {homework:'Done',homeworkStatus:'submitted'},
 {workTitle:'Lab',workStatus:'new'}
]).length,2);
console.log('Nexus student diary tests passed');
