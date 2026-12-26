# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
ls = axs[0].plot([1, 3, 2], [2, 1, 3], 'o-')
b = axs[0].plot([3, 2, 1])
ls[0].set_color('r')
ls[0].set_linewidth(4)
ls[0].set_marker('s')
ls[0].set_mfc('y')
ls[0].set_ms(12)
ls[0].set_label('first')
ls[0].set_zorder(5)
ls[0].set_alpha(0.5)
b[0].set(ls='--', lw=2, color='k', label='b', drawstyle='steps-mid')
axs[0].legend()
b[0].set_color('m')
u, v = axs[1].plot([1, 2], [1, 2], [1, 2], [2, 1])
u.set_data([1, 2, 3], [5, 6, 4])
v.set_ydata([3, 0])
v.set_dashes([4, 2, 1, 2])
v.set_visible(True)
axs[1].relim()
axs[1].autoscale_view()
h = axs[1].axhline(2)
h.set_linestyle(':')
h.set_clip_on(False)
h.set_gid('level')
h.set_solid_capstyle('round')
h.set_markevery(2)

if __name__ == "__main__":
    plt.show()
