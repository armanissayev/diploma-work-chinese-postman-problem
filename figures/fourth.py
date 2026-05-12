import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("../benchmark_results.csv")

grouped = df.groupby('odd_vertices_m')['time_ms'].mean().reset_index()

plt.figure(figsize=(8, 5))
plt.plot(grouped['odd_vertices_m'], grouped['time_ms'], marker='o')

plt.xlabel("M (odd vertices)")
plt.ylabel("Average Time (ms)")
plt.title("Average Time vs M")

plt.grid(True)
plt.savefig("avg_time_vs_M.png", dpi=300)
plt.show()