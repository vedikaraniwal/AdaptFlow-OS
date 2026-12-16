#include <algorithm>
#include <atomic>
#include <chrono>
#include <cerrno>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <numeric>
#include <queue>
#include <random>
#include <semaphore.h>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <pthread.h>
#include <unistd.h>

using Clock = std::chrono::steady_clock;
static double msSince(Clock::time_point t){ return std::chrono::duration<double,std::milli>(Clock::now()-t).count(); }

struct Task { int id{}, arrival{}, burst{}, priority{}, memory{}, io{}; Clock::time_point enqueuedAt{}; };
struct CpuResult { std::string name; double wait{},turn{},response{},makespan{},cpuUtil{}; };

static std::vector<Task> makeTasks(int n,const std::string& scenario){
    std::mt19937 rng(42);
    int blo=2,bhi=12,mlo=8,mhi=96,gap=2;
    if(scenario=="burst"){blo=5;bhi=24;gap=0;}
    if(scenario=="heavy"||scenario=="congestion"){blo=12;bhi=30;mlo=64;mhi=256;gap=0;}
    std::uniform_int_distribution<int> bd(blo,bhi),md(mlo,mhi),pd(1,5),iod(0,199);
    std::vector<Task> v; int arrival=0;
    for(int i=0;i<n;++i){if(gap)arrival+=(i%3==0?gap:1);v.push_back({i+1,arrival,bd(rng),pd(rng),md(rng),iod(rng)});}
    return v;
}
static CpuResult metrics(const std::string& name,const std::vector<Task>& tasks,const std::vector<double>& first,const std::vector<double>& finish,double end){
    CpuResult r;r.name=name;r.makespan=end;
    for(size_t i=0;i<tasks.size();++i){double turn=finish[i]-tasks[i].arrival;r.wait+=turn-tasks[i].burst;r.turn+=turn;r.response+=first[i]-tasks[i].arrival;}
    if(!tasks.empty()){r.wait/=tasks.size();r.turn/=tasks.size();r.response/=tasks.size();}
    r.cpuUtil=end>0?100.0*std::accumulate(tasks.begin(),tasks.end(),0.0,[](double a,const Task&t){return a+t.burst;})/end:0;
    return r;
}
static std::vector<CpuResult> cpuScheduling(const std::vector<Task>& v){
    std::vector<CpuResult> out;size_t n=v.size();
    {auto a=v;std::stable_sort(a.begin(),a.end(),[](auto&x,auto&y){return x.arrival<y.arrival;});std::vector<double> f(n),e(n);double t=0;for(auto&x:a){t=std::max(t,(double)x.arrival);f[x.id-1]=t;t+=x.burst;e[x.id-1]=t;}out.push_back(metrics("FCFS",v,f,e,t));}
    {std::vector<int> rem(n);std::vector<double> f(n,-1),e(n);for(size_t i=0;i<n;++i)rem[i]=v[i].burst;std::queue<int>q;std::vector<bool> added(n);double t=0;int done=0;const int quantum=4;
      while(done<(int)n){for(size_t i=0;i<n;++i)if(!added[i]&&v[i].arrival<=t){q.push(i);added[i]=true;}if(q.empty()){t+=1;continue;}int i=q.front();q.pop();if(f[i]<0)f[i]=t;int run=std::min(quantum,rem[i]);rem[i]-=run;t+=run;for(size_t j=0;j<n;++j)if(!added[j]&&v[j].arrival<=t){q.push(j);added[j]=true;}if(rem[i])q.push(i);else{e[i]=t;++done;}}
      out.push_back(metrics("Round Robin (q=4)",v,f,e,t));}
    {std::vector<bool>d(n);std::vector<double>f(n),e(n);double t=0;int done=0;while(done<(int)n){int b=-1;for(size_t i=0;i<n;++i)if(!d[i]&&v[i].arrival<=t&&(b<0||v[i].priority<v[b].priority||(v[i].priority==v[b].priority&&v[i].arrival<v[b].arrival)))b=i;if(b<0){t+=1;continue;}f[b]=t;t+=v[b].burst;e[b]=t;d[b]=true;++done;}out.push_back(metrics("Priority (non-preemptive)",v,f,e,t));}
    return out;
}

struct DiskResult{std::string name;int movement{};double avgSeek{},avgWait{},avgCompletion{};std::vector<int> order;};
struct DiskEvent{int requestIndex{-1};int cylinder{};};
static DiskResult evaluateDisk(const std::string& name,const std::vector<Task>& tasks,const std::vector<DiskEvent>& path,int head){
    DiskResult r;r.name=name;int cur=head;double now=0;std::vector<double> waits,completions,seeks;
    for(const auto&e:path){int dist=std::abs(cur-e.cylinder);r.movement+=dist;cur=e.cylinder;if(e.requestIndex>=0){const auto&t=tasks[e.requestIndex];double start=std::max(now,(double)t.arrival);double wait=start-t.arrival;double finish=start+dist;waits.push_back(wait);completions.push_back(finish-t.arrival);seeks.push_back(dist);now=finish;r.order.push_back(e.cylinder);}else{now+=dist;}}
    auto avg=[](const std::vector<double>&x){return x.empty()?0.0:std::accumulate(x.begin(),x.end(),0.0)/x.size();};
    r.avgSeek=avg(seeks);r.avgWait=avg(waits);r.avgCompletion=avg(completions);return r;
}
static std::vector<DiskResult> diskScheduling(const std::vector<Task>& tasks,int head=53,int maxCylinder=199){
    std::vector<DiskResult> out;std::vector<int> idx(tasks.size());std::iota(idx.begin(),idx.end(),0);
    {std::vector<DiskEvent>p;for(int i:idx)p.push_back({i,tasks[i].io});out.push_back(evaluateDisk("FCFS",tasks,p,head));}
    {auto pending=idx;std::vector<DiskEvent>p;int cur=head;while(!pending.empty()){auto it=std::min_element(pending.begin(),pending.end(),[&](int a,int b){int da=std::abs(tasks[a].io-cur),db=std::abs(tasks[b].io-cur);return da==db?tasks[a].id<tasks[b].id:da<db;});int i=*it;p.push_back({i,tasks[i].io});cur=tasks[i].io;pending.erase(it);}out.push_back(evaluateDisk("SSTF",tasks,p,head));}
    // SCAN travels to the upper cylinder boundary before reversing, even when
    // no request happens to be below the initial head position.
    {auto sorted=idx;std::sort(sorted.begin(),sorted.end(),[&](int a,int b){return tasks[a].io<tasks[b].io;});std::vector<DiskEvent>p;for(int i:sorted)if(tasks[i].io>=head)p.push_back({i,tasks[i].io});p.push_back({-1,maxCylinder});for(auto it=sorted.rbegin();it!=sorted.rend();++it)if(tasks[*it].io<head)p.push_back({*it,tasks[*it].io});out.push_back(evaluateDisk("SCAN",tasks,p,head));}
    // C-SCAN always reaches the upper boundary, wraps to cylinder zero, then
    // services lower requests in ascending order (one-direction sweep).
    {auto sorted=idx;std::sort(sorted.begin(),sorted.end(),[&](int a,int b){return tasks[a].io<tasks[b].io;});std::vector<DiskEvent>p;for(int i:sorted)if(tasks[i].io>=head)p.push_back({i,tasks[i].io});p.push_back({-1,maxCylinder});p.push_back({-1,0});for(int i:sorted)if(tasks[i].io<head)p.push_back({i,tasks[i].io});out.push_back(evaluateDisk("C-SCAN",tasks,p,head));}
    return out;
}

struct CpuTicks{unsigned long long idle{},total{};};
static CpuTicks readCpuTicks(){std::ifstream f("/proc/stat");std::string cpu;CpuTicks x;unsigned long long u=0,n=0,s=0,id=0,iw=0,irq=0,soft=0,steal=0;if(f>>cpu>>u>>n>>s>>id>>iw>>irq>>soft>>steal){x.idle=id+iw;x.total=u+n+s+id+iw+irq+soft+steal;}return x;}
static double cpuPercent(CpuTicks&a,CpuTicks&b){auto dt=b.total-a.total,di=b.idle-a.idle;return dt?std::clamp(100.0*(dt-di)/dt,0.0,100.0):0.0;}

class MemoryManager{
    const long long capacity_;mutable std::mutex m_;std::condition_variable cv_;long long used_{},peak_{},totalAllocated_{},totalReleased_{};int allocations_{},releases_{};
public:
    explicit MemoryManager(long long cap):capacity_(cap){}
    void acquire(int kb){std::unique_lock<std::mutex>l(m_);cv_.wait(l,[&]{return used_+kb<=capacity_;});used_+=kb;peak_=std::max(peak_,used_);totalAllocated_+=kb;++allocations_;}
    void release(int kb){{std::lock_guard<std::mutex>l(m_);used_-=kb;totalReleased_+=kb;++releases_;}cv_.notify_all();}
    long long used()const{std::lock_guard<std::mutex>l(m_);return used_;}
    long long peak()const{std::lock_guard<std::mutex>l(m_);return peak_;}
    long long capacity()const{return capacity_;}
    long long allocated()const{std::lock_guard<std::mutex>l(m_);return totalAllocated_;}
    long long released()const{std::lock_guard<std::mutex>l(m_);return totalReleased_;}
    int allocations()const{std::lock_guard<std::mutex>l(m_);return allocations_;}
    int releases()const{std::lock_guard<std::mutex>l(m_);return releases_;}
};

class BoundedQueue{
    std::queue<Task>q_;size_t cap_;pthread_mutex_t mutex_{};sem_t empty_{},full_{};std::atomic<int>peak_{0};std::atomic<int>producerBlocks_{0};std::atomic<long long>producerBlockedUs_{0};
public:
    explicit BoundedQueue(size_t c):cap_(c){pthread_mutex_init(&mutex_,nullptr);sem_init(&empty_,0,c);sem_init(&full_,0,0);}
    ~BoundedQueue(){pthread_mutex_destroy(&mutex_);sem_destroy(&empty_);sem_destroy(&full_);}
    void push(const Task&t){auto waitStart=Clock::now();int rc;do{rc=sem_wait(&empty_);}while(rc==-1&&errno==EINTR);auto waited=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-waitStart).count();if(waited>250){producerBlocks_.fetch_add(1);producerBlockedUs_.fetch_add(waited);}pthread_mutex_lock(&mutex_);q_.push(t);int n=(int)q_.size();int old=peak_.load();while(n>old&&!peak_.compare_exchange_weak(old,n)){}pthread_mutex_unlock(&mutex_);sem_post(&full_);}
    Task pop(){while(sem_wait(&full_)==-1&&errno==EINTR){}pthread_mutex_lock(&mutex_);Task t=q_.front();q_.pop();pthread_mutex_unlock(&mutex_);sem_post(&empty_);return t;}
    int size(){pthread_mutex_lock(&mutex_);int n=(int)q_.size();pthread_mutex_unlock(&mutex_);return n;}
    int peak()const{return peak_.load();}int capacity()const{return (int)cap_;}int producerBlocks()const{return producerBlocks_.load();}long long producerBlockedUs()const{return producerBlockedUs_.load();}
};

struct Telemetry{double cpu{},avgCpu{},maxCpu{};int queue{},queuePeak{},active{},pendingIO{},pendingPeak{};long long memoryUsed{},memoryPeak{};double queueAvg{};long long samples{};};
struct PoolResult{int workersPeak{},completed{},queueCapacity{16},queuePeak{},pendingPeak{},producerBlocks{};long long producerBlockedUs{};double elapsedMs{},avgCpu{},maxCpu{},avgQueue{},avgQueueWait{};long long memoryProcessed{},memoryPeak{},memoryCapacity{},memoryAllocated{},memoryReleased{};int allocationCount{},releaseCount{};std::vector<Telemetry> timeline;};
struct WorkerContext{BoundedQueue*q{};MemoryManager*mem{};std::atomic<int>*active{};std::atomic<int>*completed{};std::atomic<long long>*processed{};std::atomic<int>*pendingIO{};std::atomic<long long>*queueWaitMicros{};std::mutex*activeMutex{};std::condition_variable*activeCv{};std::atomic<bool>*stopping{};int id{};};
static void* workerMain(void*raw){auto*c=(WorkerContext*)raw;while(true){{std::unique_lock<std::mutex>l(*c->activeMutex);c->activeCv->wait(l,[&]{return c->id<c->active->load()||c->stopping->load();});}Task t=c->q->pop();if(t.id<0)break;c->queueWaitMicros->fetch_add((long long)(msSince(t.enqueuedAt)*1000.0));usleep((useconds_t)(2000*std::min(t.burst,15)));c->processed->fetch_add(t.memory);c->mem->release(t.memory);c->pendingIO->fetch_sub(1);c->completed->fetch_add(1);}return nullptr;}

static void writeTelemetry(const std::string&path,const Telemetry&t){if(path.empty())return;std::string tmp=path+".tmp";std::ofstream f(tmp);if(!f)return;f<<std::fixed<<std::setprecision(2)<<"{\"cpu_percent\":"<<t.cpu<<",\"avg_cpu_percent\":"<<t.avgCpu<<",\"max_cpu_percent\":"<<t.maxCpu<<",\"queue_length\":"<<t.queue<<",\"queue_peak\":"<<t.queuePeak<<",\"queue_average\":"<<t.queueAvg<<",\"active_workers\":"<<t.active<<",\"pending_io\":"<<t.pendingIO<<",\"pending_io_peak\":"<<t.pendingPeak<<",\"memory_allocated_kb\":"<<t.memoryUsed<<",\"memory_peak_kb\":"<<t.memoryPeak<<",\"samples\":"<<t.samples<<"}";f.close();std::rename(tmp.c_str(),path.c_str());}
static PoolResult runPool(const std::vector<Task>&tasks,bool adaptive,int fixedWorkers,const std::string&telemetryPath){
    BoundedQueue q(16);MemoryManager mem(2048);std::atomic<int>active(adaptive?2:fixedWorkers),completed(0),pending(0);std::atomic<long long>processed(0);std::atomic<long long>queueWaitMicros(0);std::atomic<bool>stopping(false);
    std::mutex activeMutex;std::condition_variable activeCv;constexpr int maxWorkers=6;pthread_t th[maxWorkers];WorkerContext ctx[maxWorkers];
    for(int i=0;i<maxWorkers;++i){ctx[i]={&q,&mem,&active,&completed,&processed,&pending,&queueWaitMicros,&activeMutex,&activeCv,&stopping,i};pthread_create(&th[i],nullptr,workerMain,&ctx[i]);}
    std::atomic<bool>monitorStop(false);std::mutex timelineMutex;std::vector<Telemetry> timeline;std::atomic<int>pendingPeak(0);std::atomic<int>workersPeak(active.load());std::atomic<long long>cpuSumX100(0),queueSumX100(0);std::atomic<double>cpuMax(0);std::atomic<long long>samples(0);
    std::thread monitor([&](){CpuTicks prev=readCpuTicks();while(!monitorStop.load()){
        CpuTicks now=readCpuTicks();double cpu=cpuPercent(prev,now);prev=now;
        int qlen=q.size(),pio=pending.load();int old=pendingPeak.load();while(pio>old&&!pendingPeak.compare_exchange_weak(old,pio)){}
        cpuSumX100.fetch_add((long long)std::llround(cpu*100.0));double cm=cpuMax.load();while(cpu>cm&&!cpuMax.compare_exchange_weak(cm,cpu)){}queueSumX100.fetch_add((long long)qlen*100);samples.fetch_add(1);
        if(adaptive){int desired=2;
          if(cpu<82.0&&(qlen>=7||pio>=8))desired=6;
          else if(cpu<88.0&&(qlen>=3||pio>=3))desired=4;
          else if(cpu>=88.0)desired=2;
          int before=active.exchange(desired);if(before!=desired)activeCv.notify_all();
          int pk=workersPeak.load();while(desired>pk&&!workersPeak.compare_exchange_weak(pk,desired)){}
        }
        Telemetry t;t.cpu=cpu;t.avgCpu=(cpuSumX100.load()/100.0)/std::max(1LL,samples.load());t.maxCpu=cpuMax.load();t.queue=qlen;t.queuePeak=q.peak();t.active=active.load();t.pendingIO=pio;t.pendingPeak=pendingPeak.load();t.memoryUsed=mem.used();t.memoryPeak=mem.peak();t.queueAvg=(queueSumX100.load()/100.0)/std::max(1LL,samples.load());t.samples=samples.load();
        {std::lock_guard<std::mutex>l(timelineMutex);if(timeline.size()<250)timeline.push_back(t);else{timeline.erase(timeline.begin());timeline.push_back(t);}}
        writeTelemetry(telemetryPath,t);std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }});
    auto begin=Clock::now();
    for(auto t:tasks){mem.acquire(t.memory);t.enqueuedAt=Clock::now();pending.fetch_add(1);q.push(t);}
    while(completed.load()<(int)tasks.size())std::this_thread::sleep_for(std::chrono::milliseconds(2));
    // Let the controller observe the drained queue and scale the active target back down.
    if(adaptive) std::this_thread::sleep_for(std::chrono::milliseconds(70));
    monitorStop.store(true);monitor.join();
    // Explicit drained-state sample keeps the graph endpoint and current snapshot aligned.
    Telemetry finalSample;finalSample.cpu=0;finalSample.avgCpu=(cpuSumX100.load()/100.0)/std::max(1LL,samples.load());finalSample.maxCpu=cpuMax.load();finalSample.queue=q.size();finalSample.queuePeak=q.peak();finalSample.active=active.load();finalSample.pendingIO=pending.load();finalSample.pendingPeak=pendingPeak.load();finalSample.memoryUsed=mem.used();finalSample.memoryPeak=mem.peak();finalSample.queueAvg=(queueSumX100.load()/100.0)/std::max(1LL,samples.load());finalSample.samples=samples.load()+1;
    {std::lock_guard<std::mutex>l(timelineMutex);timeline.push_back(finalSample);}
    writeTelemetry(telemetryPath,finalSample);
    stopping.store(true);active.store(maxWorkers);activeCv.notify_all();for(int i=0;i<maxWorkers;++i)q.push(Task{-1});
    for(auto&t:th){pthread_join(t,nullptr);} double elapsed=msSince(begin);
    PoolResult r;r.workersPeak=workersPeak.load();r.completed=completed.load();r.queuePeak=q.peak();r.pendingPeak=pendingPeak.load();r.elapsedMs=elapsed;r.memoryProcessed=processed.load();r.memoryPeak=mem.peak();r.memoryCapacity=mem.capacity();r.memoryAllocated=mem.allocated();r.memoryReleased=mem.released();r.allocationCount=mem.allocations();r.releaseCount=mem.releases();r.avgCpu=(cpuSumX100.load()/100.0)/std::max(1LL,samples.load());r.maxCpu=cpuMax.load();r.avgQueue=(queueSumX100.load()/100.0)/std::max(1LL,samples.load());r.avgQueueWait=tasks.empty()?0:(queueWaitMicros.load()/1000.0)/tasks.size();r.queueCapacity=16;r.producerBlocks=q.producerBlocks();r.producerBlockedUs=q.producerBlockedUs();
    {std::lock_guard<std::mutex>l(timelineMutex);r.timeline=timeline;}return r;
}
static void printCpu(const std::vector<CpuResult>&v){std::cout<<"[";for(size_t i=0;i<v.size();++i){if(i)std::cout<<",";auto&x=v[i];std::cout<<"{\"name\":\""<<x.name<<"\",\"avg_wait\":"<<x.wait<<",\"avg_turnaround\":"<<x.turn<<",\"avg_response\":"<<x.response<<",\"makespan\":"<<x.makespan<<",\"cpu_utilization\":"<<x.cpuUtil<<"}";}std::cout<<"]";}
static void printDisk(const std::vector<DiskResult>&v){std::cout<<"[";for(size_t i=0;i<v.size();++i){if(i)std::cout<<",";auto&x=v[i];std::cout<<"{\"name\":\""<<x.name<<"\",\"total_head_movement\":"<<x.movement<<",\"average_seek\":"<<x.avgSeek<<",\"avg_waiting_time\":"<<x.avgWait<<",\"avg_completion_time\":"<<x.avgCompletion<<",\"order\":[";for(size_t j=0;j<x.order.size();++j){if(j)std::cout<<",";std::cout<<x.order[j];}std::cout<<"]}";}std::cout<<"]";}
static void printTimeline(const std::vector<Telemetry>&v){std::cout<<"[";for(size_t i=0;i<v.size();++i){if(i)std::cout<<",";auto&t=v[i];std::cout<<"{\"cpu_percent\":"<<t.cpu<<",\"queue_length\":"<<t.queue<<",\"active_workers\":"<<t.active<<",\"pending_io\":"<<t.pendingIO<<",\"memory_allocated_kb\":"<<t.memoryUsed<<"}";}std::cout<<"]";}
int main(int argc,char**argv){
    int n=24;std::string scenario="normal",telemetryPath;bool adaptive=true;
    for(int i=1;i<argc;++i){std::string a=argv[i];if(a=="--tasks"&&i+1<argc)n=std::clamp(std::atoi(argv[++i]),4,120);else if(a=="--scenario"&&i+1<argc)scenario=argv[++i];else if(a=="--allocation"&&i+1<argc)adaptive=std::string(argv[++i])=="adaptive";else if(a=="--telemetry"&&i+1<argc)telemetryPath=argv[++i];}
    auto tasks=makeTasks(n,scenario);auto cpu=cpuScheduling(tasks);auto disk=diskScheduling(tasks);
    auto fixed=runPool(tasks,false,3,adaptive?"":telemetryPath);auto adapt=runPool(tasks,true,3,adaptive?telemetryPath:"");const PoolResult&chosen=adaptive?adapt:fixed;
    std::cout<<std::fixed<<std::setprecision(2);
    std::cout<<"{\"project\":\"AdaptFlow_OS_Project\",\"scenario\":\""<<scenario<<"\",\"task_count\":"<<n<<",\"queue_capacity\":16,\"queue_peak\":"<<chosen.queuePeak
    <<",\"memory\":{\"capacity_kb\":"<<chosen.memoryCapacity<<",\"total_requested_kb\":"<<chosen.memoryAllocated<<",\"total_released_kb\":"<<chosen.memoryReleased<<",\"current_allocated_kb\":0,\"peak_allocated_kb\":"<<chosen.memoryPeak<<",\"free_capacity_kb\":"<<(chosen.memoryCapacity-0)<<",\"largest_task_kb\":"<<([&](){int m=0;for(auto&t:tasks)m=std::max(m,t.memory);return m;})()<<",\"allocation_count\":"<<chosen.allocationCount<<",\"release_count\":"<<chosen.releaseCount<<",\"memory_pressure\":\""<<(chosen.memoryPeak>1536?"High":chosen.memoryPeak>768?"Moderate":"Low")<<"\"}"
    <<",\"queue_metrics\":{\"capacity\":16,\"peak_length\":"<<chosen.queuePeak<<",\"average_length\":"<<chosen.avgQueue<<",\"average_wait_ms\":"<<chosen.avgQueueWait<<",\"utilization_percent\":"<<(100.0*chosen.queuePeak/16.0)<<",\"waiting_processes_peak\":"<<chosen.queuePeak<<",\"producer_block_events\":"<<chosen.producerBlocks<<",\"producer_blocked_ms\":"<<(chosen.producerBlockedUs/1000.0)<<",\"dropped_tasks\":0}"
    <<",\"worker_pool\":{\"completed_tasks\":"<<chosen.completed<<",\"workers_peak\":"<<chosen.workersPeak<<",\"queue_capacity\":"<<chosen.queueCapacity<<",\"elapsed_ms\":"<<chosen.elapsedMs<<",\"processed_memory_kb\":"<<chosen.memoryProcessed<<",\"average_cpu_percent\":"<<chosen.avgCpu<<",\"max_cpu_percent\":"<<chosen.maxCpu<<",\"pending_io_peak\":"<<chosen.pendingPeak<<"}"
    <<",\"adaptive_manager\":{\"policy\":\"queue + host CPU + pending I/O\",\"min_workers\":2,\"max_workers\":6,\"fixed_workers\":3,\"adaptive_workers_peak\":"<<adapt.workersPeak<<",\"average_cpu_percent\":"<<adapt.avgCpu<<",\"max_cpu_percent\":"<<adapt.maxCpu<<",\"queue_peak\":"<<adapt.queuePeak<<",\"pending_io_peak\":"<<adapt.pendingPeak<<"}"
    <<",\"comparison\":{\"fixed_workers\":"<<fixed.workersPeak<<",\"adaptive_workers_peak\":"<<adapt.workersPeak<<",\"fixed_elapsed_ms\":"<<fixed.elapsedMs<<",\"adaptive_elapsed_ms\":"<<adapt.elapsedMs<<",\"fixed_completed\":"<<fixed.completed<<",\"adaptive_completed\":"<<adapt.completed<<",\"fixed_peak_memory_kb\":"<<fixed.memoryPeak<<",\"adaptive_peak_memory_kb\":"<<adapt.memoryPeak<<",\"fixed_peak_queue\":"<<fixed.queuePeak<<",\"adaptive_peak_queue\":"<<adapt.queuePeak<<",\"fixed_average_queue_wait_ms\":"<<fixed.avgQueueWait<<",\"adaptive_average_queue_wait_ms\":"<<adapt.avgQueueWait<<",\"fixed_allocation_calls\":"<<fixed.allocationCount<<",\"adaptive_allocation_calls\":"<<adapt.allocationCount<<"}"
    <<",\"cpu_scheduling\":";printCpu(cpu);std::cout<<",\"disk_scheduling\":";printDisk(disk);std::cout<<",\"monitoring\":{\"samples\":"<<chosen.timeline.size()<<",\"average_cpu_percent\":"<<chosen.avgCpu<<",\"max_cpu_percent\":"<<chosen.maxCpu<<",\"average_queue_length\":"<<chosen.avgQueue<<",\"peak_queue_length\":"<<chosen.queuePeak<<",\"peak_pending_io\":"<<chosen.pendingPeak<<"},\"timeline\":";printTimeline(chosen.timeline);
    std::cout<<",\"disk_head_start\":53,\"disk_cylinder_max\":199,\"allocation_mode\":\""<<(adaptive?"adaptive":"fixed")<<"\"}";return 0;
}




