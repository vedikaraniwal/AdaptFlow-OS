let allocationMode="adaptive",latestResult=null,cpuChart,diskChart,compareChart,overviewChart,monitorChart,resourceChart,lastEngineSample=-1;
const $=id=>document.getElementById(id);
Chart.defaults.color="#A7B0BF";Chart.defaults.font.family="Manrope";Chart.defaults.font.size=12;Chart.defaults.plugins.legend.labels.color="#C0CBD7";Chart.defaults.borderColor="rgba(154,177,213,.12)";
const teal="#62EFFF",violet="#5CA9FF",mint="#69E6B5",amber="#FFC36A",rose="#FF829D",blue="#A9D7FF",orange="#E7A45E";
function chartOptions(){return{responsive:true,maintainAspectRatio:false,plugins:{legend:{labels:{color:"#AEB8C7",usePointStyle:true,boxWidth:8}}},scales:{x:{grid:{color:"rgba(154,177,213,.08)"},ticks:{color:"#8293AA"}},y:{beginAtZero:true,grid:{color:"rgba(154,177,213,.10)"},ticks:{color:"#8293AA"}}}}}
function initCharts(){
 const o=chartOptions();
 overviewChart=new Chart($("overviewChart"),{type:"line",data:{labels:[],datasets:[
  {label:"CPU load",data:[],borderColor:teal,backgroundColor:"rgba(98,239,255,.08)",fill:true,tension:.38,pointRadius:1},
  {label:"Memory load",data:[],borderColor:blue,backgroundColor:"rgba(169,215,255,.035)",fill:false,tension:.38,pointRadius:1},
  {label:"Disk usage",data:[],borderColor:rose,backgroundColor:"rgba(255,95,162,.04)",fill:false,tension:.38,pointRadius:1}
 ]},options:{...o,scales:{...o.scales,y:{...o.scales.y,max:100}}}});
 monitorChart=new Chart($("monitorChart"),{type:"line",data:{labels:[],datasets:[
  {label:"CPU utilization",data:[],borderColor:teal,backgroundColor:"rgba(98,239,255,.08)",fill:true,tension:.35,pointRadius:1},
  {label:"RAM utilization",data:[],borderColor:blue,backgroundColor:"rgba(169,215,255,.035)",fill:false,tension:.35,pointRadius:1},
  {label:"Disk utilization",data:[],borderColor:rose,backgroundColor:"rgba(255,95,162,.04)",fill:false,tension:.35,pointRadius:1}
 ]},options:{...o,scales:{...o.scales,y:{...o.scales.y,max:100}}}});
 resourceChart=new Chart($("resourceChart"),{type:"line",data:{labels:[],datasets:[
  {label:"Queue length",data:[],borderColor:teal,tension:.3,pointRadius:1},
  {label:"Active workers",data:[],borderColor:violet,tension:.3,pointRadius:1},
  {label:"Pending I/O",data:[],borderColor:amber,tension:.3,pointRadius:1},
  {label:"Allocated memory (KB)",data:[],borderColor:rose,tension:.3,pointRadius:1,yAxisID:"y1"}
 ]},options:{...o,scales:{...o.scales,y:{...o.scales.y,title:{display:true,text:"Queue / workers / I/O",color:"#8995A7"}},y1:{position:"right",beginAtZero:true,grid:{drawOnChartArea:false},ticks:{color:"#8293AA"},title:{display:true,text:"Memory KB",color:"#8995A7"}}}}});
 cpuChart=new Chart($("cpuChart"),{type:"bar",data:{labels:["FCFS","Round Robin","Priority"],datasets:[{label:"Average waiting",data:[0,0,0],backgroundColor:[teal,violet,amber],borderRadius:7,borderSkipped:false},{label:"Average turnaround",data:[0,0,0],backgroundColor:[mint,blue,rose],borderRadius:7,borderSkipped:false}]},options:o});
 diskChart=new Chart($("diskChart"),{type:"bar",data:{labels:["FCFS","SSTF","SCAN","C-SCAN"],datasets:[{label:"Total head movement",data:[0,0,0,0],backgroundColor:[teal,violet,amber,rose],borderRadius:7,borderSkipped:false}]},options:{...o,plugins:{legend:{display:false}}}});
 compareChart=new Chart($("compareChart"),{type:"bar",data:{labels:["Elapsed time (ms)","Completed tasks"],datasets:[{label:"Fixed",data:[0,0],backgroundColor:violet,borderRadius:7,borderSkipped:false},{label:"Adaptive",data:[0,0],backgroundColor:mint,borderRadius:7,borderSkipped:false}]},options:o});
}
function toast(msg){const t=$("toast");t.textContent=msg;t.classList.add("show");setTimeout(()=>t.classList.remove("show"),3000)}
const pageNames={overview:"OVERVIEW",workload:"WORKLOAD GENERATOR",cpu:"CPU SCHEDULING",disk:"DISK SCHEDULING",memory:"MEMORY & BUFFERS",workers:"WORKER POOL",monitor:"SYSTEM MONITOR",reports:"REPORTS & EXPORTS"};
function showPage(name){if(!pageNames[name])return;document.querySelectorAll(".page").forEach(p=>p.classList.toggle("active",p.id==="page-"+name));document.querySelectorAll(".nav-link").forEach(b=>b.classList.toggle("active",b.dataset.page===name));$("pageCrumb").textContent=pageNames[name];history.replaceState(null,"","#"+name);setTimeout(()=>[overviewChart,monitorChart,resourceChart,cpuChart,diskChart,compareChart].forEach(c=>c&&c.resize()),80);}
document.querySelectorAll(".nav-link").forEach(b=>b.addEventListener("click",()=>showPage(b.dataset.page)));
document.querySelectorAll("[data-go]").forEach(b=>b.addEventListener("click",()=>showPage(b.dataset.go)));
function appendPoint(chart,label,values){chart.data.labels.push(label);chart.data.datasets.forEach((ds,i)=>ds.data.push(values[i]??0));if(chart.data.labels.length>45){chart.data.labels.shift();chart.data.datasets.forEach(ds=>ds.data.shift());}chart.update("none");}
function updateEngine(e){
 if(!e||!Object.keys(e).length)return;
 const q=Number(e.queue_length??0),w=Number(e.active_workers??0),p=Number(e.pending_io??0),m=Number(e.memory_allocated_kb??0);
 $("liveQueue").textContent=q;$("liveWorkers").textContent=w;$("livePendingIO").textContent=p;$("liveMemory").textContent=m+" KB";
 $("engineMonitorTag").textContent=e.running?"SIMULATION RUNNING":"LATEST ENGINE SNAPSHOT";
 const sample=Number(e.samples??-1);
 if(sample>=0 && sample!==lastEngineSample){
  lastEngineSample=sample;
  const label=new Date().toLocaleTimeString();
  appendPoint(resourceChart,label,[q,w,p,m]);
 }
}
function updateSystem(s,e){
 $("ovCpu").textContent=s.cpu_percent.toFixed(1)+"%";$("ovCpuBar").style.width=s.cpu_percent+"%";$("ovMem").textContent=s.memory_percent.toFixed(1)+"%";$("ovMemBar").style.width=s.memory_percent+"%";$("ovMemText").textContent=`${s.memory_used_mb} / ${s.memory_total_mb} MB used`;
 $("monCpu").textContent=s.cpu_percent.toFixed(1)+"%";$("monCpuBar").style.width=s.cpu_percent+"%";$("monMem").textContent=s.memory_percent.toFixed(1)+"%";$("monMemBar").style.width=s.memory_percent+"%";$("monMemDetail").textContent=`${s.memory_used_mb} / ${s.memory_total_mb} MB used`;$("monDisk").textContent=s.disk_percent.toFixed(1)+"%";$("monDiskBar").style.width=s.disk_percent+"%";$("monCores").textContent=s.cpu_count;
 const now=new Date().toLocaleTimeString();appendPoint(overviewChart,now,[s.cpu_percent,s.memory_percent,s.disk_percent]);appendPoint(monitorChart,now,[s.cpu_percent,s.memory_percent,s.disk_percent]);updateEngine(e);
}
async function refreshStatus(){try{const r=await fetch("/api/status");const d=await r.json();updateSystem(d.system,d.engine);$("sideStatus").textContent=d.simulation_running?"Simulation active · WSL 2":"Connected · WSL 2";}catch(e){$("sideStatus").textContent="Backend unavailable";}}
function rankLowerIsBetter(rows, fields){
 const normalized=rows.map(row=>fields.map(field=>{
  const values=rows.map(x=>Number(x[field]));const min=Math.min(...values),max=Math.max(...values);
  return max===min?0:(Number(row[field])-min)/(max-min);
 }));
 return rows.map((row,i)=>({row,score:normalized[i].reduce((a,b)=>a+b,0)/fields.length})).sort((a,b)=>a.score-b.score)[0];
}
function updateAlgorithmVerdicts(d){
 const cpu=rankLowerIsBetter(d.cpu_scheduling,["avg_wait","avg_turnaround","avg_response"]);
 $("cpuWinner").textContent=cpu.row.name;
 $("cpuWinnerReason").textContent=`Best balanced score for ${d.scenario} (${d.task_count} tasks), using average waiting, turnaround and response time. Score: ${(cpu.score*100).toFixed(1)} / 100 (lower is better).`;
 const disk=rankLowerIsBetter(d.disk_scheduling,["total_head_movement","average_seek","avg_waiting_time","avg_completion_time"]);
 $("diskWinner").textContent=disk.row.name;
 $("diskWinnerReason").textContent=`Best balanced score for ${d.scenario} (${d.task_count} tasks), using head movement, average seek, request wait and completion time. Score: ${(disk.score*100).toFixed(1)} / 100 (lower is better).`;
 $("cpuRunContext").textContent=`${d.scenario.toUpperCase()} · ${d.task_count} TASKS`;
 $("diskRunContext").textContent=`${d.scenario.toUpperCase()} · HEAD 53 · CYLINDERS 0–199`;
}
function fillResult(d){
 latestResult=d;updateAlgorithmVerdicts(d);$("ovTasks").textContent=d.worker_pool.completed_tasks;$("ovWorkers").textContent=d.worker_pool.workers_peak;$("ovAllocationLabel").textContent=d.allocation_mode==="fixed"?"Fixed worker pool (3)":"Adaptive worker pool (2–6)";
 $("cpuRows").innerHTML=d.cpu_scheduling.map(x=>`<tr><td>${x.name}</td><td>${x.avg_wait.toFixed(2)}</td><td>${x.avg_turnaround.toFixed(2)}</td><td>${x.avg_response.toFixed(2)}</td><td>${x.makespan.toFixed(2)}</td><td>${x.cpu_utilization.toFixed(2)}%</td></tr>`).join("");
 cpuChart.data.datasets[0].data=d.cpu_scheduling.map(x=>x.avg_wait);cpuChart.data.datasets[1].data=d.cpu_scheduling.map(x=>x.avg_turnaround);cpuChart.update();
 $("diskRows").innerHTML=d.disk_scheduling.map(x=>`<tr><td>${x.name}</td><td>${x.total_head_movement}</td><td>${x.average_seek.toFixed(2)}</td><td>${x.avg_waiting_time.toFixed(2)}</td><td>${x.avg_completion_time.toFixed(2)}</td><td>${x.order.slice(0,12).join(" → ")}${x.order.length>12?" …":""}</td></tr>`).join("");
 diskChart.data.datasets[0].data=d.disk_scheduling.map(x=>x.total_head_movement);diskChart.update();
 const m=d.memory,q=d.queue_metrics,a=d.adaptive_manager,p=d.worker_pool;
 $("memoryPressure").textContent=m.memory_pressure;$("memoryCapacity").textContent=m.capacity_kb+" KB";$("peakAllocated").textContent=m.peak_allocated_kb+" KB";$("freeCapacity").textContent=m.free_capacity_kb+" KB";$("largestTask").textContent=m.largest_task_kb+" KB";$("allocationRelease").textContent=`${m.total_requested_kb} / ${m.total_released_kb} KB`;$("allocationCounts").textContent=`${m.allocation_count} / ${m.release_count}`;
 $("queueCapacity").textContent=q.capacity;$("queuePeak").textContent=`${q.peak_length} / ${q.average_length.toFixed(1)}`;$("queueUtilization").textContent=q.utilization_percent.toFixed(1)+"%";$("queueWait").textContent=q.average_wait_ms.toFixed(2)+" ms";$("queueWaitingPeak").textContent=q.waiting_processes_peak??q.peak_length;$("producerBlocks").textContent=q.producer_block_events??0;$("droppedTasks").textContent=q.dropped_tasks??0;
 const peakMemoryPct=Math.max(0,Math.min(100,(m.peak_allocated_kb/m.capacity_kb)*100));$("gaugeRing").style.background=`radial-gradient(circle at center,#141F2E 56%,transparent 58%),conic-gradient(#5DE2DC 0 ${peakMemoryPct}%,rgba(120,185,232,.22) ${peakMemoryPct}% 100%)`;$("gaugeRing").setAttribute("aria-label",`Peak memory allocation ${peakMemoryPct.toFixed(1)} percent`);$("queueVisual").innerHTML=Array.from({length:q.capacity},(_,i)=>`<i class="queue-slot ${i<q.peak_length?"filled":""}"></i>`).join("");
 const c=d.comparison;$("memoryCompareRows").innerHTML=`<tr><td>Fixed</td><td>${c.fixed_peak_memory_kb} KB</td><td>${c.fixed_peak_queue} / 16</td><td>${c.fixed_average_queue_wait_ms.toFixed(2)} ms</td><td>${c.fixed_allocation_calls}</td></tr><tr><td>Adaptive</td><td>${c.adaptive_peak_memory_kb} KB</td><td>${c.adaptive_peak_queue} / 16</td><td>${c.adaptive_average_queue_wait_ms.toFixed(2)} ms</td><td>${c.adaptive_allocation_calls}</td></tr>`;compareChart.data.datasets[0].data=[c.fixed_elapsed_ms,c.fixed_completed];compareChart.data.datasets[1].data=[c.adaptive_elapsed_ms,c.adaptive_completed];compareChart.update();
 $("workerPeak").textContent=p.workers_peak;$("workerCompleted").textContent=p.completed_tasks;$("workerWaitingPeak").textContent=q.waiting_processes_peak??q.peak_length;$("workerElapsed").textContent=p.elapsed_ms.toFixed(2)+" ms";$("processedMemory").textContent=p.processed_memory_kb+" KB";$("workerAvgCpu").textContent=p.average_cpu_percent.toFixed(1)+"%";$("workerMaxCpu").textContent=p.max_cpu_percent.toFixed(1)+"%";$("workerPending").textContent=p.pending_io_peak;
 $("adaptivePolicy").textContent=a.policy;$("workerRange").textContent=a.min_workers+"–"+a.max_workers;$("adaptiveAvgCpu").textContent=a.average_cpu_percent.toFixed(1)+"%";$("adaptivePeaks").textContent=a.queue_peak+" / "+a.pending_io_peak;
 $("controlNote").textContent=`Completed ${p.completed_tasks} tasks; peak ${q.waiting_processes_peak??q.peak_length} processes waited in queue; dropped ${q.dropped_tasks??0}. Peak ${p.workers_peak} active workers; ${m.memory_pressure.toLowerCase()} memory pressure.`;
 $("lastUpdated").textContent="LAST RUN: "+d.run_timestamp;
 if(Array.isArray(d.timeline)){lastEngineSample=d.timeline.length;resourceChart.data.labels=[];resourceChart.data.datasets.forEach(ds=>ds.data=[]);d.timeline.forEach((t,i)=>appendPoint(resourceChart,String(i+1),[t.queue_length,t.active_workers,t.pending_io,t.memory_allocated_kb]));resourceChart.update();const last=d.timeline[d.timeline.length-1]||{};updateEngine({...last,running:false,samples:d.timeline.length,queue_peak:q.peak_length,workers_peak:p.workers_peak,pending_io_peak:p.pending_io_peak,memory_peak_kb:m.peak_allocated_kb});}
 toast("Workload simulation completed");
}
function selectScenario(value){$("scenario").value=value;document.querySelectorAll(".scenario-card[data-scenario]").forEach(card=>{const selected=card.dataset.scenario===value;card.classList.toggle("selected",selected);card.setAttribute("aria-pressed",String(selected));});}
document.querySelectorAll(".scenario-card[data-scenario]").forEach(card=>{
 card.setAttribute("aria-pressed",String(card.dataset.scenario===$("scenario").value));
 card.addEventListener("click",()=>selectScenario(card.dataset.scenario));
 card.addEventListener("keydown",e=>{if(e.key==="Enter"||e.key===" "){e.preventDefault();selectScenario(card.dataset.scenario);}});
});
$("scenario").addEventListener("change",e=>selectScenario(e.target.value));
async function runSimulation(){const b=$("runBtn");b.disabled=true;b.textContent="EXECUTING WORKLOAD…";try{const r=await fetch("/api/run",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({tasks:Number($("taskCount").value),scenario:$("scenario").value,allocation:allocationMode})});const d=await r.json();if(!r.ok)throw new Error(d.error||"Simulation failed");fillResult(d);showPage("overview");await generateReport(false);}catch(e){toast(e.message);console.error(e);}finally{b.disabled=false;b.textContent="▶   GENERATE & RUN WORKLOAD";}}
document.querySelectorAll(".segment").forEach(b=>b.addEventListener("click",()=>{document.querySelectorAll(".segment").forEach(x=>x.classList.remove("active"));b.classList.add("active");allocationMode=b.dataset.mode;}));
$("taskCount").addEventListener("input",e=>$("taskLabel").textContent=e.target.value);
async function generateReport(showMessage=true){try{const r=await fetch("/api/report");const d=await r.json();if(!r.ok)throw new Error(d.error||"Run a simulation first.");$("reportFiles").innerHTML=`<div class="report-file"><span class="quick-icon">▤</span><div><b>${d.json_file}</b><small>Structured JSON experiment data</small></div><a href="/api/reports/${d.json_file}" download>DOWNLOAD ↗</a></div><div class="report-file"><span class="quick-icon">▤</span><div><b>${d.text_file}</b><small>Readable text performance summary</small></div><a href="/api/reports/${d.text_file}" download>DOWNLOAD ↗</a></div>`;if(showMessage)toast("Performance reports generated");}catch(e){if(showMessage)toast(e.message);else console.error(e);}}
$("runBtn").addEventListener("click",runSimulation);$("reportBtn").addEventListener("click",generateReport);
initCharts();refreshStatus();setInterval(refreshStatus,200);
const initial=location.hash.replace("#","");if(pageNames[initial])showPage(initial);




