# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6), sharex=True)
axs[0, 0].plot([1, 2, 5], [1, 3, 2])
axs[0, 1].plot([1, 2, 5], [1, 3, 2])
axs[0, 2].plot([1, 2, 5], [1, 3, 2])
axs[1, 0].plot([1, 2, 5], [1, 3, 2])
axs[1, 1].plot([1, 2, 5], [1, 3, 2])
axs[1, 2].plot([1, 2, 5], [1, 3, 2])
axs[0, 0].set_xticks([1, 3, 5])
axs[0, 0].remove()
axs[1, 0].plot([0, 9], [1, 2])
plt.sca(axs[0, 1])
plt.sca(axs[0, 2])
axs[1, 2].remove()
plt.title('third')
axs[0, 2].remove()
plt.title('second')
t = axs[1, 1].twinx()
t.plot([1, 2], [8, 9])
t.remove()
axs[1, 1].set_facecolor('0.9')

if __name__ == "__main__":
    plt.show()
