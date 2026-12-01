"""
Summarize the Random and ConsumerSurplus sweeps the way the paper does:
  - Fig. 4: mean file delay per network, as a function of file length
  - Fig. 5: percentage of late files per network
Every point is the average over the repetitions (10 runs per file length).

Usage (from the project folder, after running the sweeps):
    python analysis/summarize.py            # prints tables
    python analysis/summarize.py --plot     # also saves results/*.png (needs matplotlib)
"""
import glob
import os
import re
import sys
from collections import defaultdict

RESULTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "results")
CONFIGS = ["Random", "ConsumerSurplus"]
NETWORKS = ["network1", "network2"]


def parse_sca(path):
    """Return (config, fileLength, values) where values maps names to numbers."""
    config, file_length, values = None, None, {}
    current_stat = None
    with open(path, encoding="utf-8") as f:
        for line in f:
            parts = line.split()
            if not parts:
                continue
            if parts[0] == "attr" and parts[1] == "configname":
                config = parts[2]
            elif parts[0] == "itervar" and parts[1] == "fileLength":
                file_length = int(parts[2].strip('"'))
            elif parts[0] == "scalar":
                values[parts[2]] = float(parts[3])
                current_stat = None
            elif parts[0] == "statistic":
                current_stat = parts[2]
            elif parts[0] == "field" and current_stat and parts[1] == "mean":
                values[current_stat + ":mean"] = float(parts[2])
    return config, file_length, values


def main():
    # data[config][fileLength] -> list of per-run value dicts
    data = defaultdict(lambda: defaultdict(list))
    for path in glob.glob(os.path.join(RESULTS, "*.sca")):
        config, file_length, values = parse_sca(path)
        if config in CONFIGS and file_length is not None:
            data[config][file_length].append(values)

    if not data:
        sys.exit("No sweep results found in results/. Run the Random and ConsumerSurplus configs first.")

    def avg(runs, key):
        vals = [r[key] for r in runs if key in r]
        return sum(vals) / len(vals) if vals else float("nan")

    summary = {}
    for config in CONFIGS:
        if config not in data:
            continue
        print(f"\n=== {config} ===")
        print(f"{'file [bits]':>12} {'~kB':>5} {'runs':>4} | "
              + " | ".join(f"{n}: delay[s] late[%] chosen" for n in NETWORKS))
        rows = []
        for file_length in sorted(data[config]):
            runs = data[config][file_length]
            cells = []
            row = {"fileLength": file_length}
            for n in NETWORKS:
                delay = avg(runs, f"{n}.fileDelay:mean")
                late = avg(runs, f"{n}.lateFilesPercent")
                chosen = avg(runs, f"{n}.timesChosen")
                row[n] = (delay, late, chosen)
                cells.append(f"{delay:15.2f} {late:7.2f} {chosen:6.0f}")
            rows.append(row)
            print(f"{file_length:12d} {round(file_length / 8 / 1060):5d} {len(runs):4d} | " + " | ".join(cells))
        summary[config] = rows

    if "--plot" in sys.argv:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt

        for index, (title, fname, ylabel) in enumerate([
                ("File delay", "file_delay.png", "Mean file delay [s]"),
                ("Late files", "late_files.png", "Late files [%]")]):
            fig, ax = plt.subplots(figsize=(7, 4.5))
            for config, rows in summary.items():
                x = [r["fileLength"] for r in rows]
                for n, marker in zip(NETWORKS, ["o", "s"]):
                    y = [r[n][0 if index == 0 else 1] for r in rows]
                    ax.plot(x, y, marker=marker,
                            linestyle="-" if config == "Random" else "--",
                            label=f"{n} ({config})")
            ax.set_title(f"{title} per network")
            ax.set_xlabel("File length [bits]")
            ax.set_ylabel(ylabel)
            ax.grid(True, alpha=0.3)
            ax.legend()
            fig.tight_layout()
            out = os.path.join(RESULTS, fname)
            fig.savefig(out, dpi=120)
            print(f"saved {os.path.normpath(out)}")


if __name__ == "__main__":
    main()
