import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("../benchmark_results.csv")

plt.figure(figsize=(8, 5))
plt.scatter(df['odd_vertices_m'], df['time_ms'], alpha=0.7)

plt.xlabel("Number of Odd Vertices (M)")
plt.ylabel("Time (ms)")
plt.title("Time vs Number of Odd Vertices (M)")

plt.grid(True)
plt.savefig("time_vs_M.png", dpi=300)
plt.show()