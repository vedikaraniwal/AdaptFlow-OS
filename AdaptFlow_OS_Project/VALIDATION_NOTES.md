# AdaptFlow validation notes

## Changes in this build
- Workload profiles are Normal, Burst, and Congestion. Profile cards and the select control are synchronized; the selected profile is sent to the C++ engine.
- Congestion is a dedicated profile with rapid arrivals and high CPU/memory demand (not the old Heavy label).
- Engine telemetry's final timeline sample is explicitly recorded after the workload drains. The backend's completed-run snapshot now uses that final sample for current queue, worker, pending-I/O, and allocated-memory values. Peak values remain separate fields.
- Engine telemetry cards are labelled as current values. Peak queue, peak workers, peak pending I/O, and peak allocated memory remain in their dedicated metrics.
- CPU and disk pages calculate a best-performing algorithm after every successful workload run. The balanced score normalizes each lower-is-better metric across algorithms, then averages the normalized values. CPU uses average wait, turnaround, and response; disk uses total head movement, average seek, request wait, and completion time. The displayed score is lower-is-better and the current scenario/task count is shown.

## Automated checks performed
- CMake configure and C++ build succeeded with GNU C++ 14.2.
- `node --check frontend/js/app.js` succeeded.
- `python3 -m py_compile backend/app.py` succeeded.
- C++ engine smoke tests passed for Normal, Burst, and Congestion, each with 29 tasks in Fixed and Adaptive modes (6 runs total).
- Each smoke test completed all 29 tasks; memory requested equalled memory released; current allocated memory returned to 0 KB; free simulated memory returned to 2048 KB; allocation and release counts both equalled 29; final queue and pending-I/O values were 0; final worker target was 3 for Fixed and 2 for Adaptive.

## Verification boundary
- Flask HTTP/browser integration was not run in this build environment because Flask dependencies are not installed here. Install `requirements.txt` in the user's WSL virtual environment and perform the final browser/API check there.
- Host CPU/RAM/disk charts are real host/WSL telemetry. CPU and disk scheduling algorithm results are simulations over generated task metadata; they do not replace the host operating system's scheduler or control a physical disk head.


## Queue waiting / loss accounting update
- The bounded queue records peak queued processes (waiting in the 16-slot buffer), producer block events, and cumulative producer-blocked time.
- The UI now shows peak processes waiting, producer block events, and dropped tasks. A full queue blocks the producer on the `empty` semaphore; it does not discard the task.
- System Monitor labels the live queue depth as processes currently waiting. After a completed run, this should return to zero; the peak waiting count remains available in Memory & Buffers / Worker Pool.
- Dropped tasks are reported as zero only for this lossless blocking queue implementation; every successful run is also checked for completed task count matching requested task count.

## Additional regression checks performed for this update
- Rebuilt the C++ engine with GNU C++17 and passed JavaScript syntax and Python bytecode compilation checks.
- Ran 55-task workloads for Normal, Burst, and Congestion in both Fixed and Adaptive modes (6 runs). All runs completed 55/55 tasks, had zero dropped tasks, equal memory requested/released, zero current memory allocation after completion, and zero final queue depth / pending I/O.
- Peak queue depth stayed within the 16-slot capacity. Producer block events were observed in Normal and Burst runs; Congestion's simulated memory pressure throttled production before the queue filled, so no queue-full block was required in those runs.
- Flask/browser integration remains unverified in this isolated build environment because Flask dependencies are not installed here. Final HTTP/browser smoke testing must be performed in the user's WSL environment after installing `requirements.txt`.
