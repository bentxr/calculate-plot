# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.figure(figsize=(9, 6))
plt.subplot(2, 3, 1)
plt.plot([0, 1, 2], [1, 3, 2])
plt.xticks([0, 1, 2], ['Tom', 'Dick', 'Sue'], rotation=20)
plt.yticks([])
plt.subplot(2, 3, 2)
plt.plot([0, 1, 2], [1, 3, 2])
plt.xticks(rotation=45, color='green')
plt.yticks([1, 2], fontsize=16)
plt.subplot(2, 3, 3)
plt.plot([0, 1, 2], [1, 3, 2])
plt.xticks([0.5, 1.5], minor=True)
plt.tick_params('x', which='minor', length=9)
plt.tick_params(axis='y', labelright=True)
plt.yticks(color='red')
plt.subplot(2, 3, 4)
plt.plot([0, 1, 2], [1, 3, 2])
plt.xticks()
plt.margins(0.3)
plt.yticks(ticks=[1, 3], labels=['lo', 'hi'], size=8)
plt.subplot(2, 3, 5)
plt.plot([0, 1, 2], [1, 3, 2])
plt.tick_params(axis='both', direction='in')
plt.xticks([])
plt.subplot(2, 3, 6)
plt.plot([0, 1, 2], [1, 3, 2])
plt.minorticks_on()
plt.xticks(minor=True, color='red')

if __name__ == "__main__":
    plt.show()
