# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
ls = axs[0].plot([1, 2], [1, 2], [1, 2], [2, 1], [1, 2], [3, 3])
plt.setp(ls, 'lw', 3, 'ls', '--', color='k')
plt.setp(ls[1], 'c', 'r')
plt.setp([ls[0], ls[2]], marker='o')
axs[0].set_title('t')
axs[0].title.set_color('m')
axs[0].xaxis.label.set_text('named label')
axs[0].patch.set_facecolor('0.9')
plt.setp(axs[1], title='by setp', xlim=[0, 4])
axs[1].plot([1, 2])
axs[1].lines[0].set_color('g')
axs[1].text(0.5, 0.5, 'x')
axs[1].texts[-1].set_text('last')
axs[1].grid(True)
fig.patch.set_facecolor('0.8')

if __name__ == "__main__":
    plt.show()
