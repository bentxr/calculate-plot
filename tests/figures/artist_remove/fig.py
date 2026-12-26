# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(8, 3))
a = axs[0].plot([1, 2, 3])
b = axs[0].plot([3, 2, 9])
b[0].remove()
axs[0].plot([2, 2])
t = axs[0].text(1, 2, 'gone')
t.remove()
l = axs[0].legend(['one', 'two'])
l.remove()
b1 = axs[1].bar([1, 2], [3, 4])
b2 = axs[1].bar([3, 4], [1, 2], label='kept')
b1.remove()
b2[0].remove()
axs[1].legend()
s = axs[1].scatter([1], [1])
s.remove()
axs[1].relim()
axs[1].autoscale_view()
im = axs[2].imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
axs[2].contour([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
im.remove()
e = axs[2].errorbar([1, 2], [1, 2], yerr=1)
e.remove()

if __name__ == "__main__":
    plt.show()
