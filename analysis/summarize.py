"""
Summarize the Scenario1 and Scenario2 sweeps (advertised selection) the way the paper does:
  - Fig. 4: mean file delay per network, as a function of file length
  - Fig. 5: percentage of late files per network
plus which cell gets the files, the mean load of each cell, and a comparison with
random selection (Scenario1Random, Scenario2Random) as a reference.
Every point is the average over the repetitions (10 runs per file length).

Usage (from the project folder, after running the sweeps):
    python analysis/summarize.py            # prints tables
    python analysis/summarize.py --plot     # also saves results/*.png (needs matplotlib)
"""
import glob
import math
import os
import sys
from collections import defaultdict

RESULTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "results")
CONFIGS = ["Scenario1", "Scenario2"]
REFERENCE = {"Scenario1": "Scenario1Random", "Scenario2": "Scenario2Random"}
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
                if parts[2] == "meanCellLoad":   # one per cell: keep the network name
                    values[parts[1].split(".")[1] + ".meanCellLoad"] = float(parts[3])
                current_stat = None
            elif parts[0] == "statistic":
                current_stat = parts[2]
            elif parts[0] == "field" and current_stat and parts[1] == "mean":
                values[current_stat + ":mean"] = float(parts[2])
    return config, file_length, values


def main():
    # data[config][fileLength] -> list of per-run value dicts
    data = defaultdict(lambda: defaultdict(list))
    wanted = CONFIGS + list(REFERENCE.values())
    for path in glob.glob(os.path.join(RESULTS, "*.sca")):
        config, file_length, values = parse_sca(path)
        if config in wanted and file_length is not None:
            data[config][file_length].append(values)

    if not any(c in data for c in CONFIGS):
        sys.exit("No sweep results found in results/. Run the Scenario1 and Scenario2 configs first.")

    def avg(runs, key):
        vals = [r[key] for r in runs if key in r and not math.isnan(r[key])]
        return sum(vals) / len(vals) if vals else float("nan")

    summary = {}
    for config in wanted:
        if config not in data:
            continue
        print(f"\n=== {config} ===")
        print(f"{'file [bits]':>12} {'~kB':>5} {'runs':>4} | "
              + " | ".join(f"{n}: delay[s] late[%] chosen load[kbps]" for n in NETWORKS)
              + " | all: delay[s] late[%]")
        rows = []
        for file_length in sorted(data[config]):
            runs = data[config][file_length]
            cells = []
            row = {"fileLength": file_length}
            for n in NETWORKS:
                delay = avg(runs, f"{n}.fileDelay:mean")
                late = avg(runs, f"{n}.lateFilesPercent")
                chosen = avg(runs, f"{n}.timesChosen")
                load = avg(runs, f"{n}.meanCellLoad")
                row[n] = (delay, late, chosen, load)
                cells.append(f"{delay:15.2f} {late:7.2f} {chosen:6.0f} {load:10.0f}")
            row["all"] = (avg(runs, "fileDelay:mean"), avg(runs, "lateFilesPercent"))
            cells.append(f"{row['all'][0]:15.2f} {row['all'][1]:7.2f}")
            rows.append(row)
            print(f"{file_length:12d} {round(file_length / 8 / 1060):5d} {len(runs):4d} | " + " | ".join(cells))
        summary[config] = rows

    if "--plot" in sys.argv:
        plot(summary)


# One color per network in every chart; marker shape and a direct label repeat it.
STYLE = {"network1": ("#257de0", "#bcd8f6", "o", "network1 = celula mare (capacitate 1024 kb/s)"),
         "network2": ("#f47230", "#fbd0b9", "s", "network2 = celula mică (capacitate 512 kb/s)")}
ALGO_STYLE = {"advertised": ("#6a4ce2", "-", "advertised (după capacitatea liberă anunțată)"),
              "random": ("#9c9c9c", "--", "random (referință, 50/50)")}
CAPACITY = {"network1": 1024, "network2": 512}
TITLES = {"Scenario1": "Scenariul 1: încărcare medie în ambele celule",
          "Scenario2": "Scenariul 2: celula mare este foarte încărcată"}
FOOTNOTE = ("Fiecare punct = media a 10 simulări independente de câte 100000 s. Pentru fiecare fișier, "
            "mobilul alege celula care anunță mai multă capacitate liberă (algoritmul advertised).")
INK, INK2, GRID = "#191919", "#666666", "#e6e6e6"


def plot(summary):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    plt.rcParams.update({"font.size": 11, "text.color": INK, "axes.labelcolor": INK2,
                         "xtick.color": INK2, "ytick.color": INK2, "axes.edgecolor": "#bbbbbb"})
    configs = [c for c in CONFIGS if c in summary]

    def kb(rows):
        return [round(r["fileLength"] / 8 / 1060) for r in rows]

    def style_axes(ax, title):
        ax.set_title(title, loc="left", fontsize=12, fontweight="bold", color=INK)
        ax.grid(True, axis="y", color=GRID, linewidth=1)
        ax.set_axisbelow(True)
        for side in ("top", "right"):
            ax.spines[side].set_visible(False)

    def size_axis(ax, x):
        ax.set_xticks([0, 50, 100, 150, 200])   # 10 and 20 kB labels would collide; markers show each size
        ax.set_xlim(0, max(x) * 1.12)
        ax.set_xlabel("Mărimea fișierului transferat [kB]")

    def end_labels(ax, x, ends, unit, tol):
        """Value labels at the line ends, pushed apart when the two values are close."""
        keys = [k for k in ends if not math.isnan(ends[k])]
        text = {k: f"{ends[k]:.1f}{unit}".replace(".", ",") for k in keys}
        for k in keys:
            others = [o for o in keys if o != k]
            if others and text[others[0]] == text[k] and k != keys[0]:
                continue   # same printed value: one label is enough
            dy = 0
            if others and abs(ends[others[0]] - ends[k]) < tol and text[others[0]] != text[k]:
                dy = 7 if ends[k] > ends[others[0]] else -7
            ax.annotate(text[k], (x[-1], ends[k]), xytext=(8, dy),
                        textcoords="offset points", va="center", color=INK, fontsize=10)

    def save(fig, fname, title, subtitle, footnote):
        fig.tight_layout(rect=(0, 0.04, 1, 0.88))   # before the titles, so it leaves room only once
        fig.text(0.01, 0.975, title, ha="left", va="top", fontsize=15, fontweight="bold", color=INK)
        fig.text(0.01, 0.915, subtitle, ha="left", va="top", fontsize=11, color=INK2)
        fig.text(0.01, 0.015, footnote, ha="left", fontsize=9.5, color=INK2)
        out = os.path.join(RESULTS, fname)
        fig.savefig(out, dpi=200, facecolor="white")
        plt.close(fig)
        print(f"saved {os.path.normpath(out)}")

    # 1-2: delay and late files vs file size (paper Fig. 4 and 5), all files together,
    # advertised compared with random selection as a reference
    for metric, fname, title, subtitle, ylabel, unit in [
            (0, "file_delay.png", "Cât durează, în medie, transferul unui fișier",
             "Timpul de la trimiterea fișierului de către server până la sosirea lui complet la destinație",
             "Durata medie a unui fișier [s]", " s"),
            (1, "late_files.png", "Câte fișiere ajung cu întârziere",
             "Procentul de fișiere al căror transfer a durat peste 10 s (pragul de întârziere din articol)",
             "Fișiere întârziate [%]", "%")]:
        fig, axes = plt.subplots(1, len(configs), figsize=(12, 5.6), sharey=True, squeeze=False)
        for ax, config in zip(axes[0], configs):
            x = kb(summary[config])
            ends = {}
            for algo, ref in (("advertised", config), ("random", REFERENCE[config])):
                if ref not in summary:
                    continue
                color, style, label = ALGO_STYLE[algo]
                y = [r["all"][metric] for r in summary[ref]]
                ax.plot(x, y, color=color, linestyle=style, marker="o", markersize=7, linewidth=2,
                        markeredgecolor="white", markeredgewidth=1.5, label=label)
                ends[algo] = y[-1]
            end_labels(ax, x, ends, unit, 2 if metric == 0 else 6)
            if metric == 0:
                ax.axhline(10, color=INK2, linewidth=1, linestyle=":")
                ax.annotate("peste 10 s fișierul e „întârziat”", (x[0], 10), xytext=(0, 4),
                            textcoords="offset points", color=INK2, fontsize=9)
                ax.set_yticks(range(0, 25, 5))
            else:
                ax.set_ylim(-3, 100)
            size_axis(ax, x)
            style_axes(ax, TITLES[config])
        axes[0][0].set_ylabel(ylabel)
        # late files: the left panel's lines cross its middle, the right panel's top left is empty
        axes[0][0 if metric == 0 else -1].legend(frameon=False, loc="upper left", fontsize=10)
        save(fig, fname, title, subtitle,
             "Fiecare punct = media a 10 simulări independente de câte 100000 s, pe toate fișierele (ambele celule). "
             "Random = doar referință (mobilul nu folosește nicio informație).")

    # 3: which cell the mobile chooses
    fig, axes = plt.subplots(1, len(configs), figsize=(12, 5), sharey=True, squeeze=False)
    for ax, config in zip(axes[0], configs):
        rows = summary[config]
        labels = [f"{k} kB" for k in kb(rows)]
        left = [0.0] * len(rows)
        for n in NETWORKS:
            color, _, _, label = STYLE[n]
            share = [100 * r[n][2] / sum(r[m][2] for m in NETWORKS) for r in rows]
            ax.barh(labels, share, left=left, color=color, height=0.6,
                    edgecolor="white", linewidth=2, label=label)
            for i, (l, s) in enumerate(zip(left, share)):
                if s >= 8:
                    ax.text(l + s / 2, i, f"{s:.0f}%", ha="center", va="center",
                            color="white", fontsize=10, fontweight="bold")
            left = [l + s for l, s in zip(left, share)]
        ax.set_xlim(0, 100)
        ax.set_xlabel("Fișiere trimise pe celulă [%]")
        ax.invert_yaxis()
        style_axes(ax, TITLES[config])
        ax.grid(False)
    axes[0][0].set_ylabel("Mărimea fișierului")
    handles, names = axes[0][0].get_legend_handles_labels()
    fig.legend(handles, names, frameon=False, loc="upper right", bbox_to_anchor=(0.99, 0.9), ncol=2, fontsize=10)
    save(fig, "files_per_network.png", "Pe ce celulă alege mobilul să trimită fișierele",
         "Procentul de fișiere trimise pe fiecare celulă: mobilul alege celula care anunță mai multă capacitate liberă",
         FOOTNOTE)

    # 4: how loaded each cell is in each scenario: explains the delays above
    fig, ax = plt.subplots(figsize=(12, 4.6))
    labels, y = [], 0
    for config in configs:
        for n in NETWORKS:
            color, light, _, _ = STYLE[n]
            load = sum(r[n][3] for r in summary[config]) / len(summary[config])
            free = CAPACITY[n] - load
            ax.barh(y, load, color=color, height=0.62, edgecolor="white", linewidth=2)
            ax.barh(y, free, left=load, color=light, height=0.62, edgecolor="white", linewidth=2)
            ax.text(load / 2, y, f"ocupat de alți utilizatori\n{load:.0f} kb/s", ha="center",
                    va="center", color="white", fontsize=9.5, fontweight="bold")
            ax.text(load + free / 2, y, f"{'liber pentru mobilul nostru' if free > 300 else 'liber'}\n{free:.0f} kb/s",
                    ha="center", va="center", color=INK, fontsize=9.5)
            labels.append(f"{TITLES[config].split(':')[0]}\n{n} (celula {'mare' if n == 'network1' else 'mică'})")
            y += 1
        y += 0.4   # gap between the scenarios
    ax.set_yticks([0, 1, 2.4, 3.4][:len(labels)])
    ax.set_yticklabels(labels, fontsize=10)
    ax.invert_yaxis()
    ax.set_xlim(0, 1024)
    ax.set_xlabel("Capacitatea celulei [kb/s]")
    for side in ("top", "right", "left"):
        ax.spines[side].set_visible(False)
    ax.tick_params(axis="y", length=0)
    save(fig, "cell_load.png", "Cât de încărcată este fiecare celulă",
         "Capacitatea fiecărei celule, împărțită între ce ocupă ceilalți utilizatori (media în timp) și ce rămâne liber",
         "Celula anunță capacitatea liberă; mobilul primește min(capacitatea liberă, rata permisă de semnalul radio: "
         "32-256 kb/s). Media pe cele 60 de simulări ale fiecărui scenariu.")


if __name__ == "__main__":
    main()
