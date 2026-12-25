# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(7, 5))
a = plt.subplot2grid((3, 3), (0, 0), colspan=3)
plt.plot([1, 2, 3])
b = plt.subplot2grid((3, 3), (1, 0), 2, 2)
plt.plot([3, 1, 2])
plt.title('big')
plt.subplot2grid([3, 3], [1, 2], rowspan=2, projection='polar')
plt.plot([0, 1, 2], [1, 2, 3])
a.set_ylabel('top')

if __name__ == "__main__":
    plt.show()
