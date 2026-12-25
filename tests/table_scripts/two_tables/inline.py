# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

x = np.array([1, 2, 4], dtype=np.int64)
second_x = np.array([1, 5, 7, 3], dtype=np.int64)
second_fig = np.array([2, 6, 8, 0], dtype=np.int64)

fig, ax = plt.subplots()
ax.boxplot([x, second_x, second_fig])
ax.plot(np.arcsin(np.sin(second_x)))

if __name__ == "__main__":
    plt.show()
