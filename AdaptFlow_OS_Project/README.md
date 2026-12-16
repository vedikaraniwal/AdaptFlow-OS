# AdaptFlow_OS_Project
## Adaptive Workload Processing and Resource Management System

A Linux/Ubuntu WSL 2 Operating Systems Lab project using a C++17 engine, POSIX pthreads, mutexes, semaphores, a Flask API, and a multi-page dashboard.

## Synopsis modules and implementation

1. **Workload Generator** — normal, burst, and heavy profiles; tasks have arrival time, CPU burst, priority, memory request, and disk I/O cylinder.
2. **Task Queue** — bounded producer-consumer queue with capacity 16; tracks peak/average depth, utilization, and enqueue-to-dequeue waiting time.
3. **Worker Pool** — six POSIX pthreads are created; an active-worker target is controlled between 2 and 6 in adaptive mode. Fixed mode uses three active workers.
4. **Synchronization** — queue access is protected by a pthread mutex; POSIX semaphores track empty and full queue slots. A condition variable gates worker activation.
5. **CPU Scheduling** — FCFS, Round Robin (quantum 4), and non-preemptive Priority; reports average waiting, turnaround, response time, makespan, and calculated CPU busy-time utilization.
6. **Adaptive Resource Manager** — samples host CPU utilization from `/proc/stat`, queue depth, and pending I/O count. It increases the active-worker target when backlog is high and CPU headroom is available, and reduces it when CPU pressure rises or demand is low.
7. **Memory & Buffer Manager** — a 2048 KB simulated task-memory budget; each task reserves memory before entering the queue and releases it after processing. Reports current/peak allocation, free capacity, total allocation/release, allocation/release counts, and memory pressure. The queue separately enforces its 16-task bound.
8. **Disk Scheduling** — FCFS, SSTF, SCAN, and C-SCAN; reports total head movement, average seek distance, average request waiting time, average completion time, and request service order.
9. **Performance Monitoring** — samples host CPU and engine queue depth, active-worker target, pending I/O and allocated task memory during adaptive execution; stores a bounded timeline and writes a live telemetry JSON file for the Flask dashboard.
10. **Benchmarking and reports** — fixed-vs-adaptive elapsed-time and completion comparison; downloadable JSON and TXT reports include CPU, disk, memory, queue, adaptive-manager, worker-pool, and host snapshot metrics.

## Requirements

- Windows with WSL 2 Ubuntu
- VS Code with the WSL extension (open the project inside the Ubuntu filesystem)
- g++, CMake, Python 3, venv/pip
- A modern browser

Install build tools if needed:

```bash
sudo apt update
sudo apt install build-essential cmake python3 python3-venv python3-pip -y
```

## Build

From `/home/vedika/AdaptFlow_OS_Project`:

```bash
cmake -S . -B build
cmake --build build -j
```

Direct engine test:

```bash
./build/adaptflow_engine --tasks 24 --scenario normal --allocation adaptive
```

Try a high-pressure scenario:

```bash
./build/adaptflow_engine --tasks 120 --scenario heavy --allocation adaptive
```

The engine prints one JSON result object. For live telemetry file output, pass a telemetry path:

```bash
./build/adaptflow_engine --tasks 60 --scenario burst --allocation adaptive --telemetry logs/active_telemetry.json
```

## Start the dashboard

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python backend/app.py
```

Open `http://127.0.0.1:5000` in Windows Chrome/Edge. Keep the Flask terminal running.

## Run again later

Terminal 1:

```bash
cd ~/AdaptFlow_OS_Project
cmake --build build -j
```

Terminal 2:

```bash
cd ~/AdaptFlow_OS_Project
source .venv/bin/activate
python backend/app.py
```

## Dashboard workflow

1. Open **Workload Generator**.
2. Choose Normal, Burst, or Heavy and set 4–120 tasks.
3. Choose Adaptive or Fixed allocation.
4. Run the workload.
5. Review CPU scheduling, disk scheduling, memory/buffer accounting, worker pool and live monitoring pages.
6. Generate JSON and TXT performance reports.

## Interpretation and academic limitations

- The adaptive controller samples the WSL/Linux host CPU load from `/proc/stat`, plus in-engine queue depth and pending I/O count. The host CPU percentage is system-wide, not process-only.
- Memory management is an explicit **simulated task-memory budget** (2048 KB), not a replacement for Linux virtual memory or a custom kernel allocator. Each generated task reserves its declared amount before queue insertion and releases it when processing completes.
- The task queue is a real bounded in-process producer/consumer queue synchronized with pthread mutexes and POSIX semaphores.
- CPU scheduling and disk scheduling are educational simulations over generated task/request metadata. They do not replace the Linux kernel scheduler or control a physical disk head.
- Disk request waiting/completion metrics use generated task arrival times and seek-distance-based service time. Treat them as simulation metrics.
- Fixed/adaptive timings are measured wall-clock values and can vary with host load; repeat experiments and compare multiple runs for a stronger evaluation.
- The monitor timeline is sampled during adaptive engine execution; host CPU/memory/disk snapshots on the dashboard are sampled separately by `psutil`.

