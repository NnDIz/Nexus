const fs=require('fs');
const vm=require('vm');
const assert=require('node:assert/strict');
const html=fs.readFileSync('index.html','utf8');

for (const id of ['studyViewDate','studyTodaySchedule','studyTodayResults','studyWeekTitle','studyWeekStart','studyWeekEnd','studyWeekSelect','studyWeeksList','studyWeekOverview','studyEntryDate','studyEntryNo','studyEntrySubject','studyEntryStart','studyEntryEnd','studyEntryHomework','studyEntryWork','studyAssignmentsList','studyAllLessons','studyDate','studyLessonNo','studySubject','studyTopic','studyAttendanceStatus','studyAbsenceReason','studyGrade','studyGradeType','studyNotes']) {
  assert.ok(html.includes('id="'+id+'"'), 'Student diary control must exist: '+id);
}
for (const fn of ['studySaveLesson','studySaveEntry','studyCreateWeek','studyStats','studyOpenWorkItems','studyRender','studyEditLesson','studySetHomework','studySetWork','studyWeekIsValid','studyWeekEntryIsValid','studyEnsureCurrentWeekFromTemplate','studyShowTab']) {
  assert.ok(html.includes('function '+fn+'('), 'Student diary function must exist: '+fn);
}
assert.ok(html.includes("'studySchedule','studyLessons','studyWeeks','studyWeekEntries'"), 'Dated weeks and lesson entries must be validated and preserved in backups');
assert.ok(html.includes('studyShowTab(\'today\')'), 'Opening the study tab must show the current-day view');
assert.ok(html.includes('studyEnsureCurrentWeekFromTemplate()'), 'An existing weekly timetable must be materialized for the current dated week');

const statsSource=html.match(/function studyStats\(lessons\)\s*\{[\s\S]*?\n\}/);
const openSource=html.match(/function studyOpenWorkItems\(lessons\)\s*\{[\s\S]*?\n\}/);
const scheduleSource=html.match(/function studyScheduleIsValid\(item\)\s*\{[\s\S]*?\n\}/);
const weekSource=html.match(/function studyWeekIsValid\(w\)\{[^\n]+/);
const entrySource=html.match(/function studyWeekEntryIsValid\(x,weeks\)\{[^\n]+/);
const rangeSource=html.match(/function studyRangeDates\(start,end\)\{[^\n]+/);
const lessonSource=html.match(/function studyLessonIsValid\(item\)\s*\{[\s\S]*?\n\}/);
assert.ok(statsSource&&openSource&&scheduleSource&&lessonSource&&weekSource&&entrySource&&rangeSource,'Study validation and statistics helpers must exist');
const context={Array,Number,String,Math,Date,iso:d=>d.getFullYear()+'-'+String(d.getMonth()+1).padStart(2,'0')+'-'+String(d.getDate()).padStart(2,'0')};
vm.createContext(context);
vm.runInContext([statsSource[0],openSource[0],scheduleSource[0],lessonSource[0],rangeSource[0],weekSource[0],entrySource[0]].join('\n'),context);

const stats=context.studyStats([
 {grade:'5',attendance:'present',homework:'Read',homeworkStatus:'assigned',workTitle:'Lab',workStatus:'new'},
 {grade:'4',attendance:'late',homework:'Essay',homeworkStatus:'submitted'},
 {grade:'3',attendance:'absent',absenceReason:'illness'},
 {grade:'5',attendance:'excused',absenceReason:'official'}
]);
assert.equal(stats.total,4);
assert.equal(stats.average,4.25);
assert.equal(stats.attendance,67,'Excused absences must not count against attendance');
assert.equal(stats.openHomework,1);
assert.equal(stats.openWorks,1);
assert.equal(context.studyOpenWorkItems([
 {homework:'Read',homeworkStatus:'assigned'},
 {homework:'Done',homeworkStatus:'submitted'},
 {workTitle:'Lab',workStatus:'new'}
]).length,2);
assert.equal(context.studyLessonIsValid({date:'2026-12-28',subject:'Math',attendance:'present'}),true);
assert.equal(context.studyLessonIsValid({date:'28.12.2026',subject:'Math',attendance:'present'}),false);
assert.equal(context.studyWeekIsValid({id:'w1',start:'2026-12-28',end:'2027-01-03'}),true);
assert.equal(context.studyWeekIsValid({id:'w2',start:'2026-12-28',end:'2027-01-10'}),false,'A study week cannot exceed seven days');
const validWeek={id:'w1',start:'2026-12-28',end:'2027-01-03'};
assert.equal(context.studyWeekEntryIsValid({id:'e1',weekId:'w1',date:'2026-12-28',lessonNo:1,subject:'Math'},[validWeek]),true);
assert.equal(context.studyWeekEntryIsValid({id:'e2',weekId:'w1',date:'2027-01-04',lessonNo:1,subject:'Math'},[validWeek]),false,'A lesson must fall inside its assigned week');
assert.equal(context.studyScheduleIsValid({weekday:1,lessonNo:2,subject:'Math'}),true);
assert.equal(context.studyScheduleIsValid({weekday:8,lessonNo:2,subject:'Math'}),false);
assert.equal(context.studyScheduleIsValid({weekday:1,lessonNo:2.5,subject:'Math'}),false);
assert.equal(context.studyScheduleIsValid({weekday:1,lessonNo:21,subject:'Math'}),false);
console.log('Nexus student diary tests passed');
