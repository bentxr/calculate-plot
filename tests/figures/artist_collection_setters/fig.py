# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
s = axs[0].scatter([1, 2, 3], [1, 3, 2], s=80)
s.set_facecolor(['r', 'g'])
s.set_edgecolor('k')
s.set_linewidth([1, 3])
s.set_sizes([40, 200, 90])
s.set_offsets([[1, 1], [2, 2], [3, 1.5]])
s.set_label('pts')
s.set_alpha(0.6)
m = axs[0].scatter([1, 2, 3], [2, 2, 3], c=[1, 2, 3])
m.set_cmap('cool')
m.set_clim(0, 5)
m.set_array([3, 1, 4])
axs[0].legend()
h = axs[1].hlines([1, 2, 3], 0, 2)
h.set_color(['r', 'b'])
h.set_linestyle(['--', ':'])
h.set(lw=3)
fb = axs[1].fill_between([0, 1, 2], [1, 2, 1])
fb.set_hatch('x')
fb.set_color('c')
fb.set_zorder(0)
q = axs[2].pcolormesh([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
q.set_array([[6, 5, 4, 3], [1, 1, 1, 1], [0, 2, 4, 6]])
q.set_edgecolor('w')
q.set_linewidth(2)
q.autoscale()
one, two = axs[2].stackplot([0, 1, 2], [1, 2, 1], [1, 1, 2])
two.set_alpha(0.4)

if __name__ == "__main__":
    plt.show()
