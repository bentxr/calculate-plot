# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 3))
axs[0].plot([1, 2, 3], label='a')
axs[0].plot([3, 2, 1], label='b')
lg = axs[0].legend()
lg.set_title('Names')
lg.set_loc('lower center')
tx = lg.get_texts()
tx[0].set_color('r')
plt.setp(tx, fontsize=14)
fr = lg.get_frame()
fr.set_facecolor('y')
fr.set_linewidth(3)
hl = lg.get_lines()
hl[1].set_linewidth(6)
lg.set_zorder(1)
axs[1].plot([1, 2, 3], label='a')
l2 = axs[1].legend(title='old')
lt = l2.get_title()
lt.set_text('new')
lt.set_color('b')
l2.set_frame_on(False)
l2.set_bbox_to_anchor((0.5, 0.5))
l2.set_alignment('left')

if __name__ == "__main__":
    plt.show()
