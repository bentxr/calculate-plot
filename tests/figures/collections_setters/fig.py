# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
empty = mcoll.PathCollection([])
axs[0].add_collection(empty)
p = mcoll.PolyCollection([[[0, 0], [1, 0], [0.5, 1]], [[1, 1], [2, 1], [2, 2], [1, 2]], [[2, 0], [3, 0], [3, 0.5]]])
axs[0].add_collection(p)
p.set(color='C3', linewidths=[1, 3], linestyles=['--', (1, (4, 2))], joinstyle='round', capstyle='projecting', alpha=0.5, zorder=4, gid='g')
p.set_paths([[[0, 0], [1, 0], [0.5, 1]], [[1, 1], [2, 1], [2, 2], [1, 2]]])
s = mcoll.StarPolygonCollection(7, sizes=[500, 900], hatch='//', offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1].transData)
axs[1].add_collection(s)
s.set_offset_transform(axs[1].transAxes)
s.set_offsets([[0.2, 0.2], [0.7, 0.7]])
s.set_array([1, 5])
s.set_cmap('cool')
s.set_norm('linear')
e = mcoll.EventCollection([1, 2])
axs[2].add_collection(e)
e.set(positions=[3, 4], linelength=3, lineoffset=2, color='r', orientation='vertical')
e.extend_positions([9, 8])
e.append_positions(1)
z = mcoll.EventCollection(None)
axs[2].add_collection(z)
e1, e2 = axs[2].eventplot([[1, 2], [3, 4]], colors=['C0', 'C1'])
e2.set_lineoffset(5)
axs[2].relim()
axs[2].autoscale_view()

if __name__ == "__main__":
    plt.show()
