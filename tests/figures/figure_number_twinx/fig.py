# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.figure(3, (5, 3), 80, facecolor='0.9')
a = plt.subplot(1, 2, 1)
plt.plot([1, 2, 3])
b = plt.subplot(1, 2, 2)
plt.plot([3, 1, 2])
plt.figure(3)
plt.twinx(a)
plt.plot([30, 10, 20], 'r')
plt.twiny(ax=b)
plt.plot([5, 6, 9], [1, 2, 3], 'g')
plt.figure(num=3, clear=False)
plt.title('again')

if __name__ == "__main__":
    plt.show()
