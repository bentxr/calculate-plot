# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.style.use('classic')
fig, axs = plt.subplots(1, 3, figsize=(9.0, 3.0))
axs[0].tricontour([4.07, -0.615, -2.262, 1.205], [10.0, 100.0, -4.189, 2.33], [1.611, -4, -4.647, 0.461])
m = axs[1].contourf([[1.611, -4, 0.3], [-4.647, 0.461, 1.2], [0.1, -2, 1.5]])
fig.colorbar(m)
n = axs[2].matshow([[1.0, 2.0, 0.5, 3.0], [2.5, 0.1, 1.7, 2.0], [1.1, 2.2, 0.3, 0.4]])
fig.colorbar(n)

if __name__ == "__main__":
    plt.show()
