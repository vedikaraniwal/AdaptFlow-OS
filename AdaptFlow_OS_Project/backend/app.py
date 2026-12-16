from flask import Flask, jsonify, request, send_from_directory
from flask_cors import CORS
from pathlib import Path
import subprocess, json, time, os, threading
from datetime import datetime
import psutil

ROOT = Path(__file__).resolve().parents[1]
FRONTEND = ROOT / "frontend"
ENGINE = ROOT / "build" / "adaptflow_engine"
REPORTS = ROOT / "reports"
LOGS = ROOT / "logs"
REPORTS.mkdir(exist_ok=True)
LOGS.mkdir(exist_ok=True)

app = Flask(__name__, static_folder=None)
CORS(app)
latest_result = None
latest_run_at = None
latest_telemetry = {}
run_lock = threading.Lock()

@app.get("/")
def index():
    return send_from_directory(FRONTEND, "index.html")

@app.get("/<path:path>")
def static_files(path):
    return send_from_directory(FRONTEND, path)

def system_snapshot():
    vm = psutil.virtual_memory()
    du = psutil.disk_usage("/")
    return {
        "cpu_percent": psutil.cpu_percent(interval=0.05),
        "memory_percent": vm.percent,
        "memory_used_mb": round(vm.used / (1024 * 1024), 1),
        "memory_total_mb": round(vm.total / (1024 * 1024), 1),
        "disk_percent": du.percent,
        "cpu_count": psutil.cpu_count() or 1
    }

@app.get("/api/status")
def status():
    return jsonify({
        "system": system_snapshot(),
        "engine": latest_telemetry if latest_telemetry else {
            "state": "idle", "running": False, "queue_length": 0,
            "active_workers": 0, "pending_io": 0,
            "memory_allocated_kb": 0, "samples": 0
        },
        "latest_run_at": latest_run_at,
        "engine_ready": ENGINE.exists(),
        "simulation_running": bool(latest_telemetry.get("running", False))
    })

@app.post("/api/run")
def run_simulation():
    global latest_result, latest_run_at, latest_telemetry
    if not run_lock.acquire(blocking=False):
        return jsonify({"error": "A workload simulation is already running."}), 409
    try:
        if not ENGINE.exists():
            return jsonify({"error": "C++ engine not found. Build it first."}), 500
        body = request.get_json(silent=True) or {}
        tasks = max(4, min(120, int(body.get("tasks", 24))))
        scenario = body.get("scenario", "normal")
        if scenario not in ("normal", "burst", "congestion"):
            scenario = "normal"
        allocation = body.get("allocation", "adaptive")
        if allocation not in ("adaptive", "fixed"):
            allocation = "adaptive"
        telemetry_file = LOGS / "active_telemetry.json"
        try:
            telemetry_file.unlink(missing_ok=True)
        except OSError:
            pass
        latest_telemetry = {"running": True, "queue_length": 0, "active_workers": 0, "pending_io": 0, "memory_allocated_kb": 0}
        proc = subprocess.Popen(
            [str(ENGINE), "--tasks", str(tasks), "--scenario", scenario,
             "--allocation", allocation, "--telemetry", str(telemetry_file)],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        )
        started = time.time()
        while proc.poll() is None:
            if telemetry_file.exists():
                try:
                    data = json.loads(telemetry_file.read_text(encoding="utf-8"))
                    data["running"] = True
                    latest_telemetry = data
                except (OSError, json.JSONDecodeError):
                    pass
            if time.time() - started > 45:
                proc.kill()
                proc.wait()
                return jsonify({"error": "Simulation timed out after 45 seconds."}), 504
            time.sleep(0.08)
        stdout, stderr = proc.communicate()
        if proc.returncode != 0:
            return jsonify({"error": "Engine execution failed", "detail": stderr[-2000:]}), 500
        result = json.loads(stdout)
        result["system_snapshot"] = system_snapshot()
        result["run_timestamp"] = time.strftime("%Y-%m-%d %H:%M:%S")
        latest_result = result
        latest_run_at = result["run_timestamp"]
        # The completed snapshot must represent the final sample, not peak metrics.
        timeline = result.get("timeline") or []
        final_sample = timeline[-1] if timeline else {
            "queue_length": 0, "active_workers": 0, "pending_io": 0,
            "memory_allocated_kb": 0
        }
        latest_telemetry = {
            **result.get("monitoring", {}), **final_sample,
            "running": False,
            "queue_peak": result["queue_metrics"]["peak_length"],
            "workers_peak": result["worker_pool"]["workers_peak"],
            "pending_io_peak": result["worker_pool"]["pending_io_peak"],
            "memory_peak_kb": result["memory"]["peak_allocated_kb"]
        }
        return jsonify(result)
    except subprocess.TimeoutExpired:
        return jsonify({"error": "Simulation timed out."}), 504
    except (subprocess.CalledProcessError, json.JSONDecodeError, OSError) as exc:
        return jsonify({"error": "Engine execution failed", "detail": str(exc)}), 500
    finally:
        run_lock.release()

@app.get("/api/report")
def report():
    if latest_result is None:
        return jsonify({"error": "Run a simulation before generating a report."}), 400
    stamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
    json_path = REPORTS / f"adaptflow_report_{stamp}.json"
    txt_path = REPORTS / f"adaptflow_report_{stamp}.txt"
    json_path.write_text(json.dumps(latest_result, indent=2), encoding="utf-8")
    cpu = latest_result["cpu_scheduling"]
    disk = latest_result["disk_scheduling"]
    mem = latest_result["memory"]
    q = latest_result["queue_metrics"]
    adaptive = latest_result["adaptive_manager"]
    lines = [
        "ADAPTFLOW_OS_PROJECT PERFORMANCE REPORT",
        f"Generated: {latest_result['run_timestamp']}",
        f"Scenario: {latest_result['scenario']}",
        f"Tasks: {latest_result['task_count']}",
        f"Allocation mode: {latest_result['allocation_mode']}",
        "", "CPU SCHEDULING"
    ]
    for x in cpu:
        lines.append(f"{x['name']}: waiting={x['avg_wait']:.2f}, turnaround={x['avg_turnaround']:.2f}, response={x['avg_response']:.2f}, CPU utilization={x['cpu_utilization']:.2f}%")
    lines += ["", "DISK SCHEDULING"]
    for x in disk:
        lines.append(f"{x['name']}: movement={x['total_head_movement']}, seek={x['average_seek']:.2f}, waiting={x['avg_waiting_time']:.2f}, completion={x['avg_completion_time']:.2f}")
    lines += ["", "MEMORY MANAGER", json.dumps(mem, indent=2),
              "", "QUEUE METRICS", json.dumps(q, indent=2),
              "", "ADAPTIVE RESOURCE MANAGER", json.dumps(adaptive, indent=2),
              "", "WORKER POOL", json.dumps(latest_result["worker_pool"], indent=2),
              "", "FIXED VS ADAPTIVE", json.dumps(latest_result["comparison"], indent=2),
              "", "PERFORMANCE MONITORING", json.dumps(latest_result["monitoring"], indent=2),
              "", "SYSTEM SNAPSHOT", json.dumps(latest_result["system_snapshot"], indent=2)]
    txt_path.write_text("\n".join(lines), encoding="utf-8")
    return jsonify({"message": "Report generated", "json_file": json_path.name, "text_file": txt_path.name})

@app.get("/api/reports/<path:name>")
def download_report(name):
    return send_from_directory(REPORTS, name, as_attachment=True)

if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, debug=False, threaded=True)
