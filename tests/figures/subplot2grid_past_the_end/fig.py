# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(7, 5))
plt.subplot2grid((2, 3), (1, 1), rowspan=4, colspan=9)
plt.plot([1, 2])
plt.subplot(2, 3, 1)
plt.box()
plt.plot([2, 1])

if __name__ == "__main__":
    plt.show()
