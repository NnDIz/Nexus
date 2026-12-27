const fs=require('fs');
const vm=require('vm');
const assert=require('node:assert/strict');
const html=fs.readFileSync('index.html','utf8');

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
