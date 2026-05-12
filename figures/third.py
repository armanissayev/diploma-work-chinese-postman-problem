import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

df = pd.read_csv("../benchmark_results.csv")

pivot = df.pivot_table(
    values='time_ms',
    index='odd_vertices_m',
    columns='n',
    aggfunc='mean'
)

plt.figure(figsize=(10, 6))
plt.imshow(pivot, aspect='auto', cmap='viridis')

plt.colorbar(label='Time (ms)')
plt.xlabel("N (number of vertices)")
plt.ylabel("M (odd vertices)")
plt.title("Performance Heatmap")

plt.xticks(range(len(pivot.columns)), pivot.columns)
plt.yticks(range(len(pivot.index)), pivot.index)

plt.savefig("heatmap.png", dpi=300)
plt.show()