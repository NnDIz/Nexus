const fs=require('fs');
const vm=require('vm');
const assert=require('node:assert/strict');
const html=fs.readFileSync('index.html','utf8');

for (const id of ['studyDate','studyLessonNo','studySubject','studyTopic','studyAttendanceStatus','studyAbsenceReason','studyGrade','studyGradeType','studyHomework','studyHomeworkDue','studyHomeworkStatus','studyWorkTitle','studyWorkStatus','studyNotes','studyScheduleDay','studyScheduleSubject','studyScheduleStart','studyScheduleEnd','studyLessonList','studyOpenHomework','studyOpenWorks']) {
  assert.ok(html.includes('id="'+id+'"'), 'Student diary control must exist: '+id);
}
for (const fn of ['studySaveLesson','studySaveSchedule','studyStats','studyOpenWorkItems','studyRender','studyEditLesson','studySetHomework','studySetWork']) {
  assert.ok(html.includes('function '+fn+'('), 'Student diary function must exist: '+fn);
}
assert.ok(html.includes("'studySchedule','studyLessons'"), 'Student diary arrays must be validated and preserved in backups');

const statsSource=html.match(/function studyStats\(lessons\)\s*\{[\s\S]*?\n\}/);
const openSource=html.match(/function studyOpenWorkItems\(lessons\)\s*\{[\s\S]*?\n\}/);
const scheduleSource=html.match(/function studyScheduleIsValid\(item\)\s*\{[\s\S]*?\n\}/);
const lessonSource=html.match(/function studyLessonIsValid\(item\)\s*\{[\s\S]*?\n\}/);
assert.ok(statsSource&&openSource&&scheduleSource&&lessonSource,'Study validation and statistics helpers must exist');
const context={Array,Number,String,Math};
vm.createContext(context);
vm.runInContext([statsSource[0],openSource[0],scheduleSource[0],lessonSource[0]].join('\n'),context);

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
assert.equal(context.studyScheduleIsValid({weekday:1,lessonNo:2,subject:'Math'}),true);
assert.equal(context.studyScheduleIsValid({weekday:8,lessonNo:2,subject:'Math'}),false);
assert.equal(context.studyScheduleIsValid({weekday:1,lessonNo:2.5,subject:'Math'}),false);
assert.equal(context.studyScheduleIsValid({weekday:1,lessonNo:21,subject:'Math'}),false);
console.log('Nexus student diary tests passed');
