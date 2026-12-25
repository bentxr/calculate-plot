# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(7, 5))
plt.subplot(1, 2, 1, projection='polar')
plt.plot([0, 1, 2], [1, 2, 3])
plt.rgrids([1, 2.5], angle=40, fmt='%.2f')
plt.thetagrids([0, 45, 200], labels=['a', 'b', 'c'], color='r')
plt.subplot(1, 2, 2, polar=True)
plt.rgrids()
plt.thetagrids()
plt.thetagrids([10, 100], fmt='%d!')
plt.rgrids([0.3, 0.6], ['in', 'out'], size=14)

if __name__ == "__main__":
    plt.show()
