# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(6, 4))
axs[0, 0].plot([1, 2, 5], [1, 3, 2])
axs[0, 1].plot([1, 2, 5], [1, 3, 2])
axs[1, 0].plot([1, 2, 5], [1, 3, 2])
axs[1, 1].plot([1, 2, 5], [1, 3, 2])
fig.suptitle('gone')
fig.text(0.5, 0.5, 'gone')
fig.subplots_adjust(left=0.3)
fig.legend()
fig.set_facecolor('0.9')
fig.clear()
a = fig.add_subplot(1, 2, 1)
a.plot([1, 2, 5], [1, 3, 2])
fig.suptitle('new')
plt.subplot(1, 2, 2)
plt.plot([3, 1])

if __name__ == "__main__":
    plt.show()
