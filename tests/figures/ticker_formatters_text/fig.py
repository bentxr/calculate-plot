# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 4.6))
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 0].xaxis.set_major_formatter('{x:.1f} km')
a = mticker.StrMethodFormatter('{pos}: {x}')
axs[0, 0].yaxis.set_major_formatter(a)
b = mticker.FormatStrFormatter('%.2f s')
axs[0, 1].xaxis.set_major_formatter(b)
b2 = mticker.FormatStrFormatter('%1.0e')
axs[0, 1].yaxis.set_major_formatter(b2)
d = mticker.FixedFormatter(['a', 'b', 'c'])
axs[0, 2].xaxis.set_major_formatter(d)
n = mticker.NullFormatter()
axs[0, 2].yaxis.set_major_formatter(n)
axs[1, 0].xaxis.set_major_formatter(lambda x, pos: f'{x * 100:.0f} cm')
e = mticker.FuncFormatter(lambda x, pos: f'#{pos}: {np.sqrt(x):.2f}')
axs[1, 0].yaxis.set_major_formatter(e)
axs[1, 1].set_xticks([1, 3, 5])
axs[1, 1].xaxis.set_major_formatter('<{x}>')
axs[1, 1].set_yticks([1.0, 2.5])
axs[1, 1].yaxis.set_major_formatter(a)
axs[1, 2].minorticks_on()
g = mticker.FormatStrFormatter('%.1f')
axs[1, 2].xaxis.set_minor_formatter(g)
ff = mticker.FixedFormatter(['x', 'y'])
ff.set_offset_string('offset')
axs[1, 2].yaxis.set_major_formatter(ff)

if __name__ == "__main__":
    plt.show()
