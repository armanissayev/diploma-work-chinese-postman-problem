import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("../benchmark_results.csv")

plt.figure(figsize=(8, 5))
plt.scatter(df['odd_vertices_m'], df['time_ms'], alpha=0.7)

plt.yscale('log')

plt.xlabel("Number of Odd Vertices (M)")
plt.ylabel("Time (ms, log scale)")
plt.title("Time vs M (Log Scale)")

plt.grid(True)
plt.savefig("time_vs_M_log.png", dpi=300)
plt.show()