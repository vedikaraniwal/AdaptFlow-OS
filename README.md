# AdaptFlow — Adaptive Workload Processing and Resource Management System

An Operating Systems Lab Project built using **C++17, POSIX Threads, Python Flask, and Linux system interfaces**.

AdaptFlow is a workload processing and resource management system that demonstrates core Operating System concepts through task generation, process synchronization, CPU and disk scheduling, memory management, and adaptive resource allocation.

## Key Features

### 1. Workload Generator
- Generates Normal, Burst, and Heavy workload profiles.
- Creates tasks with arrival time, CPU burst, priority, memory requirements, and disk I/O requests.
- Uses reproducible pseudo-random task generation.

### 2. Task Queue Management
- Implements a bounded Producer-Consumer queue.
- Supports a maximum queue capacity of 16 tasks.
- Tracks queue length, utilization, and waiting time.

### 3. Multithreading and Synchronization
- Uses six POSIX worker threads.
- Implements mutex locks, POSIX semaphores, and condition variables.
- Controls worker activation based on the selected allocation mode.

### 4. CPU Scheduling Algorithms
Implements and compares:
- First Come First Serve (FCFS)
- Round Robin (Time Quantum = 4)
- Non-Preemptive Priority Scheduling

Metrics: Waiting Time, Turnaround Time, Response Time, Makespan, and CPU Utilization.

### 5. Disk Scheduling Algorithms
Implements:
- FCFS
- SSTF (Shortest Seek Time First)
- SCAN
- C-SCAN

Metrics: Total Head Movement, Average Seek Distance, Average Waiting Time, Completion Time, and Service Order.

### 6. Memory and Buffer Management
- Simulates a 2048 KB memory budget.
- Reserves memory before task insertion.
- Releases memory after task completion.
- Tracks current allocation, peak usage, free capacity, and memory pressure.

### 7. Adaptive Resource Manager
- Monitors host CPU utilization using `/proc/stat`.
- Tracks queue depth and pending I/O.
- Dynamically adjusts the active worker target between 2 and 6.
- Compares Fixed and Adaptive resource allocation.

### 8. Performance Dashboard and Reports
- Multi-page Flask-based dashboard.
- Live workload and resource monitoring.
- Performance comparison between Fixed and Adaptive modes.
- JSON and TXT performance reports.

## Technology Stack

| Component | Technology |
|---|---|
| Core Engine | C++17 |
| Operating System | Linux / Ubuntu WSL 2 |
| Multithreading | POSIX pthreads |
| Synchronization | Mutex, Semaphores, Condition Variables |
| Backend | Python, Flask |
| Frontend | HTML, CSS, JavaScript |
| Build System | CMake |
| Monitoring | Linux `/proc/stat`, psutil |
| Reports | JSON, TXT |

## Project Architecture

```text
Workload Generator
        |
        v
Memory & Buffer Manager
        |
        v
Bounded Task Queue
        |
        v
POSIX Worker Pool
        |
   +----+----+
   |         |
   v         v
CPU       Disk
Scheduling Scheduling
   |         |
   +----+----+
        |
        v
Performance Monitoring
        |
        v
Flask Dashboard
        |
        v
Reports & Analytics
```

## Fixed vs Adaptive Allocation

| Feature | Fixed Mode | Adaptive Mode |
|---|---|---|
| Worker Target | 3 | 2–6 |
| Allocation | Constant | Dynamic |
| Load Monitoring | No dynamic adjustment | CPU, queue and pending I/O |
| Resource Response | Static | Workload-dependent |

## Installation and Setup

### Prerequisites
- Windows with WSL 2 Ubuntu
- C++17 compiler (g++)
- CMake
- Python 3.10+
- pip and Python venv

### 1. Install Dependencies

```bash
sudo apt update
sudo apt install build-essential cmake python3 python3-venv python3-pip -y
```

### 2. Build the C++ Engine

```bash
cmake -S . -B build
cmake --build build -j
```

### 3. Set Up Python Environment

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

### 4. Start the Dashboard

```bash
python backend/app.py
```

Open in your browser:

**http://127.0.0.1:5000**

## Running the Engine Directly

```bash
./build/adaptflow_engine --tasks 24 --scenario normal --allocation adaptive
```

Example high-load workload:

```bash
./build/adaptflow_engine --tasks 120 --scenario heavy --allocation adaptive
```

## Important Implementation Notes

- AdaptFlow demonstrates OS concepts through a user-space application; it does not modify the Linux kernel.
- CPU and disk scheduling algorithms operate on generated task metadata.
- Memory management uses a simulated 2048 KB budget, not actual Linux RAM allocation.
- POSIX threads are real threads scheduled by the Linux kernel.
- Fixed and Adaptive execution times can vary depending on host system load.

## Learning Outcomes

- Process and thread management
- Producer-Consumer synchronization
- CPU and disk scheduling
- Memory and resource management
- POSIX multithreading
- Performance monitoring and analysis

## Project Information

**Project Name:** AdaptFlow_OS_Project  
**Domain:** Operating Systems  
**Platform:** Ubuntu WSL 2  
**Purpose:** Academic OS Lab Project

---

Developed as an educational project to demonstrate and analyze fundamental Operating System concepts.
