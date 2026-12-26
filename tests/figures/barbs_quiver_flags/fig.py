# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].barbs([[-5, 0, 5], [-5, 0, 5], [-5, 0, 5]], [[-5, -5, -5], [0, 0, 0], [5, 5, 5]], [[-60, 0, 60], [-60, 0, 60], [-60, 0, 60]], [[-60, -60, -60], [0, 0, 0], [60, 60, 60]], flip_barb=np.array([[True, True, True], [False, False, False], [False, False, False]], dtype=np.bool))
axs[0, 1].barbs([[-5, 0, 5], [-5, 0, 5], [-5, 0, 5]], [[-5, -5, -5], [0, 0, 0], [5, 5, 5]], [[-60, 0, 60], [-60, 0, 60], [-60, 0, 60]], [[-60, -60, -60], [0, 0, 0], [60, 60, 60]], flip_barb=[[True, True, True], [False, False, False], [True, True, True]])
axs[1, 0].quiver([[-5, 0, 5], [-5, 0, 5], [-5, 0, 5]], [[-5, -5, -5], [0, 0, 0], [5, 5, 5]], [[-60, 0, 60], [-60, 0, 60], [-60, 0, 60]], [[-60, -60, -60], [0, 0, 0], [60, 60, 60]], animated=True)
l = axs[1, 1].plot([1, 2, 3], animated=True)
axs[1, 1].text(1, 2, 'moving', animated=True)

if __name__ == "__main__":
    plt.show()
