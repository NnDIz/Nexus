/* Nexus 3.0 — workspace architecture layer.
   Keeps existing view IDs, renderers and storage intact; changes navigation context only. */
(()=>{
  const definitions=[
    {id:'home',label:'Главная',eyebrow:'NEXUS / COMMAND CENTER',views:['home']},
    {id:'personal',label:'Личное',eyebrow:'PERSONAL / DAILY LIFE',views:['diary','calendar','tasks','reminders','notes'],defaultView:'calendar'},
    {id:'study',label:'Учёба',eyebrow:'ACADEMIC / WORKSPACE',views:['study'],defaultView:'study'},
    {id:'projects',label:'Проекты',eyebrow:'BUILD / PROJECT SPACE',views:['projects'],defaultView:'projects'},
    {id:'finance',label:'Финансы',eyebrow:'MONEY / OVERVIEW',views:['finance'],defaultView:'finance'},
    {id:'system',label:'Система',eyebrow:'SYSTEM / PREFERENCES',views:['weather','settings'],defaultView:'settings'}
  ];
  const byView=Object.fromEntries(definitions.flatMap(w=>w.views.map(v=>[v,w])));
  const nav=document.getElementById('nav');
  const main=document.querySelector('.main');
  const top=document.querySelector('.top');
  if(!nav||!main||!top)return;
  const tabs=document.createElement('nav');
  tabs.className='workspace-switcher';
  tabs.setAttribute('aria-label','Рабочие пространства');
  tabs.innerHTML=definitions.map(w=>'<button type="button" class="workspace-tab" data-workspace="'+w.id+'">'+w.label+'</button>').join('');
  top.parentNode.insertBefore(tabs,top);
  const context=document.createElement('div');
  context.className='workspace-context';
  context.setAttribute('aria-live','polite');
  tabs.insertAdjacentElement('afterend',context);
  const buttons=[...nav.querySelectorAll('button[data-view]')];
  const labels=[...nav.querySelectorAll('.nav-group-label')];
  const originalNavigate=window.navigate;
  let activeWorkspace='home';
  let activeView='home';
  function setWorkspace(id,preferred){
    const w=definitions.find(x=>x.id===id)||definitions[0];
    activeWorkspace=w.id;
    const target=preferred&&w.views.includes(preferred)?preferred:(w.views.includes(activeView)?activeView:(w.defaultView||w.views[0]));
    buttons.forEach(b=>{
      const visible=w.views.includes(b.dataset.view);
      b.hidden=!visible;
      b.setAttribute('aria-hidden',String(!visible));
    });
    labels.forEach(label=>{
      let next=label.nextElementSibling,has=false;
      while(next&& !next.classList.contains('nav-group-label')){
        if(next.matches('button[data-view]')&&!next.hidden)has=true;
        next=next.nextElementSibling;
      }
      label.hidden=!has;
    });
    tabs.querySelectorAll('button').forEach(b=>{
      const selected=b.dataset.workspace===w.id;
      b.classList.toggle('active',selected);
      b.setAttribute('aria-pressed',String(selected));
    });
    context.innerHTML='<span>'+w.eyebrow+'</span><strong>'+w.label+'</strong><small>'+(w.id==='home'?'Общая картина и быстрый доступ':'Отдельное пространство · '+w.views.length+' '+(w.views.length===1?'раздел':'раздела'))+'</small>';
    if(originalNavigate)originalNavigate(target);
    activeView=target;
    document.body.dataset.workspace=w.id;
    document.querySelector('.page-heading .eyebrow').textContent=w.eyebrow;
    try{localStorage.setItem('nexus.activeWorkspace',w.id);localStorage.setItem('nexus.activeView',target)}catch(_){}
  }
  window.navigate=function(view){
    const w=byView[view]||definitions[0];
    setWorkspace(w.id,view);
  };
  tabs.addEventListener('click',e=>{
    const button=e.target.closest('[data-workspace]');
    if(button)setWorkspace(button.dataset.workspace);
  });
  // The existing delegated #nav click handler already calls window.navigate().
  // A second per-button handler would render every navigation twice.
  let savedWorkspace='',savedView='';
  try{savedWorkspace=localStorage.getItem('nexus.activeWorkspace')||'';savedView=localStorage.getItem('nexus.activeView')||''}catch(_){}
  const fallback=document.querySelector('.view.active')?.id||'home';
  const savedDefinition=definitions.find(w=>w.id===savedWorkspace);
  const initialView=savedDefinition&&savedDefinition.views.includes(savedView)?savedView:fallback;
  const initialWorkspace=(byView[initialView]||definitions[0]).id;
  setWorkspace(initialWorkspace,initialView);
  window.nexusWorkspace={get active(){return activeWorkspace},get view(){return activeView},go:setWorkspace};
})();