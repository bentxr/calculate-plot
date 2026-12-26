# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, layout='constrained', figsize=(8, 4))
t = axs[0].twinx()
t.plot([3.523], [17.187])
u = axs[1].twiny()
u.plot([1, 2], [3, 1])
u.scatter([1, 2], [3, 1])

if __name__ == "__main__":
    plt.show()
