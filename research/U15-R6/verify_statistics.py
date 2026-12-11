"""Recalculate U15-R6 descriptive and paired statistics from the published eight-metric extract."""
from pathlib import Path
import pandas as pd
from scipy import stats

def main():
    root = Path(__file__).resolve().parent
    df = pd.read_csv(root / "paired_inputs.csv")
    a = df[df["mode"] == "COOPERATIVE_ON"].set_index("seed").sort_index()
    b = df[df["mode"] == "COOPERATIVE_OFF"].set_index("seed").sort_index()
    assert len(df) == 20 and a.index.is_unique and b.index.is_unique
    assert list(a.index) == list(b.index) == list(range(1, 11))
    results = []
    for metric in a.columns.drop("mode"):
        d = a[metric] - b[metric]
        delta = d.mean()
        margin = stats.t.ppf(.975, len(d)-1) * stats.sem(d)
        results.append(dict(metric=metric, ON_mean=a[metric].mean(), OFF_mean=b[metric].mean(),
            paired_difference=delta, CI95_low=delta-margin, CI95_high=delta+margin,
            wilcoxon_p=stats.wilcoxon(d).pvalue if (d != 0).any() else 1.0))
    adjusted = 0
    for rank, i in enumerate(sorted(range(len(results)), key=lambda i: results[i]["wilcoxon_p"])):
        adjusted = max(adjusted, min(1., (len(results)-rank)*results[i]["wilcoxon_p"]))
        results[i]["holm_p"] = adjusted
    print(pd.DataFrame(results).to_string(index=False))

if __name__ == "__main__":
    main()
