# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(6, 3))
axs[0].plot([1, 2, 5], [1, 3, 2], label='a line', marker='o')
axs[0].scatter([2, 3], [2, 1], s=80, label='dots')
axs[0].set_title('a title')
axs[0].set_xlabel('x')
axs[0].legend()
axs[0].annotate('here', (2, 3), xytext=(20, -30), textcoords='offset points', arrowprops={'arrowstyle': '->'})
axs[0].text(3, 1.5, 'text', bbox={'boxstyle': 'round'})
axs[0].errorbar([1, 4], [2, 2], yerr=0.3, capsize=4, label='bars')
im = axs[1].imshow([[1, 2], [3, 4]])
fig.colorbar(im)
fig.set_dpi(150)
axs[0].plot([1, 2, 5], [1, 3, 2], label='a line', marker='o')
axs[0].scatter([2, 3], [2, 1], s=80, label='dots')
axs[0].set_title('a title')
axs[0].set_xlabel('x')
axs[0].legend()
axs[0].annotate('here', (2, 3), xytext=(20, -30), textcoords='offset points', arrowprops={'arrowstyle': '->'})
axs[0].text(3, 1.5, 'text', bbox={'boxstyle': 'round'})
axs[0].errorbar([1, 4], [2, 2], yerr=0.3, capsize=4, label='bars')

if __name__ == "__main__":
    plt.show()
