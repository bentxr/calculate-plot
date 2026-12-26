# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(6, 4))
ax = fig.add_axes((0.15, 0.15, 0.6, 0.7))
ax.plot([1, 3, 2])
t = ax.twinx()
t.plot([10, 20, 40], 'r')
u = ax.twiny()
u.plot([5, 6], [1, 2], 'g')
ax.set_position((0.2, 0.2, 0.5, 0.6))

if __name__ == "__main__":
    plt.show()
