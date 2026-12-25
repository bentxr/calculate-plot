# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6))
axs[0, 0].plot([0, 1, 2], [1, 3, 2])
axs[0, 1].plot([0, 1, 2], [1, 3, 2])
axs[0, 2].plot([0, 1, 2], [1, 3, 2])
axs[1, 0].plot([0, 1, 2], [1, 3, 2])
axs[1, 1].plot([0, 1, 2], [1, 3, 2])
axs[1, 2].plot([0, 1, 2], [1, 3, 2])
axs[0, 0].set_visible(False)
axs[0, 1].set_gid('second <panel>')
axs[0, 1].set_visible('yes')
axs[0, 1].set_url('https://example.org')
t = axs[0, 2].twinx()
t.plot([0, 2], [5, 1], color='r', lw=8)
t.set_zorder(-1)
axs[1, 0].set_alpha(0.2)
axs[1, 0].set_snap(True)
axs[1, 0].set_sketch_params(2, 50, 3)
axs[1, 0].set_clip_on(False)
axs[1, 0].set_position([0.1, 0.1, 0.35, 0.4])
axs[1, 0].set_zorder(3)
axs[1, 0].set_facecolor('0.8')
axs[1, 1].set(visible=True, zorder=None, gid='set', in_layout=False, alpha=None)
axs[1, 2].set_visible(0)
axs[1, 2].set_visible(1)
axs[1, 2].set_clip_path(None)
axs[1, 2].set_clip_box(None)

if __name__ == "__main__":
    plt.show()
